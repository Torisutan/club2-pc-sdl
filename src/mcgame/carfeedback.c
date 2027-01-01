// Names: see carfeedback.h.
#include "carfeedback.h"
#include "mcgame/car.h"
#include "mcgame/carsim.h"
#include "ph/material.h"
#include "vehicle/engine.h"
#include "vehicle/splash.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"


// The effects, for the two motors.
static int Lengths[mcCarFeedback::NUM_EFFECTS] = { 4, 5, 2, 15, 1, 1, 2, 10, 5, 5, 5 };
static int LowPriorities[mcCarFeedback::NUM_EFFECTS] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };	// shorter than the longest effect
static int HighPriorities[mcCarFeedback::NUM_EFFECTS] = { 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2 };
static float Forces0_0[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
static float Forces0_1[4] = { 0.25f, 0.3f, 0.35f, 0.25f };
static float Forces1_0[5] = { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f };
static float Forces1_1[5] = { 1.0f, 0.8f, 0.0f, 0.0f, 0.0f };
static float Forces2_0[2] = { 0.0f, 0.0f };
static float Forces2_1[2] = { 0.4f, 0.2f };
static float Forces3_0[15] = { 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static float Forces3_1[15] = { 1.0f, 1.0f, 0.9f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.9f, 0.8f, 0.7f, 0.6f, 0.5f, 0.4f, 0.3f };
static float Forces4_0[1] = { 0.0f };
static float Forces4_1[1] = { 0.75f };
static float Forces5_0[1] = { 0.0f };
static float Forces5_1[1] = { 0.5f };
static float Forces6_0[2] = { 0.0f, 0.0f };
static float Forces6_1[2] = { 0.6f, 0.3f };
static float Forces7_0[10] = { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static float Forces7_1[10] = { 0.8f, 1.0f, 0.8f, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f, 1.0f, 0.8f };
static float Forces8_0[5] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static float Forces8_1[5] = { 0.2f, 0.2f, 0.2f, 0.2f, 0.2f };
static float Forces9_0[5] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static float Forces9_1[5] = { 0.5f, 0.0f, 0.0f, 0.2f, 0.0f };
static float Forces10_0[5] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static float Forces10_1[5] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f };

// 0x004DEFB0
mcCarFeedback::mcCarFeedback()
{
	for (int i = 0; i < MaxEffects; i++)
		Playing[i] = -1;
	Car = 0;
	Gear = 1;
	SetInterval(1.0f / 30.0f);
}

// 0x004DF000
mcCarFeedback::~mcCarFeedback()
{
}

// 0x004DF010
int mcCarFeedback::Reset(bool stopMotors)
{
	return vehFeedback::Reset(stopMotors);
}

// 0x004DF020
bool mcCarFeedback::GetEffect(int effect, Effect &motor0, Effect &motor1)
{
	bool found = true;
	switch (effect) {
	case 0:
		motor0.Length = Lengths[0];
		motor1.Length = Lengths[0];
		motor0.Forces = Forces0_0;
		motor1.Forces = Forces0_1;
		break;
	case 1:
		motor0.Priorities = HighPriorities;
		motor1.Priorities = HighPriorities;
		motor0.Length = Lengths[1];
		motor1.Length = Lengths[1];
		motor0.Forces = Forces1_0;
		motor1.Forces = Forces1_1;
		break;
	case 2:
		motor0.Length = Lengths[2];
		motor1.Length = Lengths[2];
		motor0.Forces = Forces2_0;
		motor1.Forces = Forces2_1;
		break;
	case 3:
		motor0.Priorities = HighPriorities;
		motor1.Priorities = HighPriorities;
		motor0.Length = Lengths[3];
		motor1.Length = Lengths[3];
		motor0.Forces = Forces3_0;
		motor1.Forces = Forces3_1;
		break;
	case 4:
		motor0.Length = Lengths[4];
		motor1.Length = Lengths[4];
		motor0.Forces = Forces4_0;
		motor1.Forces = Forces4_1;
		break;
	case 5:
		motor0.Length = Lengths[5];
		motor1.Length = Lengths[5];
		motor0.Forces = Forces5_0;
		motor1.Forces = Forces5_1;
		break;
	case 6:
		motor0.Length = Lengths[6];
		motor1.Length = Lengths[6];
		motor0.Forces = Forces6_0;
		motor1.Forces = Forces6_1;
		break;
	case 7:
		motor0.Length = Lengths[7];
		motor1.Length = Lengths[7];
		motor0.Forces = Forces7_0;
		motor1.Forces = Forces7_1;
		break;
	case 8:
		motor0.Length = Lengths[8];
		motor1.Length = Lengths[8];
		motor0.Forces = Forces8_0;
		motor1.Forces = Forces8_1;
		break;
	case 9:
		motor0.Length = Lengths[9];
		motor1.Length = Lengths[9];
		motor0.Forces = Forces9_0;
		motor1.Forces = Forces9_1;
		break;
	case 10:
		motor0.Length = Lengths[10];
		motor1.Length = Lengths[10];
		motor0.Forces = Forces10_0;
		motor1.Forces = Forces10_1;
		break;
	default:
		found = false;
		break;
	}
	return found;
}

// 0x004DF250
int mcCarFeedback::Update()
{
	if (Car) {
		vehCarSim *sim = Car->GetSim();
		int i;
		if (sim->Mode == vehCarSim::MODE_UNKNOWN1 && sim->Throttle > 0.0f)
			Play(EFFECT_6);
		for (i = 0; i < sim->WheelCount; i++) {
			if (sim->Wheels[i].Slip > 0.9f) {
				Play(EFFECT_SLIDE);
				break;
			}
		}
		float rate = 0.0f;
		for (i = 0; i < sim->WheelCount; i++) {
			if (sim->Wheels[i].BottomedOut) {
				rate = 10.0f;
				break;
			}
			if (rate < sim->Wheels[i].SuspensionRate)
				rate = sim->Wheels[i].SuspensionRate;
		}
		if (rate > 2.0f)
			Play(EFFECT_RUMBLE);
		if (sim->Speed > 10.0f) {
			bool has0 = false;
			bool has1 = false;
			bool has2 = false;
			for (i = 0; i < sim->WheelCount; i++) {
				if (sim->Wheels[i].OnGround) {
					switch (sim->Wheels[i].Material->Effect) {
					case 0:
						has0 = true;
						break;
					case 1:
						has1 = true;
						break;
					case 2:
						has2 = true;
						break;
					}
				}
			}
			if (has0)
				Play(EFFECT_GROUND0);
			if (has1)
				Play(EFFECT_GROUND1);
			if (has2)
				Play(EFFECT_GROUND2);
		}
		if (sim->Engine->IdleSpeed * 0.75f > sim->Engine->Speed)
			Play(EFFECT_RUMBLE);
		if (sim->Fluid && sim->Fluid->IsActive())
			Play(EFFECT_GROUND0);
	}
	return vehFeedback::Update();
}

// 0x004DF410
void mcCarFeedback::UpdateGear()
{
	if (Car)
		Gear = Car->GetSim()->Transmission->CurrentGear;
}

// 0x004DF430
void mcCarFeedback::Init(mcCar *car)
{
	Car = car;
}

// 0x004DF460
int mcCarFeedback::Play(int effect)
{
	if (!IsEnabled())
		return 0;
	Effect motor0;
	Effect motor1;
	motor0.Priorities = LowPriorities;
	motor1.Priorities = LowPriorities;
	int slot = -1;
	if (GetEffect(effect, motor0, motor1) == true) {
		for (int i = 0; i < MaxEffects; i++) {
			if (!Motors[0].Forces[i]) {
				Playing[i] = -1;
				if (slot == -1)
					slot = i;
			}
			if (effect == Playing[i])
				return 0;
			if (effect == EFFECT_RUMBLE && (Playing[i] == EFFECT_1 || Playing[i] == EFFECT_2 || Playing[i] == EFFECT_SLIDE))
				return 0;
		}
		Playing[slot] = effect;
		int added0 = AddEffect(0, motor0.Length, motor0.Forces, motor0.Priorities);
		int added1 = AddEffect(1, motor1.Length, motor1.Forces, motor1.Priorities);
		if (added0 && added1)
			return 1;
	}
	return 0;
}

// LINK merged what follows with functions of other files.
// 0x004069C0
void mcCarFeedback::Unknown004069C0(bool)
{
}
