// Names: see cargyro.h.
#include "mcgame/cargyro.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "mcfe/cheatcodes.h"
#include "mcgame/carsim.h"
#include "vehicle/input.h"
#include "mcgame/input.h"
#include "ph/archetype.h"
#include "ph/collider.h"
#include "ph/inst.h"
#include "vector/mathutil.h"
#include "vehicle/drivetrain.h"
#include "vehicle/engine.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"
#include "vehicle/aero.h"
#include "vector/sumorder.h"


// 0x004DC040
mcCarGyro::mcCarGyro()
{
	Input = 0;
	Spin180 = 10.0f;
	Reverse180 = 25.0f;
	LeanTorque = 75.0f;
	Yaw = 1.0f;
	Pitch = 1.5f;
	Roll = 30.0f;
	RollLimit = 0.1f;
	RollDamp = 0.15f;
	LeanLimit = 0.25f;
	LeanDamp = 0.15f;
	LeanImpulseUp = 50.0f;
	LeanImpulseDown = 100.0f;
	LeanSpeedMin = 10.0f;
	BurnoutTurn = 18.0f;
	TwoWheelSteerLimit = 0.1f;
	TwoWheelLeanAngle = 0.7f;
	TwoWheelCOG = 0.75f;
	WheelieTorque = 0.0f;
	DriftThrust = 0.0f;
	DriftDecay = 0.0f;
	DriftThrottle = 0.0f;
	TurnFactor = 0.0f;
	TwoWheelDrag = 0.0f;
}

// 0x004DC100
mcCarGyro::~mcCarGyro()
{
}

// 0x004DC110
void mcCarGyro::Init(vehCarSim *carSim, const char *name)
{
	carSim->HillHorsepowerFactor = 0.0f;
	vehGyro::Init(carSim, name);
	if (LeanImpulseUp == 0.0f)
		LeanImpulseUp = LeanTorque;
	if (LeanImpulseDown == 0.0f)
		LeanImpulseDown = LeanTorque * 2.0f;
	if (Cheats & CHEAT_GYRO)
		Yaw = Pitch = 6.75f;
}

// 0x004DC180
void mcCarGyro::AfterLoad()
{
	vehGyro::AfterLoad();
}

// 0x004DC190
void mcCarGyro::Reset()
{
	AirTime = 0.0f;
	LeanDelay = 0;
	PitchSign = 0;
	RollSign = 0;
	DriftThrottle = DriftDecay == 0.0f ? DriftThrust : 0.0f;
}


