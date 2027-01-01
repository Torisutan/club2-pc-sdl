// Names: see carsim.h. #line gives an allocation its original line number, which the exe holds.
#include "mcgame/carsim.h"
#include "core/new.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/progressmanager.h"
#include "ph/archetype.h"
#include "ph/bound.h"
#include "vector/mathutil.h"
#include "vehicle/bound.h"
#include "vehicle/engine.h"
#include "vehicle/gyro.h"
#include "vehicle/stuck.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"
#include "mcgame/cargyro.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vehicle/aero.h"
#include "vehicle/drivetrain.h"


// 0x004D2310
vehCarSim::vehCarSim()
{
	SSSThreshold = 0.0f;
	SSSValue = 1.0f;
	HillHorsepowerFactor = 0.0f;
	Mode = MODE_DRIVE;
	CarFrictionHandlingWipeout = 1.5f;
	Unknown160 = 1.0f;
	AeroDampFactor = 0.25f;
	LandingDampFactor = 2.5f;
	Direction.Set(0.0f, 0.0f, 1.0f);
	AIInfo = 0;
	Nitro = 0;
	SSTurbo = 0;
	Damage = 0;
	Burnout = 0.0f;
	BurnoutState = 0;
	IsBurningOut = 0;
	InputFlags = 0;
	Locked = 0;
	CenterOfMassY = 0.0f;
	CenterOfMassZ = 0.0f;
	SteeringLimit = 0.0f;
	BurnoutThresholdSpeed = 20.0f;
	BurnoutIncreaseSpeed = 0.04f;
	BurnoutDecreaseSpeed = 0.02f;
	BurnoutBoostSpeed = 25.0f;
	BurnoutDamageAmount = 10.0f;
	MediumLod = 50.0f;
	LowLod = 75.0f;
	VeryLowLod = 100.0f;
}

// 0x004D2420
vehCarSim::~vehCarSim()
{
	delete AIInfo;
	delete Nitro;
	delete SSTurbo;
}

// 0x004D2470
void vehCarSim::MakeCollider(const char *name, phInst *inst)
{
	vehChassis::MakeCollider(name, inst);
	inst->SetFlags(4, true);
	inst->Archetype->SetTypeFlags(0x8000, true);
	inst->Archetype->SetTypeFlags(0x20000, true);
	inst->Archetype->SetIncludeFlags(0x4000, true);
}

// 0x004D24C0
void vehCarSim::MakeAero(const char *name)
{
#line 147
	Aero = NEW mcCarAero;
	Aero->Init(this);
}

// 0x004D2510
void vehCarSim::MakeFluid(const char *name)
{
#line 155
	Fluid = NEW mcCarSplash;
	Fluid->Init(this, GetBound()->Min, GetBound()->Max);
}

// 0x004D2560
void vehCarSim::MakeWheels(const char *name)
{
	vehChassis::MakeWheels(name);
	for (int i = 0; i < WheelCount; i++) {
		if (i < 2) {
			Wheels[i].BrakeCoef = 0.25f;
			if (WheelCount > 2)
				Wheels[i].SteeringOffset = 0.15f;
		} else
			Wheels[i].BrakeCoef = 1.1f;
		Wheels[i].TireDispLimitLong = 0.075f;
		Wheels[i].TireDampCoefLong = 0.4f;
		Wheels[i].TireDragCoefLong = 0.0f;
		Wheels[i].SuspensionLimit = 0.33f;
	}
}

// 0x004D25F0
void vehCarSim::AfterLoad()
{
	vehChassis::AfterLoad();
	if (CenterOfMassY == 0.0f)
		CenterOfMassY = CenterOfMass.y;
	CenterOfMassZ = CenterOfMass.z;
	if (SteeringLimit == 0.0f)
		SteeringLimit = Wheels[0].SteeringLimit;
}


#define MPH_TO_MPS 0.447f	// not the exact value, as MPH in mathutil.h is

#define GRAVITY 9.8f

static inline void SetGroundProbe(phSegment &segment, const Vector3 &position)
{
	segment.StartPos = position;
	segment.StartPos.y += 1.0f;
	segment.EndPos = position;
	segment.EndPos.y -= 3.0f;
	segment.Flag = 0;
}

