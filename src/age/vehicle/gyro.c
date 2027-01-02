// Names: see gyro.h.
#include "gyro.h"
#include "sim.h"
#include "data/parser.h"
#include "vehicle/gyro.h"
#include "vehicle/sim.h"
#include "vehicle/drivetrain.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"


// 0x005706E0
vehGyro::vehGyro()
{
	Flags = 0;
	CarSim = 0;
	Drivetrain = 0;
	Turn = 0.0f;
	Drift = 0.0f;
	Yaw = 0.0f;
	Pitch = 0.0f;
	Roll = 0.0f;
	Lean = 0.0f;
	Spin180 = 0.0f;
	Wheelie = 0.0f;
	Reverse180 = 0.0f;
	PitchSign = 0;
	RollSign = 0;
}

// 0x00570720
vehGyro::~vehGyro()
{
}

// 0x00570730
void vehGyro::Init(vehSim *carSim, const char *name)
{
	CarSim = carSim;
	Drivetrain = CarSim->Drivetrains;
	SetName(name);
	Unknown08 |= 1;
	Load();
	Flags |= FLAG_LEAN | FLAG_DRIFT | FLAG_SPIN | FLAG_1;
}

// 0x00570880
void vehGyro::ApplyTorqueAt(const Vector3 &torque, const Vector3 &arm, const Vector3 &axis)
{
	phInertialCS *inertialCS = CarSim->GetICS();
	Vector3 v;
	v.Cross(torque, arm);
	v.Scale(-(inertialCS->InvAngInertia.Dot(axis) * inertialCS->GetMass()));
	inertialCS->AddForce(v);
	v.Set(torque);
	v.Multiply(CarSim->InertiaScale);
	inertialCS->AddTorque(v);
}


// 0x00570980
void vehGyro::Update()
{
	float steering = CarSim->Steering;
	float brakes = CarSim->Brakes;
	float handbrake = CarSim->Handbrake;

	if (Turn > 0.0f) {
		float speed = -Drivetrain->AngVelocity;
		float yaw = CarSim->GetGroundContact() * fabsf(steering) * speed * steering * Turn;
		CarSim->GetICS()->AddYawAcceleration(-yaw);
	}

	if ((Flags & FLAG_DRIFT) && Drift > 0.0f && handbrake > 0.0f) {
		float speed = -Drivetrain->AngVelocity;
		float yaw = ((((CarSim->GetGroundContact() * fabsf(steering)) * speed) * handbrake) * steering) * Drift;
		CarSim->GetICS()->AddYawAcceleration(-yaw);
	}

	if ((Flags & FLAG_SPIN) && brakes > 0.0f && (Spin180 > 0.0f || Reverse180 > 0.0f)) {
		float spin;
		if (Drivetrain->AngVelocity < 0.0f)
			spin = Spin180;
		else
			spin = Reverse180;
		float speed = -Drivetrain->AngVelocity;
		float yaw = (((CarSim->AllOnGround() * speed) * brakes) * steering) * spin;
		CarSim->GetICS()->AddYawAcceleration(-yaw);
	}

	if (Flags & FLAG_LEAN) {
		if (handbrake > 0.0f && (Pitch > 0.0f || Roll > 0.0f)) {
			phInertialCS *inertialCS = CarSim->GetICS();
			float air = 1.0f - CarSim->GetGroundContact();
			if (!PitchSign)
				PitchSign = (short)Sign(inertialCS->Matrix.c.y);
			inertialCS->AddPitchAcceleration(((fabsf(inertialCS->Matrix.c.y) * PitchSign) * air) * Pitch);
			if (!RollSign)
				RollSign = (short)Sign(inertialCS->Matrix.a.y);
			inertialCS->AddRollAcceleration(-(fabsf(inertialCS->Matrix.a.y) * Roll * RollSign * air));
		} else {
			PitchSign = 0;
			RollSign = 0;
		}
	}
}


// 0x00570DD0
void vehGyro::ApplyForceAt(const Vector3 &force, const Vector3 &position)
{
	phInertialCS *inertialCS = CarSim->GetICS();
	inertialCS->ApplyCenterForce(force, position);
	Vector3 arm;
	TransformInOrder<231, 132, 132>(arm, CarSim->CenterOfMass, inertialCS->Matrix);
	Vector3 torque;
	torque.Subtract(position, arm);
	torque.Cross(force);
	Vector3 axis;
	axis.Normalize(torque);
	arm.Subtract(position, inertialCS->Matrix.d);
	ApplyTorqueAt(torque, arm, axis);
}

// 0x005C3560
void vehGyro::AfterLoad()
{
}

// 0x00570770
void vehGyro::Reset()
{
	Flags |= FLAG_LEAN | FLAG_DRIFT | FLAG_SPIN | FLAG_1;
	PitchSign = 0;
	RollSign = 0;
}

// 0x00570790
void vehGyro::ApplyTorqueAt(const Vector3 &torque, const Vector3 &arm, float scale)
{
	phInertialCS *inertialCS = CarSim->GetICS();
	Vector3 v;
	v.Cross(torque, arm);
	v.Scale(-(inertialCS->GetMass() * scale));
	inertialCS->AddForce(v);
	v.Set(torque);
	v.Multiply(CarSim->InertiaScale);
	inertialCS->AddTorque(v);
}

// 0x00570CD0
void vehGyro::FileIO(datParser &parser)
{
	parser.AddValue("Turn", &Turn);
	parser.AddValue("Drift", &Drift);
	parser.AddValue("Spin180", &Spin180);
	parser.AddValue("Reverse180", &Reverse180);
	parser.AddValue("Yaw", &Yaw);
	parser.AddValue("Pitch", &Pitch);
	parser.AddValue("Roll", &Roll);
	parser.AddValue("Lean", &Lean);
	parser.AddValue("Wheelie", &Wheelie);
}