// 0x004DC1C0
void mcCarGyro::Update()
{
	float brakes = CarSim->Brakes;
	float handbrake = CarSim->Handbrake;
	float speed = -CarSim->GetICS()->Velocity.Dot(CarSim->GetInst()->Matrix.c);

	if (Flags & FLAG_DRIFT) {
		if (Drift > 0.0f && handbrake > 0.0f && ((vehCarSim *)CarSim)->Burnout > 0.0f) {
			// The burnout turns the car around the wheels that are not driven.
			vehCarSim *carSim = (vehCarSim *)CarSim;
			float turn = Mul(pow(carSim->Engine->Speed / carSim->Engine->OptSpeed, 0.5f), Input->GetSteering()) * BurnoutTurn * ((vehCarSim *)CarSim)->Burnout;
			Vector3 up, position;
			if (carSim->DrivetrainType == vehChassis::DRIVETRAIN_FRONT) {
				up.Average(carSim->WheelBackLeft->ContactMatrix.b, carSim->WheelBackRight->ContactMatrix.b);
				position.Average(carSim->WheelBackLeft->ContactMatrix.d, carSim->WheelBackRight->ContactMatrix.d);
			} else {
				turn *= 2.0f;
				up.Average(carSim->WheelFrontLeft->ContactMatrix.b, carSim->WheelFrontRight->ContactMatrix.b);
				position.Average(carSim->WheelFrontLeft->ContactMatrix.d, carSim->WheelFrontRight->ContactMatrix.d);
			}
			phInertialCS *inertialCS = carSim->GetICS();
			Vector3 torque, arm;
			turn *= inertialCS->AngInertia.y;
			turn *= Drift;
			torque.Scale(up, -turn);
			arm.Subtract(position, inertialCS->Matrix.d);
			ApplyTorqueAt(torque, arm, inertialCS->InvAngInertia.y);
		} else if (Drift > 0.0f && handbrake > 0.0f && speed > 10.0f) {
			float turn = speed;
			if (speed < 25.0f)
				turn = speed * speed * 0.04f;
			float steering = Input->Steering;
			turn = CarSim->GetGroundContact() * steering * turn * handbrake;
			vehCarSim *sim = (vehCarSim *)CarSim;
			Vector3 up, position, torque, arm;
			if (sim->WheelBackRight) {
				up.Average(sim->WheelBackLeft->ContactMatrix.b, sim->WheelBackRight->ContactMatrix.b);
				up.Normalize();
			} else {
				up.Set(sim->WheelBackLeft->ContactMatrix.b);
			}
			if (sim->WheelBackRight)
				position.Average(sim->WheelBackLeft->ContactMatrix.d, sim->WheelBackRight->ContactMatrix.d);
			else
				position.Set(sim->WheelBackLeft->ContactMatrix.d);
			phInertialCS *inertialCS = sim->GetICS();
			turn *= inertialCS->AngInertia.y;
			turn *= Drift;
			torque.Scale(up, -turn);
			arm.Subtract(position, inertialCS->Matrix.d);
			ApplyTorqueAt(torque, arm, inertialCS->InvAngInertia.y);
		}
	}

	float gravity = CarSim->GetInst()->GetArchetype()->GetGravityScale() * -9.8f;
	int onGround = CarSim->OnGround();
	if (!onGround) {
		AirTime += datTimeManager::GetSeconds();
	} else if (AirTime > 0.0f) {
		AirTime = 0.0f;
		LeanDelay = 30;
	}

	if ((Flags & FLAG_DRIFT) && DriftThrust > 0.0f) {
		float throttle = Max(CarSim->Handbrake, 0.0f);
		if (((vehCarSim *)CarSim)->Burnout > 0.0f)
			throttle = 0.0f;
		if (throttle > DriftThrottle)
			DriftThrottle = throttle;
		else if (throttle < DriftThrottle)
			Approach(DriftThrottle, throttle, DriftDecay, datTimeManager::GetSeconds());
		if (DriftThrottle > 0.0f) {
			vehCarSim *sim = (vehCarSim *)CarSim;
			phInertialCS *inertialCS = sim->GetICS();
			Vector3 direction;
			direction.Normalize(inertialCS->Velocity);
			float thrust = sim->WheelSpeed * DriftThrust;
			thrust *= DriftThrottle;
			thrust *= sim->GetGroundContact();
			float slip = Clamp(fabsf(((direction.y * inertialCS->Matrix.a.y + direction.z * inertialCS->Matrix.a.z) + direction.x * inertialCS->Matrix.a.x)), 0.0f, 1.0f);
			thrust = Mul(thrust, EaseOut(slip));
			thrust *= CarSim->Throttle;
			thrust *= CarSim->Drivetrains->Wheels[0]->GroundFriction;
			direction.Scale(inertialCS->Matrix.c, -thrust);
			inertialCS->AddAcceleration(direction);
		}
		for (int i = 0; i < CarSim->WheelCount; i++)
			CarSim->Wheels[i].RollingTorque *= 1.0f - throttle * 0.5f;
	}

	// Two wheels
	if (!(((vehCarSim *)CarSim)->Locked & vehCarSim::LOCKED_UNKNOWN2) && (Flags & GYRO_FLAG_TWO_WHEELS) && CarSim->WheelCount == 4) {
		Matrix34 matrix;
		matrix.Set(CarSim->GetICS()->Matrix);
		if (LeanDelay == 0 && onGround && matrix.b.y > 0.8f && ((vehCarSim *)CarSim)->Burnout == 0.0f &&
			(Input->Flags & mcInput::FLAG_DRIFT) && RollSign == 0 && CarSim->Speed > LeanSpeedMin) {
			if (Input->GetRoll() < 0.0f)
				RollSign = -1;
			else if (Input->GetRoll() > 0.0f)
				RollSign = 1;
			if (RollSign == -1) {
				Vector3 center;
				center.Set(CarSim->CenterOfMass);
				float width = ((vehCarSim *)CarSim)->Size.x * 0.5f;
				center.x = -(width * TwoWheelCOG);
				((vehCarSim *)CarSim)->SetCenterOfMass(center);
				CarSim->Collider->AddRollAcceleration(LeanImpulseUp);
				((vehCarSim *)CarSim)->WheelFrontLeft->SteeringLimit = 0.0f;
				((vehCarSim *)CarSim)->WheelFrontRight->SteeringLimit = 0.0f;
				LeanDelay = 30;
			} else if (RollSign == 1) {
				Vector3 center;
				center.Set(CarSim->CenterOfMass);
				float width = ((vehCarSim *)CarSim)->Size.x * 0.5f;
				center.x = width * TwoWheelCOG;
				((vehCarSim *)CarSim)->SetCenterOfMass(center);
				CarSim->Collider->AddRollAcceleration(-LeanImpulseUp);
				((vehCarSim *)CarSim)->WheelFrontLeft->SteeringLimit = 0.0f;
				((vehCarSim *)CarSim)->WheelFrontRight->SteeringLimit = 0.0f;
				LeanDelay = 30;
			}
		}
		if (LeanDelay > 0)
			LeanDelay--;
		if (RollSign != 0) {
			if (!(Input->Flags & mcInput::FLAG_WEIGHT_TRANSFER) || RollSign == 99) {
				if (onGround) {
					if (RollSign == -1)
						CarSim->Collider->AddRollAcceleration(-LeanImpulseDown);
					else
						CarSim->Collider->AddRollAcceleration(LeanImpulseDown);
				}
				RollSign = 0;
				LeanDelay = 10;
			}
			if (RollSign != 0) {
				if (CarSim->Speed < LeanSpeedMin || (LeanDelay == 0 && CarSim->Collider->Matrix->b.y < 0.0f) ||
					(LeanDelay == 0 && !onGround && AirTime > 1.0f)) {
					if (onGround) {
						if (RollSign == -1)
							CarSim->Collider->AddRollAcceleration(-LeanImpulseDown);
						else
							CarSim->Collider->AddRollAcceleration(LeanImpulseDown);
					}
					RollSign = 0;
					LeanDelay = 10;
				}
			}
			if (RollSign == 0) {
				Vector3 center;
				center = CarSim->CenterOfMass;
				center.x = 0.0f;
				((vehCarSim *)CarSim)->SetCenterOfMass(center);
			}
		}
		if (RollSign != 0 && LeanTorque > 0.0f) {
			vehCarSim *sim = (vehCarSim *)CarSim;
			float length = sim->WheelBackLeft->Center.z - sim->WheelFrontLeft->Center.z;
			phInertialCS *inertialCS = sim->GetICS();
			Vector3 axis;
			axis.Zero();
			Vector3 position;
			position.Zero();
			if (RollSign < 0) {
				position.Average(sim->WheelBackLeft->ContactMatrix.d, sim->WheelFrontLeft->ContactMatrix.d);
				axis.Subtract(sim->WheelBackLeft->ContactMatrix.d, sim->WheelFrontLeft->ContactMatrix.d);
				axis.InvScale(length);
			} else if (RollSign > 0) {
				position.Average(sim->WheelBackRight->ContactMatrix.d, sim->WheelFrontRight->ContactMatrix.d);
				axis.Subtract(sim->WheelBackRight->ContactMatrix.d, sim->WheelFrontRight->ContactMatrix.d);
				axis.InvScale(length);
			}
			float angle = (float)(Asin(inertialCS->Matrix.a.y) - -RollSign * TwoWheelLeanAngle * (90.0f * 0.01745f));
			if (angle > LeanLimit)
				angle = LeanLimit;
			else if (angle < -LeanLimit)
				angle = -LeanLimit;
			float rate = -((axis.y * inertialCS->AngVelocity.y + axis.z * inertialCS->AngVelocity.z) + axis.x * inertialCS->AngVelocity.x);
			float lean = angle * LeanTorque - rate * LeanDamp * datTimeManager::GetInvSeconds();
			lean = -(lean * inertialCS->AngInertia.z);
			Vector3 torque, arm;
			torque.Scale(axis, lean);
			arm.Subtract(position, inertialCS->Matrix.d);
			ApplyTorqueAt(torque, arm, inertialCS->InvAngInertia.z);
			if (TwoWheelDrag != 0.0f) {
				Vector3 drag;
				drag.Normalize(inertialCS->Velocity);
				drag.Scale(-TwoWheelDrag);
				inertialCS->AddAcceleration(drag);
			}
		}
	}

	// The front wheels come off the ground.
	if ((Flags & GYRO_FLAG_WHEELIE) && ((vehCarSim *)CarSim)->Burnout > 0.0f && Input->Handbrake == 0.0f) {
		vehCarSim *sim = (vehCarSim *)CarSim;
		phInertialCS *inertialCS = sim->GetICS();
		Vector3 axis;
		axis.Zero();
		float slope = 0.0f;
		if (sim->WheelBackLeft->OnGround && sim->WheelBackRight && sim->WheelBackRight->OnGround) {
			axis.Subtract(sim->WheelBackRight->ContactMatrix.d, sim->WheelBackLeft->ContactMatrix.d);
			axis.Normalize();
			slope = (sim->WheelBackRight->ContactMatrix.c.y + sim->WheelBackLeft->ContactMatrix.c.y) * 0.5f;
		} else if (sim->WheelBackLeft->OnGround) {
			axis.Set(sim->WheelBackLeft->ContactMatrix.a);
			slope = sim->WheelBackLeft->ContactMatrix.c.y;
		} else if (sim->WheelBackRight && sim->WheelBackRight->OnGround) {
			axis.Set(sim->WheelBackRight->ContactMatrix.a);
			slope = sim->WheelBackRight->ContactMatrix.c.y;
		}
		float throttle = Input->Throttle;
		Vector3 forward;
		forward.Cross(axis, inertialCS->Matrix.b);
		float target = ((Mul(atan2(sim->Speed * sim->Speed, -gravity), slope) * -0.79f) * 0.5f) * (Input->GetPitch() + 1.0f);
		Vector3 force;
		inertialCS->GetForce(0.0f, force);
		force.Scale(inertialCS->InvMass);
		float push = (force.x * forward.x + force.z * forward.z) + force.y * forward.y;
		float angle = 0.0f;
		if (push < 0.0f)
			angle = Mul(atan2(push, -gravity), throttle);
		float lift = (float)(inertialCS->Matrix.c.y - slope - sin(target * 0.75f + angle * 0.25f)) * WheelieTorque -
			inertialCS->AngVelocity.Dot(axis) * datTimeManager::GetInvSeconds() * 0.1f;
		Vector3 arm;
		if (((vehCarSim *)CarSim)->WheelBackRight)
			arm.Average(((vehCarSim *)CarSim)->WheelBackRight->ContactMatrix.d, ((vehCarSim *)CarSim)->WheelBackLeft->ContactMatrix.d);
		else
			arm.Set(((vehCarSim *)CarSim)->WheelBackLeft->ContactMatrix.d);
		arm.Subtract(inertialCS->Matrix.d);
		Vector3 torque;
		torque.Scale(axis, lift * inertialCS->AngInertia.x);
		ApplyTorqueAt(torque, arm, inertialCS->InvAngInertia.x);
	}

	if (Turn > 0.0f) {
		vehCarSim *sim = (vehCarSim *)CarSim;
		phInertialCS *inertialCS = sim->GetICS();
		Vector3 position, up;
		position.Average(sim->WheelBackLeft->ContactMatrix.d, sim->WheelBackRight->ContactMatrix.d);
		up.Average(sim->WheelBackLeft->ContactMatrix.b, sim->WheelBackRight->ContactMatrix.b);
		up.Normalize();
		Vector3 arm;
		arm.Subtract(position, inertialCS->Matrix.d);
		Vector3 torque;
		torque.Zero();
		float turn;
		if ((Flags & FLAG_SPIN) && brakes > 0.0f) {
			turn = sim->Steering;
			float absSpeed = fabsf(speed);
			if (absSpeed < 25.0f)
				turn = absSpeed * turn * 0.04f;
			turn *= sim->GetGroundContact();
			torque.Scale(up, -(turn * (inertialCS->AngInertia.y * Spin180)));
		} else if ((Flags & FLAG_SPIN) && handbrake > 0.0f) {
			if (sim->Transmission->CurrentGear == vehTransmission::GEAR_REVERSE && speed < -5.0f) {
				turn = -sim->Steering;
				float absSpeed = fabsf(speed);
				if (absSpeed < 10.0f)
					turn = absSpeed * turn * 0.1f;
				turn *= (float)sim->OnGround() / sim->WheelCount;
				torque.Scale(up, -(turn * (inertialCS->AngInertia.y * Reverse180)));
			}
		} else if (TurnFactor > 0.0f) {
			float fade = 1.0f;
			float absSpeed = fabsf(speed);
			if (absSpeed < 5.0f)
				fade = absSpeed * 0.2f;
			float yaw = sim->GetICS()->AngVelocity.Dot(up);
			const vehWheel *wheels = sim->Wheels;
			float curvature = -1.0f / (wheels[2].Center.z - wheels[0].Center.z);
			float goal = (1.0f - wheels[0].OptimumSlipPercent) * sim->Steering;
			goal *= wheels[0].SteeringLimit;
			goal *= speed;
			goal *= curvature;
			turn = goal * TurnFactor + (1.0f - TurnFactor) * yaw - yaw;
			fade *= sim->GetGroundContact();
			fade *= CarSim->Wheels[0].GroundFriction;
			fade *= inertialCS->AngInertia.y;
			fade *= turn;
			torque.Scale(up, fade * Turn);
		} else {
			float steering = sim->Steering;
			turn = Sign(speed) * steering;
			float absSpeed = fabsf(speed);
			if (absSpeed <= 0.0f)
				turn = 0.0f;
			else if (absSpeed < 5.0f)
				turn = absSpeed * turn * 0.2f;
			turn *= sim->GetGroundContact();
			turn *= CarSim->Wheels[0].GroundFriction;
			turn *= inertialCS->AngInertia.y;
			torque.Scale(up, -(turn * Turn));
		}
		ApplyTorqueAt(torque, arm, inertialCS->InvAngInertia.y);
	}

	// In the air
	float delay;
	if (Cheats & CHEAT_GYRO)
		delay = 0.0f;
	else
		delay = 0.25f;
	if (!(((vehCarSim *)CarSim)->Locked & vehCarSim::LOCKED_GYRO) && (Flags & FLAG_LEAN) &&
		(Input->Flags & mcInput::FLAG_WEIGHT_TRANSFER) && delay < ((vehCarSim *)CarSim)->AirTime &&
		(Yaw > 0.0f || Pitch > 0.0f || Roll > 0.0f)) {
		phInertialCS *inertialCS = CarSim->GetICS();
		inertialCS->AddYawAcceleration(-(Input->GetRoll() * Yaw));
		inertialCS->AddPitchAcceleration(Input->GetPitch() * Pitch);
		const phInst *inst = CarSim->GetInst();
		float roll = Clamp((float)Asin(inst->Matrix.a.y), -RollLimit, RollLimit) * Roll;
		float rate = -inertialCS->AngVelocity.Dot(inst->Matrix.c);
		inertialCS->AddRollAcceleration(-(roll - rate * RollDamp * datTimeManager::GetInvSeconds()));
	}
}