// 0x004D2640
void vehCarSim::StandUp()
{
	Matrix34 matrix;
	matrix.Set(GetICS()->Matrix);

	phSegment segment;
	phIntersection intersection;
	SetGroundProbe(segment, matrix.d);
	if (PHLEVEL->TestSegment(&segment, &intersection, GetInst(), 0x10001)) {
		matrix.b.Set(intersection.Normal);
		matrix.d.Set(intersection.Position);
	} else
		matrix.b.Set(YAXIS);
	matrix.a.Cross(matrix.b, matrix.c);
	matrix.a.Normalize();
	matrix.c.Cross(matrix.a, matrix.b);
	matrix.d.Subtract(ModelOffset);

	GetICS()->Matrix.Set(matrix);
	GetICS()->SetVelocity(ORIGIN);
	GetICS()->SetAngVelocity(ORIGIN);
	if (Transmission->CurrentGear < vehTransmission::GEAR_FIRST)
		Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
}

// 0x004D2890
float vehCarSim::GetSSSFactor(float speed)
{
	float factor = 1.0f;
	if (SSSThreshold != 0.0f) {
		if (speed < SSSThreshold)
			factor = (SSSValue - 1.0f) * EaseOut(speed / SSSThreshold) + 1.0f;
		else
			factor = SSSValue;
	}
	return factor;
}

// 0x004D2900
void vehCarSim::SetMode(int mode)
{
	Mode = mode;
	switch (mode) {
	case MODE_DRIVE:
		Transmission->SetForward();
		Transmission->GearTime = 0.0f;
		break;
	case MODE_UNKNOWN2: {
		Direction.Set(GetICS()->Velocity);
		float speed = Direction.Mag();
		if (speed > 1.0f)
			Direction.InvScale(speed);
		else
			Direction.Negate(GetInst()->Matrix.c);
		break;
	}
	case MODE_NEUTRAL:
		Transmission->SetNeutral();
		break;
	case MODE_WIPEOUT: {
		Direction.Set(GetICS()->Velocity);
		float speed = Direction.Mag();
		if (speed > 1.0f)
			Direction.InvScale(speed);
		else
			Direction.Negate(GetICS()->Velocity);
		break;
	}
	}
}

// 0x004D2A80
void vehCarSim::SetGear(int direction)
{
	if (Mode == MODE_DRIVE) {
		if (direction < 0)
			Transmission->SetReverse();
		else if (direction > 0)
			Transmission->SetForward();
	}
}

// 0x004D2AB0
void vehCarSim::SetCenterOfMass(const Vector3 &center)
{
	CenterOfMass = center;
}

// 0x004D2AD0
void vehCarSim::Update()
{
	float up = GetInst()->Matrix.b.y;
	if (up < 0.0f)
		up = 0.0f;
	float friction = (BoundFriction - 1.0f) * up + 1.0f;
	((vehBound *)GetBound())->SetFriction(friction);
	float elasticity = (BoundElasticity - 0.25f) * up + 0.25f;
	((vehBound *)GetBound())->SetElasticity(elasticity);

	Vector3 center;
	center.Set(CenterOfMass);
	float rate = CenterOfMassY * 2.0f;
	Approach(center.y, CenterOfMassY, rate, datTimeManager::GetSeconds());
	SetCenterOfMass(center);

	vehStuck *stuck = Damage->Car->Stuck;
	if (!OnGround() && (!stuck || stuck->State == vehStuck::STATE_FREE))
		AirTime += datTimeManager::GetSeconds();
	else if (AirTime > 0.0f)
		AirTime = -1.0f;
	else
		AirTime = 0.0f;
	if (AirTime == -1.0f)
		Transmission->GearTime = 0.0f;

	vehGyro *gyro = Damage->Car->Gyro;
	if (!Fluid->IsActive() && !gyro->RollSign && !gyro->PitchSign && (AirTime > 0.25f || GetInst()->Matrix.b.y < 0.0f))
		Aero->Scale = AeroDampFactor;
	else if (Aero->Scale != 1.0f)
		Approach(Aero->Scale, 1.0f, 2.0f, datTimeManager::GetSeconds());

	vehChassis::Update();
	if (Nitro)
		Nitro->Update();
	if (SSTurbo)
		SSTurbo->Update();
}

// 0x004D2CC0
void vehCarSim::ResetDamage()
{
	Damage->Reset();
}

