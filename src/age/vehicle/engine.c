// Class, method and most member names: vehEngine in OpenMM2, code/midtown2/veh/vehengine.h (GPL-3.0),
// and the Midtown Madness 2 linker map. The boost is new in this game, its method names are ours.
#include "engine.h"
#include "sim.h"
#include "drivetrain.h"
#include "transmission.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "model/getpivot.h"
#include "vector/mathutil.h"


#define RPM_TO_SPEED (2.0f * PI / 60.0f)
#define SPEED_TO_RPM (60.0f / (2.0f * PI))
#define WATTS_PER_HP 746.0f
#define DEG_TO_RAD (PI / 180.0f)

// 0x00570020
vehEngine::vehEngine()
{
	Drivetrain = 0;
	Transmission = 0;
	InertialCS = 0;
	BodyMatrix = 0;
	EngineVisualMatrixRef = 0;
	EngineVisualMatrixPtr = 0;

	MaxHorsePower = 500.0f;
	IdleRPM = 1000.0f;
	OptRPM = 5000.0f;
	MaxRPM = 8000.0f;
	GCL = 0.5f;
	TorqueScale = 1.0f;
	AngInertia = 1.0f;
	IdleSpeed = IdleRPM * RPM_TO_SPEED;
	OptSpeed = OptRPM * RPM_TO_SPEED;
	MaxSpeed = MaxRPM * RPM_TO_SPEED;
	OptTorque = 0.0f;
	BoostDuration = 1.0f;
	BoostHP = 300.0f;
	GearChangeThrottle = 0.1f;
	sq5add1 = (sqrtf(5.0f) + 1.0f) * 0.5f;
	sq5min1 = (sqrtf(5.0f) - 1.0f) * 0.5f;
	Reset();
}

// 0x0056F840
vehEngine::~vehEngine()
{
	if (EngineVisualMatrixRef) {
		delete EngineVisualMatrixRef;
		delete EngineVisualMatrixPtr;
	}
}

// 0x0056FB10
void vehEngine::Reset()
{
	Speed = IdleSpeed;
	CurrentRPM = IdleRPM;
	CurrentHP = 0.0f;
	Torque = 0.0f;
	TorqueScale = 1.0f;
	Unknown1C = 1.0f;
	WaitingOnGCL = 1;
	Disabled = 0;
	GCLTimer = 0.0f;
	ThrottleInput = 0.0f;
	BoostTimer = 0.0f;
	VisualAngle = 0.0f;
	if (Transmission)
		StopBoost();
	if (Drivetrain) {
		Drivetrain->Attach();
		Drivetrain->AngVelocity = 0.0f;
	}
}

// 0x005700E0
void vehEngine::Init(vehSim *carSim, const char *baseName, const char *pivotName)
{
	InertialCS = carSim->Collider->InertialCS;
	BodyMatrix = &carSim->GetMatrix();

	Matrix34 pivot;
	if (baseName && pivotName && GetPivot(pivot, baseName, pivotName)) {
		if (!EngineVisualMatrixRef) {
			EngineVisualMatrixRef = NEW Matrix34;
			EngineVisualMatrixPtr = NEW Matrix34;
		}
		*EngineVisualMatrixRef = *EngineVisualMatrixPtr = pivot;
	} else {
		EngineVisualMatrixPtr = &carSim->Collider->Inst->Matrix;
	}

	Reset();
	ComputeConstants();
}

// 0x0056FB80
void vehEngine::ComputeConstants()
{
	MaxSpeed = MaxRPM * RPM_TO_SPEED;
	OptSpeed = OptRPM * RPM_TO_SPEED;
	IdleSpeed = IdleRPM * RPM_TO_SPEED;

	float range = MaxSpeed - OptSpeed;
	HighSpeedCoef = 1.0f / (range * range);
	TorqueCoef = WATTS_PER_HP / (OptSpeed * OptSpeed * OptSpeed);
	OptTorque = CalcTorqueAtFullThrottle(OptSpeed);
	if (Transmission)
		Transmission->ComputeConstants();
}

// 0x0056F870
float vehEngine::GetHorsePower()
{
	if (BoostTimer > 0.0f)
		return MaxHorsePower + BoostHP * (BoostTimer / BoostDuration);
	return MaxHorsePower;
}

// Two cubics that meet at the peak: horsePower at OptSpeed, 0 at MaxSpeed.
// 0x0056F8A0
float vehEngine::CalcTorqueAtFullThrottle(float speed)
{
	float torque = 0.0f;
	float horsePower = GetHorsePower();
	if (speed <= OptSpeed) {
		torque = horsePower * ((sq5min1 * OptSpeed + speed) * (sq5add1 * OptSpeed - speed) * TorqueCoef * TorqueScale);
	} else if (speed <= MaxSpeed) {
		torque = horsePower * ((speed + MaxSpeed - 2.0f * OptSpeed) * (sq5min1 * OptSpeed + speed) * (sq5add1 * OptSpeed - speed)
			* (MaxSpeed - speed) * TorqueCoef * HighSpeedCoef * TorqueScale);
		if (torque < 0.0f)
			torque = 0.0f;
	}
	return torque;
}