// 0x004DD3E0
void mcCarGyro::FileIO(datParser &parser)
{
	parser.AddValue("TurnFactor", &TurnFactor);
	parser.AddValue("Turn", &Turn);
	parser.AddValue("Drift", &Drift);
	parser.AddValue("Spin180", &Spin180);
	parser.AddValue("Reverse180", &Reverse180);
	parser.AddValue("Lean", &LeanTorque);
	parser.AddValue("Wheelie", &WheelieTorque);
	parser.AddValue("Yaw", &Yaw);
	parser.AddValue("Pitch", &Pitch);
	parser.AddValue("RollTorque", &Roll);
	parser.AddValue("RollLimit", &RollLimit);
	parser.AddValue("RollDamp", &RollDamp);
	parser.AddValue("DriftThrust", &DriftThrust);
	parser.AddValue("DriftDecay", &DriftDecay);
	parser.AddValue("BurnoutTurn", &BurnoutTurn);
	parser.AddValue("LeanLimit", &LeanLimit);
	parser.AddValue("LeanDamp", &LeanDamp);
	parser.AddValue("LeanImpulseUp", &LeanImpulseUp);
	parser.AddValue("LeanImpulseDn", &LeanImpulseDown);
	parser.AddValue("LeanSpeedMin", &LeanSpeedMin);
	parser.AddValue("TwoWheelSteerLimit", &TwoWheelSteerLimit);
	parser.AddValue("TwoWheelLeanAngle", &TwoWheelLeanAngle);
	parser.AddValue("TwoWheelCOG", &TwoWheelCOG);
	parser.AddValue("TwoWheelDrag", &TwoWheelDrag);
	parser.AddValue("TwoWheelPower", &((vehCarSim *)CarSim)->HillHorsepowerFactor);
}