// 0x004D2CD0
void vehCarSim::SetGroundEffect(float effect)
{
	for (int i = 0; i < WheelCount; i++)
		Wheels[i].GroundEffect = effect;
}

// 0x004D2D00
void vehCarSim::UpdateSlipstreamLock()
{
	mcUnlocking &progress = PROGRESSMGR->Progress;
	if (progress.IsSlipstreamUnlocked(false))
		Locked &= ~LOCKED_SLIPSTREAM;
	else
		Locked |= LOCKED_SLIPSTREAM;
}

// 0x004D2D40
void vehCarSim::FileIO(datParser &parser)
{
	vehChassis::FileIO(parser);
	parser.AddValue("SteeringLimit", &SteeringLimit);
	parser.AddValue("CenterOfMassY", &CenterOfMassY);
	parser.AddValue("SSSValue", &SSSValue);
	parser.AddValue("SSSThreshold", &SSSThreshold);
	parser.AddValue("HillHorsepowerFactor", &HillHorsepowerFactor);
	parser.AddValue("CarFrictionHandlingWipeout", &CarFrictionHandlingWipeout);
	parser.AddValue("AeroDampFactor", &AeroDampFactor);
	parser.AddValue("LandingDampFactor", &LandingDampFactor);
	if (Nitro)
		Nitro->FileIO(*parser.AddParser("Nitro"));
	if (SSTurbo)
		SSTurbo->FileIO(*parser.AddParser("SSTurbo"));
	if (AIInfo)
		AIInfo->FileIO(*parser.AddParser("AIInfo"));

	datParser *burnout = parser.AddParser("BurnOut");
	burnout->AddValue("Burnout_Threshold_Speed", &BurnoutThresholdSpeed);
	burnout->AddValue("Burnout_Increase_Speed", &BurnoutIncreaseSpeed);
	burnout->AddValue("Burnout_Decrease_Speed", &BurnoutDecreaseSpeed);
	burnout->AddValue("Burnout_Boost_Speed", &BurnoutBoostSpeed);
	burnout->AddValue("Burnout_Damage_Amount", &BurnoutDamageAmount);
	parser.AddValue("Medium_Lod", &MediumLod);
	parser.AddValue("Low_Lod", &LowLod);
	parser.AddValue("Very_Low_Lod", &VeryLowLod);
}

// 0x004D2F90
void vehCarSim::Reset()
{
	vehChassis::Reset();
	if (Nitro)
		Nitro->Reset();
	if (SSTurbo)
		SSTurbo->Reset();
	WheelSpeed = 0.0f;
	StandstillBrake = 0.0f;
	Mode = MODE_DRIVE;
	Direction.Set(0.0f, 0.0f, 1.0f);
	Burnout = 0.0f;
	BurnoutState = 0;
	IsBurningOut = 0;
	InputFlags = 0;

	Vector3 center;
	center.x = 0.0f;
	center.y = CenterOfMassY;
	center.z = CenterOfMassZ;
	SetCenterOfMass(center);
	for (int i = 0; i < WheelCount; i++)
		Wheels[i].ComputeConstants();
	WheelFrontLeft->SteeringLimit = SteeringLimit;
	if (WheelFrontRight)
		WheelFrontRight->SteeringLimit = SteeringLimit;
	AirTime = 0.0f;
	Aero->Scale = 1.0f;
	ProbeFlags |= 1;
}


// 0x004D3090
void vehCarSim::PlaceOnGround()
{
	phSegment segment;
	phIntersection intersection;
	Vector3 start, end;
	start.Set(ResetPosition.x, ResetPosition.y + 1.0f, ResetPosition.z);
	end.Set(ResetPosition.x, ResetPosition.y - 3.0f, ResetPosition.z);
	segment.Set(start, end);
	if (PHLEVEL->TestSegment(&segment, &intersection, GetInst(), 0x10001)) {
		Vector3 position;
		position.Set(intersection.Position);
		Matrix34 matrix;
		matrix.Identity();
		matrix.c.RotateY(ResetRotation.y);
		matrix.b.Set(intersection.Normal);
		matrix.a.Cross(matrix.b, matrix.c);
		matrix.a.Normalize();
		matrix.c.Cross(matrix.a, matrix.b);
		matrix.c.Normalize();
		Vector3 rotation;
		rotation = matrix.GetEulers("zxy");
		SetResetPosition(position);
		SetResetRotation(rotation);
	}
}