// 0x0056F950
float vehEngine::CalcTorqueAtZeroThrottle()
{
	float direction = Sign(IdleSpeed - Speed);
	float invOptSpeed = 1.0f / OptSpeed;
	float optTorque = GetHorsePower() * TorqueScale * invOptSpeed * WATTS_PER_HP;
	return optTorque * (invOptSpeed * Speed) * direction;
}

// 0x0056F9C0
void vehEngine::StartBoost(float duration)
{
	if (duration > 0.0f)
		BoostTimer = duration;
	else
		BoostTimer = BoostDuration;
}

// 0x0056F9F0
void vehEngine::StopBoost()
{
	BoostTimer = 0.0f;
	Transmission->Disengaged = false;
}

// 0x0056FC00
void vehEngine::Update()
{
	if (Transmission->ShiftDirection && !WaitingOnGCL && !Disabled) {
		if (Transmission->ShiftDirection > 0)
			GCLTimer = GCL;
		else
			GCLTimer = GCL * 0.25f;
		WaitingOnGCL = 1;
	}

	if (WaitingOnGCL) {
		if (GCLTimer > 0.0f) {
			ThrottleInput = GearChangeThrottle;
			GCLTimer -= datTimeManager::GetSeconds();
			if (GCLTimer < 0.0f)
				GCLTimer = 0.0f;
		}
		if (GCLTimer == 0.0f) {
			WaitingOnGCL = 0;
			Transmission->SetShiftDirection(0);
		} else if (Transmission->ShiftDirection > 0 && Transmission->CurrentGear > vehTransmission::GEAR_FIRST
			&& fabsf(-(Transmission->GetRatio() * Drivetrain->AngVelocity)) > Speed) {
			GCLTimer = 0.0f;
			WaitingOnGCL = 0;
			Transmission->SetShiftDirection(0);
		}
	}

	float throttle = ThrottleInput;
	float zeroTorque = (1.0f - throttle) * CalcTorqueAtZeroThrottle();
	Torque = CalcTorqueAtFullThrottle(Speed) * throttle + zeroTorque;

	if (Transmission->GetRatio() == 0.0f || Disabled || Transmission->Disengaged
		|| (fabsf(Transmission->GetRatio() * Drivetrain->AngVelocity) < fabsf(IdleSpeed * 0.75f)
			&& (Transmission->CurrentGear == vehTransmission::GEAR_FIRST || Transmission->CurrentGear == vehTransmission::GEAR_REVERSE) && ThrottleInput < 0.1f)) {
		if (Drivetrain->Engine)
			Drivetrain->Detach();
	} else if (Transmission->GetRatio() != 0.0f && !Disabled && !Transmission->Disengaged
		&& (fabsf(Transmission->GetRatio() * Drivetrain->AngVelocity) > fabsf(IdleSpeed * 1.25f) || ThrottleInput > 0.0f)) {
		if (!Drivetrain->Engine)
			Drivetrain->Attach();
	}

	if (!Drivetrain->Engine || Transmission->Disengaged) {
		if (Disabled) {
			Speed = 0.0f;
			Torque = 0.0f;
		} else {
			Speed += Torque / AngInertia * datTimeManager::GetSeconds();
			Speed = Clamp(Speed, 0.0f, MaxSpeed);
		}
	}

	if (Speed < 0.0f)
		Displayf("Negative RPM's on the engine!!!");
	CurrentRPM = Speed * SPEED_TO_RPM;
	CurrentHP = Torque * Speed * (1.0f / WATTS_PER_HP);

	float load;
	if (OptTorque > 0.0f)
		load = AngInertia * (Torque / OptTorque);
	else
		load = 0.0f;

	if (EngineVisualMatrixRef && BodyMatrix) {
		Approach(VisualAngle, load * 0.05f, 0.5f, datTimeManager::GetSeconds());
		if (!Disabled)
			VisualAngle += irand() * (2.0f * DEG_TO_RAD / 32768.0f) - DEG_TO_RAD;

		Matrix34 matrix;
		matrix = *EngineVisualMatrixRef;
		matrix.Rotate(EngineVisualMatrixRef->c, VisualAngle);
		EngineVisualMatrixPtr->Dot(matrix, *BodyMatrix);
	}

	if (Transmission->CurrentGear == vehTransmission::GEAR_NEUTRAL || Transmission->Disengaged)
		InertialCS->AddRollAcceleration(-(load * AngInertia));

	if (BoostTimer > 0.0f) {
		BoostTimer -= datTimeManager::GetSeconds();
		if (BoostTimer <= 0.0f)
			StopBoost();
	}
}

// 0x0056FA10
void vehEngine::FileIO(datParser &parser)
{
	parser.AddValue("AngInertia", &AngInertia);
	parser.AddValue("MaxHorsePower", &MaxHorsePower);
	parser.AddValue("IdleRPM", &IdleRPM);
	parser.AddValue("OptRPM", &OptRPM);
	parser.AddValue("MaxRPM", &MaxRPM);
	parser.AddValue("GCL", &GCL);
	parser.AddValue("BoostDuration", &BoostDuration);
	parser.AddValue("BoostHP", &BoostHP);
	parser.AddValue("GearChangeThrottle", &GearChangeThrottle);
}