// 0x004DD650
mcBikeGyro::mcBikeGyro()
{
	Input = 0;
	LeanAngle = 0.5f;
	Yaw = 1.0f;
	Pitch = 4.0f;
	Roll = 1.0f;
	LeanTorque = 0.0f;
	WheelieTorque = 0.0f;
	WheelieAngle = 0.6f;
	WheelieBoostAcceleration = 15.0f;
	WheelieBoostDuration = 2.0f;
	BrakeWobbleFrequency = 0.5f;
	BrakeWobbleAmplitude = 0.15f;
	BurnoutTurn = 50.0f;
	BurnoutLean = 50.0f;
	ReverseAcceleration = 5.0f;
	ReverseLimit = 0.5f;
	DriftThrust = 0.0f;
	DriftDecay = 0.0f;
	LeanFactor = 0.2f;
	TurnFactor = 0.8f;
	LeanOffsetCG = 0.15f;
	LeanBikeLimit = 0.87f;
	LeanGasLimit = 0.71f;
	LeanBrakeLimit = 0.5f;
	LeanSkidLimit = 0.34f;
}

// 0x004DD710
mcBikeGyro::~mcBikeGyro()
{
}

// 0x004DD720
void mcBikeGyro::Init(vehCarSim *carSim, const char *name)
{
	vehGyro::Init(carSim, name);
}