// 0x004D32C0
void vehCarSim::UpdateInputs()
{
	int onGround = OnGround();
	if (Drivetrains->WheelCount)
		WheelSpeed = -(Drivetrains->Wheels[0]->Radius * Drivetrains->AngVelocity);

	if (Mode != MODE_DRIVE) {
		switch (Mode) {
		case MODE_UNKNOWN1:
			if (!(Locked & LOCKED_BURNOUT) && Throttle > 0.0f && Handbrake > 0.0f) {
				Transmission->SetForward();
				Handbrake = 1.0f;
			} else {
				Transmission->SetNeutral();
				Brakes = 1.0f;
			}
			if (!IsBike())
				Steering = 0.0f;
			break;
		case MODE_UNKNOWN2:
			Brakes = 1.0f;
			Throttle = 0.0f;
			Steering = 0.0f;
			Handbrake = 0.0f;
			break;
		case MODE_NEUTRAL:
			Brakes = 1.0f;
			Throttle = 0.0f;
			Steering = Sign(Steering);
			Handbrake = 1.0f;
			break;
		case MODE_WIPEOUT:
			Brakes = 0.5f;
			Throttle = 0.0f;
			Steering = Clamp(GetICS()->AngVelocity.z, -1.0f, 1.0f);
			Handbrake = 0.0f;
			break;
		}
		if (Nitro)
			Nitro->Stop();
		if (SSTurbo)
			SSTurbo->Stop();
		if (Mode != MODE_UNKNOWN1) {
			Burnout = 0.0f;
			BurnoutState = 0;
			IsBurningOut = 0;
		}
	} else {
		if (InputFlags & INPUT_NO_BRAKES) {
			Brakes = 0.0f;
			Handbrake = 0.0f;
		} else if (InputFlags & INPUT_FULL_BRAKES) {
			Brakes = 1.0f;
			Handbrake = 1.0f;
		}
		if (InputFlags & INPUT_FULL_THROTTLE)
			Throttle = 1.0f;
		else if (InputFlags & INPUT_NO_THROTTLE)
			Throttle = 0.0f;
		if (InputFlags & INPUT_FULL_LEFT)
			Steering = -1.0f;
		else if (InputFlags & INPUT_FULL_RIGHT)
			Steering = 1.0f;
		else if (InputFlags & INPUT_SWAP_STEERING)
			Steering = -Steering;
	}

	if (Nitro->Active)
		Throttle = 1.0f;
	else if (Transmission->CurrentGear == vehTransmission::GEAR_NEUTRAL || Transmission->CurrentGear == vehTransmission::GEAR_REVERSE) {
		float rpm = Engine->CurrentRPM;
		if (rpm > (Engine->MaxRPM + Engine->OptRPM) * 0.5f)
			Throttle = 0.1f;
	}

	float speed = GetICS()->Velocity.Dot(GetInst()->Matrix.c);
	float steeringFactor = GetSSSFactor(fabsf(speed));
	float steering = steeringFactor * Steering;
	float brakes = Brakes;
	float throttle = Throttle;
	if (IsBike() && Burnout > 0.0f && Handbrake > 0.0f)
		steering *= 0.1f;
	WheelFrontLeft->SetInputs(steering, brakes, 0.0f);
	if (WheelFrontRight)
		WheelFrontRight->SetInputs(steering, brakes, 0.0f);
	float handbrake = Handbrake;
	if (!IsBike())
		handbrake *= steeringFactor;
	WheelBackLeft->SetInputs(-steering, brakes, handbrake);
	if (WheelBackRight)
		WheelBackRight->SetInputs(-steering, brakes, handbrake);
	if (WheelExtraLeft)
		WheelExtraLeft->SetInputs(-steering, brakes, handbrake);
	if (WheelExtraRight)
		WheelExtraRight->SetInputs(-steering, brakes, handbrake);

	if (Transmission->ShiftDirection) {
		Engine->StopBoost();
		Transmission->Disengaged = true;
	} else if (Transmission->CurrentGear == vehTransmission::GEAR_NEUTRAL)
		Transmission->Disengaged = true;
	else if (IsBike() && Transmission->CurrentGear == vehTransmission::GEAR_REVERSE)
		Transmission->Disengaged = true;
	else {
		if (Transmission->Disengaged)
			Engine->StartBoost(0.0f);
		Transmission->Disengaged = false;
	}

	int i;
	if (Throttle <= 0.01f && Speed < 15.0f * MPH_TO_MPS) {
		if (StandstillBrake == 0.0f)
			StandstillBrake = 0.25f;
		StandstillBrake += 0.05f;
		if (StandstillBrake > 1.0f)
			StandstillBrake = 1.0f;
	} else if (Throttle > 0.01f)
		StandstillBrake = 0.0f;
	if (StandstillBrake > 0.0f) {
		for (i = 0; i < WheelCount; i++)
			Wheels[i].FUN_0056e720(StandstillBrake);
		Transmission->Disengaged = true;
	}

	// While a gyro turns the car over its nose or its tail, that is where its center of mass is.
	mcCarGyro *gyro = (mcCarGyro *)Damage->Car->Gyro;
	if (gyro->PitchSign == 1) {
		if (CenterOfMass.z == CenterOfMassZ) {
			Vector3 center;
			center.Set(CenterOfMass);
			center.z = WheelBackLeft->Center.z * 0.5f;
			SetCenterOfMass(center);
			float share = 2.0f / WheelCount;
			float weight = GetInst()->Archetype->GetGravityScale() * Mass * GRAVITY;
			for (i = 0; i < WheelCount; i++)
				Wheels[i].SetNormalLoad(weight * share);
		}
	} else if (gyro->PitchSign == -1) {
		if (CenterOfMass.z == CenterOfMassZ) {
			Vector3 center;
			center.Set(CenterOfMass);
			center.z = WheelFrontLeft->Center.z * 0.5f;
			SetCenterOfMass(center);
			float share = 2.0f / WheelCount;
			float weight = GetInst()->Archetype->GetGravityScale() * Mass * GRAVITY;
			for (i = 0; i < WheelCount; i++)
				Wheels[i].SetNormalLoad(weight * share);
		}
	}
	if (gyro->RollSign && CenterOfMass.z == CenterOfMassZ) {
		Vector3 center;
		center.Set(CenterOfMass);
		center.z = 0.0f;
		SetCenterOfMass(center);
		float share = 2.0f / WheelCount;
		float weight = GetInst()->Archetype->GetGravityScale() * Mass * GRAVITY;
		for (i = 0; i < WheelCount; i++)
			Wheels[i].SetNormalLoad(weight * share);
		Aero->Scale = LandingDampFactor;
	}
	if (!gyro->PitchSign && !gyro->RollSign && CenterOfMass.z != CenterOfMassZ) {
		Vector3 center;
		center.Set(CenterOfMass);
		center.z = CenterOfMassZ;
		SetCenterOfMass(center);
		for (i = 0; i < WheelCount; i++)
			Wheels[i].ComputeConstants();
	}
	if (WheelCount == 4) {
		if (!gyro->RollSign) {
			WheelFrontLeft->SteeringLimit = SteeringLimit;
			WheelFrontRight->SteeringLimit = SteeringLimit;
		} else {
			WheelFrontLeft->SteeringLimit = gyro->TwoWheelSteerLimit;
			WheelFrontRight->SteeringLimit = gyro->TwoWheelSteerLimit;
		}
	}

	if (!(Locked & LOCKED_BURNOUT) && !gyro->PitchSign && !gyro->RollSign && throttle > 0.0f && handbrake > 0.0f
		&& Transmission->CurrentGear > vehTransmission::GEAR_REVERSE && Speed < BurnoutThresholdSpeed && onGround > 0 && BurnoutState != 2) {
		Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
		if (Drivetrains->WheelCount == WheelCount) {
			Transmission->Disengaged = true;
			Transmission->FUN_005677e0(1);
		} else {
			if (Freetrain) {
				for (i = 0; i < Freetrain->WheelCount; i++)
					Freetrain->Wheels[i]->FUN_0056e720(2.0f);
			}
			for (i = 0; i < Drivetrains->WheelCount; i++)
				Drivetrains->Wheels[i]->FUN_0056e720(0.0f);
		}
		if (Burnout < 1.0f && !BurnoutState) {
			Vector3 center;
			center.Set(CenterOfMass);
			center.z = (DrivetrainType == DRIVETRAIN_REAR || DrivetrainType == DRIVETRAIN_ALL
				? WheelFrontLeft->Center.z : WheelBackLeft->Center.z) * 0.75f;
			center.y = 0.0f;
			SetCenterOfMass(center);
			for (i = 0; i < WheelCount; i++)
				Wheels[i].ComputeConstants();
			IsBurningOut = 1;
			Burnout += BurnoutIncreaseSpeed;
			if (Burnout > 1.0f)
				Burnout = 1.0f;
			if (GetInst()->Archetype->TypeFlags & 0x800)
				Damage->AddDamage(BurnoutDamageAmount * Burnout * 100.0f);
		} else {
			Vector3 center;
			center.Set(CenterOfMass);
			center.z = (DrivetrainType == DRIVETRAIN_REAR || DrivetrainType == DRIVETRAIN_ALL
				? WheelFrontLeft->Center.z : WheelBackLeft->Center.z) * 0.5f;
			center.y = 0.0f;
			SetCenterOfMass(center);
			for (i = 0; i < WheelCount; i++)
				Wheels[i].ComputeConstants();
			IsBurningOut = 1;
			BurnoutState = 1;
			Damage->AddDamage(BurnoutDamageAmount * Burnout * 100.0f);
		}
	} else {
		if (Transmission->CurrentGear == vehTransmission::GEAR_REVERSE)
			Burnout = 0.0f;
		IsBurningOut = 0;
		BurnoutState = 0;
		if (Burnout > 0.0f) {
			Vector3 center;
			center.Set(CenterOfMass);
			center.z = CenterOfMassZ;
			SetCenterOfMass(center);
			for (i = 0; i < WheelCount; i++)
				Wheels[i].ComputeConstants();
			if (onGround > 0 && Mode == MODE_DRIVE) {
				Vector3 boost;
				boost.Set(0.0f, 0.0f, 0.0f);
				for (i = 0; i < Drivetrains->WheelCount; i++) {
					if (Drivetrains->Wheels[i]->OnGround)
						boost.Subtract(Drivetrains->Wheels[i]->ContactMatrix.c);
				}
				boost.Normalize();
				boost.Scale(BurnoutBoostSpeed * throttle);
				if (GetICS())
					GetICS()->AddAcceleration(boost);
			}
			Burnout -= BurnoutDecreaseSpeed;
			if (Burnout < 0.0f)
				Burnout = 0.0f;
		}
	}

	Engine->ThrottleInput = throttle;
	if (HillHorsepowerFactor != 0.0f && WheelCount == 4) {
		if (fabsf(GetInst()->Matrix.a.y) > 0.7f)
			Engine->TorqueScale = HillHorsepowerFactor + 1.0f;
		else
			Engine->TorqueScale = 1.0f;
	}
	if (AeroDampFactor < 1.0f && (Mode == MODE_WIPEOUT || Mode == MODE_UNKNOWN2))
		Aero->Scale = AeroDampFactor;
	if (Aero->Scale < 1.0f || Mode == MODE_WIPEOUT || Mode == MODE_UNKNOWN2)
		SetGroundEffect(CarFrictionHandlingWipeout);
	else if (InputFlags & INPUT_GROUND_EFFECT)
		SetGroundEffect(10.0f);
	else
		SetGroundEffect(Unknown160);
	Steering = steering;
}

// 0x004D3F50
void vehCarSim::UpdateLocks()
{
	mcUnlocking &progress = PROGRESSMGR->Progress;
	UpdateSlipstreamLock();
	if (progress.IsBurnoutUnlocked(false))
		Locked &= ~LOCKED_BURNOUT;
	else
		Locked |= LOCKED_BURNOUT;
	if (progress.IsTwoWheelUnlocked(false))
		Locked &= ~LOCKED_UNKNOWN2;
	else
		Locked |= LOCKED_UNKNOWN2;
	if (progress.IsGyroUnlocked(false))
		Locked &= ~LOCKED_GYRO;
	else
		Locked |= LOCKED_GYRO;
	if (progress.IsBoostUnlocked())
		Locked &= ~LOCKED_BOOST;
	else
		Locked |= LOCKED_BOOST;
}
