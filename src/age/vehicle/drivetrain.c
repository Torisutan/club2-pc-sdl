// Class, method and most member names: vehDrivetrain in OpenMM2, code/midtown2/veh/vehdrivetrain.h (GPL-3.0),
// and the Midtown Madness 2 linker map.
#include "drivetrain.h"
#include "sim.h"
#include "engine.h"
#include "transmission.h"
#include "wheel.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"


float vehDrivetrain::diffRatioMax = 1.25f;
float vehDrivetrain::diffRatioMaxHighSpeed = 1.03f;
float vehDrivetrain::diffRatioHighSpeedLevel = 50.0f;
float vehDrivetrain::invHighSpeedLevel = 1.0f / diffRatioHighSpeedLevel;

// 0x005743B0
vehDrivetrain::vehDrivetrain()
{
	CarSim = 0;
	Engine = 0;
	Transmission = 0;
	WheelCount = 0;
	AngInertia = 10.0f;
	BrakeDynamicCoef = 1.0f;
	BrakeStaticCoef = 1.2f;
	Reset();
}

// 0x00573C50
vehDrivetrain::~vehDrivetrain()
{
}

// 0x00573C60
void vehDrivetrain::Init(vehSim *carSim, vehTransmission *transmission, vehEngine *engine)
{
	CarSim = carSim;
	Transmission = transmission;
	Engine = engine;
}

// 0x00573C80
void vehDrivetrain::Reset()
{
	AngVelocity = 0.0f;
	DiffRatio = 1.0f;
}

// 0x00573C90
void vehDrivetrain::Attach()
{
	Engine = CarSim->Engine;
}

// 0x00573CA0
void vehDrivetrain::Detach()
{
	Engine = 0;
}

// 0x00573CB0
int vehDrivetrain::AddWheel(vehWheel *wheel)
{
	if (WheelCount == MaxWheels) {
		Errorf("Too many wheels");
		return 0;
	}
	Wheels[WheelCount++] = wheel;
	return 1;
}