// 0x004DD730
void mcBikeGyro::Reset()
{
	PitchSign = 0;
	RollSign = 0;
	DriftThrottle = DriftDecay == 0.0f ? DriftThrust : 0.0f;
	BoostTime = 0.0f;
	WobbleTime = -1.0f;
	Vector3 center;
	center = CarSim->CenterOfMass;
	center.x = 0.0f;
	((vehCarSim *)CarSim)->SetCenterOfMass(center);
}


static float CheatPush = 3.0f;                         // 0x006629F8, our name

// 0x004DD7A0
void mcBikeGyro::Update()
{
	if (((vehCarSim *)CarSim)->Mode == 4 || ((vehCarSim *)CarSim)->Mode == 2)
		return;
	float brakes = CarSim->Brakes;
	float handbrake = CarSim->Handbrake;
	float gravity = CarSim->GetInst()->GetArchetype()->GetGravityScale() * -9.8f;
	float speed = -CarSim->GetICS()->Velocity.Dot(CarSim->GetInst()->Matrix.c);
	int onGround = CarSim->OnGround();
	float turn;

	if (Turn > 0.0f) {
		phInertialCS *inertialCS = CarSim->GetICS();
		vehWheel *wheels = CarSim->Wheels;
		Vector3 up, position, torque, arm;
		if (wheels[1].OnGround)
			up.Set(wheels[1].ContactMatrix.b);
		else
			up.Set(YAXIS);
		position.Set(wheels[1].ContactMatrix.d);
		arm.Subtract(position, inertialCS->Matrix.d);
		float forward = speed;
		if (speed < 0.0f && CarSim->Drivetrains->AngVelocity <= 0.0f)
			forward = -speed;
		float length = CarSim->Wheels[1].Center.z - CarSim->Wheels[0].Center.z;
		float steering = (1.0f - CarSim->Wheels[0].OptimumSlipPercent) * CarSim->Steering;
		steering *= CarSim->Wheels[0].SteeringLimit;
		if (PitchSign == 0)
			steering *= fabsf(Input->GetRoll()) * 0.5f + 1.0f;
		float yaw = CarSim->GetICS()->AngVelocity.Dot(up);
		float goal = steering * forward;
		float curvature = -1.0f / length;
		goal *= curvature;
		turn = goal * TurnFactor + (1.0f - TurnFactor) * yaw - yaw;
		float contact = (float)onGround / CarSim->WheelCount * CarSim->Wheels[0].GroundFriction;
		turn *= contact;
		turn *= inertialCS->AngInertia.y;
		turn *= Turn;
		torque.Scale(up, turn);
		ApplyTorqueAt(torque, arm, inertialCS->InvAngInertia.y);
	}

	if ((Flags & FLAG_DRIFT) && Drift > 0.0f && handbrake > 0.0f && ((vehCarSim *)CarSim)->Burnout > 0.0f) {
		Vector3 up = ((vehCarSim *)CarSim)->WheelFrontLeft->ContactMatrix.b;
		if (Sign(CarSim->GetInst()->Matrix.a.Dot(up)) != Sign(Input->Steering)) {
			Vector3 torque, arm;
			Vector3 position = ((vehCarSim *)CarSim)->WheelFrontLeft->ContactMatrix.d;
			phInertialCS *inertialCS = CarSim->GetICS();
			turn = Mul(pow(CarSim->Engine->Speed / CarSim->Engine->OptSpeed, 0.5f), BurnoutTurn) * Input->Steering;
			turn *= inertialCS->AngInertia.y;
			turn *= Drift;
			turn = -turn;
			torque.Scale(up, turn);
			arm.Subtract(position, inertialCS->Matrix.d);
			ApplyTorqueAt(torque, arm, inertialCS->InvAngInertia.y);
		}
	}

	if (Flags & FLAG_SPIN) {
		if ((brakes > 0.0f || handbrake > 0.0f) && (Spin180 > 0.0f || Reverse180 > 0.0f || BrakeWobbleAmplitude > 0.0f)) {
			vehCarSim *sim = (vehCarSim *)CarSim;
			Vector3 up, position;
			if (sim->WheelFrontRight) {
				up.Average(sim->WheelFrontLeft->ContactMatrix.b, sim->WheelFrontRight->ContactMatrix.b);
				up.Normalize();
			} else {
				up.Set(sim->WheelFrontLeft->ContactMatrix.b);
			}
			if (sim->WheelFrontRight)
				position.Average(sim->WheelFrontLeft->ContactMatrix.d, sim->WheelFrontRight->ContactMatrix.d);
			else
				position.Set(sim->WheelFrontLeft->ContactMatrix.d);
			phInertialCS *inertialCS = sim->GetICS();
			float spin;
			if (-Drivetrain->AngVelocity < 0.0f)
				spin = -Reverse180;
			else
				spin = Spin180;
			if (brakes > 0.0f && spin != 0.0f) {
				float side = fabsf(CarSim->GetICS()->Velocity.Dot(CarSim->GetInst()->Matrix.a));
				turn = side * (onGround / sim->WheelCount) * Input->Steering;
				turn *= brakes;
				turn *= inertialCS->AngInertia.y;
				Vector3 torque, arm;
				turn = -(spin * turn);
				torque.Scale(up, turn);
				arm.Subtract(position, inertialCS->Matrix.d);
				ApplyTorqueAt(torque, arm, inertialCS->InvAngInertia.y);
			}
			if (BrakeWobbleAmplitude != 0.0f) {
				if (WobbleTime < 0.0f) {
					if (speed > 100.0f * 0.447f)
						WobbleTime = 0.0f;
				} else if (speed < 35.0f * 0.447f) {
					WobbleTime = -1.0f;
				}
				if (WobbleTime >= 0.0f) {
					WobbleTime = fmodf(WobbleTime + datTimeManager::GetSeconds(), BrakeWobbleFrequency);
					float wobble = WobbleTime <= BrakeWobbleFrequency * 0.5f ? BrakeWobbleAmplitude : -BrakeWobbleAmplitude;
					if (brakes != 0.0f)
						wobble *= brakes;
					else if (handbrake != 0.0f)
						wobble *= handbrake;
					wobble *= 1.0f - fabsf(Input->Steering);
					if (speed < 10.0f)
						wobble = wobble * speed * 0.1f;
					if (CarSim->Wheels[1].OnGround && !(Input->Flags & mcInput::FLAG_WEIGHT_TRANSFER)) {
						Vector3 impulse;
						impulse.Scale(CarSim->Wheels[1].ContactMatrix.a, inertialCS->GetMass() * wobble);
						Vector3 point = CarSim->Wheels[1].ContactMatrix.d;
						inertialCS->ApplyImpulse(impulse, point, -1);
					}
				}
			}
		} else if (WobbleTime >= 0.0f) {
			WobbleTime = -1.0f;
		}
	}

	if ((Flags & FLAG_DRIFT) && DriftThrust > 0.0f) {
		float throttle = Max(handbrake, 0.0f);
		if (throttle > DriftThrottle)
			DriftThrottle = throttle;
		else if (throttle < DriftThrottle)
			Approach(DriftThrottle, throttle, DriftDecay, datTimeManager::GetSeconds());
		if (DriftThrottle > 0.0f) {
			vehCarSim *sim = (vehCarSim *)CarSim;
			phInertialCS *inertialCS = sim->GetICS();
			Vector3 direction, force;
			direction.Normalize(inertialCS->Velocity);
			float drift = (float)onGround / sim->WheelCount * (sim->WheelSpeed * DriftThrust * DriftThrottle);
			force.Scale(inertialCS->Matrix.c, -(Mul(EaseOut(Clamp(fabsf(direction.Dot(inertialCS->Matrix.a)), 0.0f, 1.0f)), drift) * sim->Throttle));
			inertialCS->AddAcceleration(force);
		}
		for (int i = 0; i < CarSim->WheelCount; i++)
			CarSim->Wheels[i].RollingTorque *= 1.0f - throttle * 0.5f;
	}

	// Leans into the turn.
	if ((Flags & GYRO_FLAG_TWO_WHEELS) && LeanTorque > 0.0f) {
		vehCarSim *sim = (vehCarSim *)CarSim;
		vehWheel *wheels = sim->Wheels;
		phInertialCS *inertialCS = sim->GetICS();
		float length = wheels[1].Center.z * 2.0f;
		Vector3 position, axis, up;
		float slope;
		if (onGround == 2) {
			position.Average(wheels[1].ContactMatrix.d, wheels[0].ContactMatrix.d);
			axis.Subtract(wheels[1].ContactMatrix.d, wheels[0].ContactMatrix.d);
			axis.InvScale(length);
			up.Average(wheels[0].ContactMatrix.b, wheels[1].ContactMatrix.b);
			slope = (wheels[1].ContactMatrix.a.y + wheels[0].ContactMatrix.a.y) * 0.5f;
		} else if (onGround == 1) {
			if (wheels[1].OnGround) {
				position = wheels[1].ContactMatrix.d;
				axis = wheels[1].ContactMatrix.c;
				up = wheels[1].ContactMatrix.b;
				slope = wheels[1].ContactMatrix.a.y;
			} else {
				position = wheels[0].ContactMatrix.d;
				axis = wheels[0].ContactMatrix.c;
				up = wheels[0].ContactMatrix.b;
				slope = wheels[0].ContactMatrix.a.y;
			}
		} else {
			position = sim->GetInst()->Matrix.d;
			axis = sim->GetInst()->Matrix.c;
			up = YAXIS;
			slope = 0.0f;
		}
		if (sim->Burnout > 0.0f)
			slope = 0.0f;
		if (inertialCS->Matrix.b.y > -0.7f) {
			float factor = LeanAngle;
			if ((Input->Flags & mcInput::FLAG_WEIGHT_TRANSFER) && PitchSign == 0)
				factor = 1.0f;
			Vector3 right;
			right.Cross(axis, up);
			float leanSpeed = sim->GetSpeed();
			if (sim->Handbrake > 0.0f && sim->Burnout > 0.0f)
				leanSpeed = sim->Engine->Speed / sim->Engine->OptSpeed * BurnoutLean;
			Vector3 center;
			center.Set(sim->CenterOfMass);
			Approach(center.x, -(Input->GetRoll() * LeanOffsetCG), LeanOffsetCG * 2.0f, datTimeManager::GetSeconds());
			sim->SetCenterOfMass(center);
			float curve = (1.0f - CarSim->Wheels[0].OptimumSlipPercent) * fabsf(Input->Steering) * CarSim->Wheels[0].SteeringAngle + slope * 0.5f;
			float turnAngle = (float)atan2(curve * leanSpeed * leanSpeed * factor, -(length * gravity));
			Vector3 force;
			inertialCS->GetForce(0.0f, force);
			force.Scale(inertialCS->InvMass);
			float steering = Input->GetSteering();
			float goal = (turnAngle * steering) * steering;
			float error = (float)(Asin(inertialCS->Matrix.a.y) -
				(Mul(atan2(force.Dot(right) * factor, -gravity), LeanFactor) + (1.0f - LeanFactor) * goal));
			float rate = (-inertialCS->AngVelocity).Dot(axis);
			float tilt = fabsf(inertialCS->Matrix.a.y - slope);
			if (((vehCarSim *)CarSim)->Burnout == 0.0f && (tilt > LeanBikeLimit ||
				(CarSim->Wheels[0].Slip > 0.51f && CarSim->Wheels[1].Slip > 0.51f && tilt > LeanSkidLimit) ||
				(1.0f - CarSim->Throttle * 0.51f < CarSim->Wheels[1].Slip && tilt > LeanGasLimit) ||
				(1.0f - CarSim->Brakes * 0.51f < CarSim->Wheels[0].Slip && tilt > LeanBrakeLimit))) {
				float side = inertialCS->Matrix.a.y;
				error = (side - Sign(side)) * 3.0f;
				rate = 0.0f;
			}
			Vector3 torque, arm;
			float lean = (error * LeanTorque - rate * datTimeManager::GetInvSeconds() * 0.1f) * CarSim->Aero->Scale * inertialCS->AngInertia.z;
			torque.Scale(axis, -lean);
			arm.Subtract(position, inertialCS->Matrix.d);
			ApplyTorqueAt(torque, arm, inertialCS->InvAngInertia.z);
		}
	}

	// On the back wheel
	if ((Flags & GYRO_FLAG_WHEELIE) && WheelieTorque > 0.0f) {
		if (PitchSign == 0 && (Input->Flags & mcInput::FLAG_WEIGHT_TRANSFER) && Drivetrain->AngVelocity < 0.0f && CarSim->Speed > 5.0f &&
			Input->Throttle > 0.0f && Input->GetPitch() > 0.5f && fabsf(Input->GetRoll()) < 0.5f) {
			PitchSign = 1;
			BoostTime = WheelieBoostDuration;
		}
		if (PitchSign == 1) {
			if ((CarSim->Wheels[0].OnGround && !(Input->Flags & mcInput::FLAG_WEIGHT_TRANSFER)) || CarSim->GetICS()->Matrix.b.y < -0.7f ||
				(CarSim->Wheels[0].OnGround && Input->GetPitch() < -0.9f) || (CarSim->Wheels[0].OnGround && BoostTime <= 0.0f)) {
				PitchSign = 99;
				BoostTime = 0.0f;
			}
		}
		if (PitchSign == 99 && CarSim->Wheels[0].OnGround) {
			PitchSign = 0;
			BoostTime = 0.0f;
		}
		if (PitchSign > 0) {
			vehWheel *wheels = CarSim->Wheels;
			phInertialCS *inertialCS = CarSim->GetICS();
			Vector3 axis, torque, arm;
			axis.Set(wheels[1].ContactMatrix.a);
			float amount = (Input->GetPitch() + 1.0f) * 0.5f;
			amount *= Input->Throttle;
			amount *= Input->Flags & mcInput::FLAG_WEIGHT_TRANSFER;
			float target = (float)(EaseOut(amount) * 2.0f - 1.0f);
			if (PitchSign == 99)
				target = -1.0f;
			target = target * WheelieAngle * -(90.0f * 0.01745f);
			Unrounded pitch = Asin(inertialCS->Matrix.c.y);
			if (pitch < -(60.0f * 0.01745f))
				target = -(120.0f * 0.01745f);
			float lift = (float)(pitch - target) * WheelieTorque - axis.Dot(inertialCS->AngVelocity) * datTimeManager::GetInvSeconds() * 0.1f;
			arm.Subtract(wheels[1].ContactMatrix.d, inertialCS->Matrix.d);
			torque.Scale(axis, lift * inertialCS->AngInertia.x);
			ApplyTorqueAt(torque, arm, inertialCS->InvAngInertia.x);
			if (BoostTime > 0.0f) {
				if (CarSim->Wheels[1].OnGround) {
					Vector3 force;
					force.Scale(CarSim->Wheels[1].ContactMatrix.c, -(inertialCS->GetMass() * WheelieBoostAcceleration));
					ApplyForceAt(force, CarSim->Wheels[1].ContactMatrix.d);
				}
				BoostTime -= datTimeManager::GetSeconds();
				if (BoostTime < 0.0f)
					BoostTime = 0.0f;
			}
		}
	}

	// On the front wheel
	if ((Flags & GYRO_FLAG_WHEELIE) && WheelieTorque > 0.0f) {
		if (PitchSign == 0 && (Input->Flags & mcInput::FLAG_WEIGHT_TRANSFER) && CarSim->Wheels[0].OnGround &&
			Input->Brakes > 0.0f && Input->GetPitch() < 0.0f && fabsf(Input->GetRoll()) < 0.5f) {
			PitchSign = -1;
			BoostTime = WheelieBoostDuration;
		}
		if (PitchSign < 0) {
			if ((!(Input->Flags & mcInput::FLAG_WEIGHT_TRANSFER) && CarSim->Wheels[0].OnGround) || CarSim->GetICS()->Matrix.b.y < -0.7f ||
				(CarSim->Wheels[1].OnGround && CarSim->Speed < 5.0f) || (CarSim->Wheels[1].OnGround && BoostTime <= 0.0f)) {
				PitchSign = 0;
				BoostTime = 0.0f;
			}
		}
		if (PitchSign < 0) {
			phInertialCS *inertialCS = CarSim->GetICS();
			vehWheel *wheels = CarSim->Wheels;
			Vector3 axis, torque, arm;
			axis.Set(wheels[0].ContactMatrix.a);
			float target = EaseIn((1.0f - Input->GetPitch()) * 0.5f) * Input->Brakes * WheelieAngle * (90.0f * 0.01745f);
			Unrounded pitch = Asin(inertialCS->Matrix.c.y);
			if (pitch > (60.0f * 0.01745f))
				target = (120.0f * 0.01745f);
			else if (!(Input->Flags & mcInput::FLAG_WEIGHT_TRANSFER) || !onGround)
				target = 0.0f;
			float lift = (float)(pitch - target) * WheelieTorque - axis.Dot(inertialCS->AngVelocity) * datTimeManager::GetInvSeconds() * 0.1f;
			arm.Subtract(wheels[0].ContactMatrix.d, inertialCS->Matrix.d);
			torque.Scale(axis, lift * inertialCS->AngInertia.x);
			ApplyTorqueAt(torque, arm, inertialCS->InvAngInertia.x);
			if (BoostTime > 0.0f) {
				BoostTime -= datTimeManager::GetSeconds();
				if (BoostTime < 0.0f)
					BoostTime = 0.0f;
			}
		}
	}

	// In the air
	if (!(((vehCarSim *)CarSim)->Locked & vehCarSim::LOCKED_GYRO) && (Flags & FLAG_LEAN) &&
		(Input->Flags & mcInput::FLAG_WEIGHT_TRANSFER) && ((vehCarSim *)CarSim)->AirTime > 0.25f &&
		(Yaw > 0.0f || Pitch > 0.0f || Roll > 0.0f)) {
		phInertialCS *inertialCS = CarSim->GetICS();
		inertialCS->AddYawAcceleration(-(Input->GetRoll() * Yaw));
		inertialCS->AddPitchAcceleration(Input->GetPitch() * Pitch);
		inertialCS->AddRollAcceleration(-(Input->GetRoll() * Roll));
	}

	if ((Cheats & 0x20000) && Input->Handbrake != 0.0f && Input->Flags) {
		phInertialCS *inertialCS = CarSim->GetICS();
		Vector3 impulse(0.0f, 0.01f, -0.75f);
		impulse.Scale(inertialCS->GetMass() * CheatPush);
		Transform3x3InOrder<231, 123, 123>(impulse, impulse, inertialCS->Matrix);
		Vector3 position;
		position.Set(inertialCS->Matrix.d);
		inertialCS->ApplyImpulse(impulse, position, -1);
	}

	// Drives back.
	if (CarSim->Transmission->CurrentGear == vehTransmission::GEAR_REVERSE && Input->Throttle > 0.0f && Input->Handbrake == 0.0f &&
		CarSim->Wheels[1].OnGround) {
		float limit = -CarSim->Transmission->Reverse;
		limit *= 0.447f;
		float missing = limit - -CarSim->GetICS()->Velocity.Dot(CarSim->GetInst()->Matrix.c);
		if (missing > ReverseLimit)
			missing = ReverseLimit;
		Vector3 force;
		force.Scale(CarSim->Wheels[1].ContactMatrix.c, -(CarSim->GetICS()->GetMass() * ReverseAcceleration * missing));
		CarSim->Collider->ApplyForce(force, CarSim->Wheels[1].ContactMatrix.d, true);
	}
}

// 0x004DECB0
void mcBikeGyro::FileIO(datParser &parser)
{
	parser.AddValue("Turn", &Turn);
	parser.AddValue("Drift", &Drift);
	parser.AddValue("Spin180", &Spin180);
	parser.AddValue("Reverse180", &Reverse180);
	parser.AddValue("Yaw", &Yaw);
	parser.AddValue("Pitch", &Pitch);
	parser.AddValue("Roll", &Roll);
	parser.AddValue("Lean", &LeanTorque);
	parser.AddValue("LeanAngle", &LeanAngle);
	parser.AddValue("Wheelie", &WheelieTorque);
	parser.AddValue("WheelieAngle", &WheelieAngle);
	parser.AddValue("WheelieBoostAcc", &WheelieBoostAcceleration);
	parser.AddValue("WheelieBoostDuration", &WheelieBoostDuration);
	parser.AddValue("BrakeWobbleAmplitude", &BrakeWobbleAmplitude);
	parser.AddValue("BrakeWobbleFrequency", &BrakeWobbleFrequency);
	parser.AddValue("BurnoutTurn", &BurnoutTurn);
	parser.AddValue("BurnoutLean", &BurnoutLean);
	parser.AddValue("ReverseAcc", &ReverseAcceleration);
	parser.AddValue("ReverseLimit", &ReverseLimit);
	parser.AddValue("DriftThrust", &DriftThrust);
	parser.AddValue("DriftDecay", &DriftDecay);
	parser.AddValue("LeanFactor", &LeanFactor);
	parser.AddValue("TurnFactor", &TurnFactor);
	parser.AddValue("LeanOffsetCG", &LeanOffsetCG);
	parser.AddValue("LeanBikeLimit", &LeanBikeLimit);
	parser.AddValue("LeanGasLimit", &LeanGasLimit);
	parser.AddValue("LeanBrakeLimit", &LeanBrakeLimit);
	parser.AddValue("LeanSkidLimit", &LeanSkidLimit);
}