// 0x00573CE0
void vehDrivetrain::Update()
{
	float limits[MaxWheels];
	float slopes[MaxWheels];
	float slipSlopes[MaxWheels];
	int i;

	float brakeTorque = 50.0f;
	if (AngVelocity == 0.0f) {
		for (i = 0; i < WheelCount; i++)
			brakeTorque += Wheels[i]->BrakeTorque * BrakeStaticCoef;
	} else {
		for (i = 0; i < WheelCount; i++)
			brakeTorque += Wheels[i]->BrakeTorque * BrakeDynamicCoef;
	}

	float engineTorque = 0.0f;
	if (Engine && Transmission && !Transmission->Disengaged) {
		engineTorque = Engine->Torque;
		engineTorque *= Transmission->GetRatio();
	}

	int braked = 0;
	float driveTorque = engineTorque;
	for (i = 0; i < WheelCount; i++)
		driveTorque -= Wheels[i]->RollingTorque;

	float torque;
	if (AngVelocity == 0.0f) {
		if (driveTorque >= 0.0f)
			torque = Max(0.0f, driveTorque - brakeTorque);
		else
			torque = Min(0.0f, driveTorque + brakeTorque);
		if (0.0f == torque)
			braked = 1;
	} else {
		brakeTorque *= Sign(AngVelocity);
		if (fabsf(brakeTorque) >= fabsf(driveTorque))
			braked = 1;
		torque = driveTorque + brakeTorque;
	}

	float inertia;
	if (Engine && Transmission && Transmission->GetRatio() != 0.0f)
		inertia = Engine->AngInertia * Transmission->GetRatio() * Transmission->GetRatio() + 0.02f;
	else
		inertia = 10.0f;

	for (i = 0; i < WheelCount; i++)
		Wheels[i]->ComputeDwtdw(torque, &slopes[i], &limits[i], &slipSlopes[i]);

	float sum = -torque;
	float invRatio = 1.0f / DiffRatio;
	if (diffRatioMax > 1.0f) {
		if (WheelCount <= 1 || (AngVelocity < 0.001f && AngVelocity > -0.001f)) {
			DiffRatio = 1.0f;
			invRatio = 1.0f;
		} else {
			float speed = fabsf(AngVelocity);
			float maxRatio;
			if (speed >= diffRatioHighSpeedLevel)
				maxRatio = diffRatioMaxHighSpeed;
			else
				maxRatio = ((diffRatioHighSpeedLevel - speed) * diffRatioMax + diffRatioMaxHighSpeed * speed) * invHighSpeedLevel;
			float minRatio = 1.0f / maxRatio;

			float torqueDiff = 0.0f;
			float slope = 0.0f;
			for (i = 0; i < WheelCount - 1; i += 2) {
				torqueDiff += Wheels[i]->RollingTorque - Wheels[i + 1]->RollingTorque;
				slope += slopes[i] + slopes[i + 1];
			}

			float ratio = torqueDiff / ((slope + AngInertia) * AngVelocity) + DiffRatio;
			if (ratio > maxRatio)
				ratio = maxRatio;
			else if (ratio < minRatio)
				ratio = minRatio;

			float oldRatio = DiffRatio;
			DiffRatio = (ratio + DiffRatio * 9.0f) * 0.1f;
			invRatio = 1.0f / DiffRatio;
			sum -= (oldRatio - DiffRatio) * slope * AngVelocity;
			for (i = 0; i < WheelCount - 1; i += 2) {
				slopes[i] *= DiffRatio;
				slipSlopes[i] *= DiffRatio;
				limits[i] *= invRatio;
				slopes[i + 1] *= invRatio;
				slipSlopes[i + 1] *= invRatio;
				limits[i + 1] *= DiffRatio;
			}
		}
	}

	float slope = AngInertia;
	for (i = 0; i < WheelCount; i++)
		slope += slopes[i];

	// Wheels that pass their limit start to slip, one per step.
	float newVelocity = 0.0f;
	int step = 0;
	int slipping = -1;
	float velocity = AngVelocity;
	while (step <= WheelCount) {
		step++;
		newVelocity = datTimeManager::GetSeconds() / (datTimeManager::GetSeconds() * slope + inertia) * sum + velocity;

		float limit;
		if (torque < 0.0f) {
			limit = 1e9f;
			for (i = 0; i < WheelCount; i++) {
				if (limit > limits[i]) {
					slipping = i;
					limit = limits[i];
				}
			}
			if (newVelocity <= limit)
				break;
			limits[slipping] = 1e11f;
		} else {
			limit = -1e10f;
			for (i = 0; i < WheelCount; i++) {
				if (limit < limits[i]) {
					slipping = i;
					limit = limits[i];
				}
			}
			if (newVelocity >= limit)
				break;
			limits[slipping] = -1e11f;
		}
		sum -= (limit - velocity) * slope;
		velocity = limit;
		slope += slipSlopes[slipping] - slopes[slipping];
	}

	float result = newVelocity;
	if (braked && ((newVelocity < 0.0f && AngVelocity > 0.0f) || (AngVelocity < 0.0f && newVelocity > 0.0f)))
		result = 0.0f;
	AngVelocity = result;

	if (Engine) {
		float speed = -(result * Transmission->GetRatio());
		if (speed < Engine->IdleSpeed * 0.5f) {
			speed = Engine->IdleSpeed * 0.5f;
			AngVelocity = -(speed / Transmission->GetRatio());
		} else if (speed > Engine->MaxSpeed) {
			speed = Engine->MaxSpeed;
			AngVelocity = -(speed / Transmission->GetRatio());
		}

		Approach(Engine->Speed, speed, Engine->OptSpeed, datTimeManager::GetSeconds());
	}

	for (i = 0; i < WheelCount - 1; i += 2) {
		Wheels[i]->AngVelocity = DiffRatio * AngVelocity;
		Wheels[i + 1]->AngVelocity = invRatio * AngVelocity;
	}
	if (WheelCount & 1)
		Wheels[WheelCount - 1]->AngVelocity = AngVelocity;
}

// 0x00574360
void vehDrivetrain::FileIO(datParser &parser)
{
	parser.AddValue("AngInertia", &AngInertia);
	parser.AddValue("BrakeDynamicCoef", &BrakeDynamicCoef);
	parser.AddValue("BrakeStaticCoef", &BrakeStaticCoef);
}
