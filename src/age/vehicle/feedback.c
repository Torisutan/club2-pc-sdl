#include "feedback.h"


static float BumpForces0[4] = { 1.0f, 0.0f, 1.0f, 0.0f };
static float BumpForces1[4] = { 1.0f, 0.9f, 0.7f, 0.4f };
static int BumpPriorities[4] = { 1, 1, 1, 1 };

// 0x005758A0
vehFeedback::vehFeedback()
{
	Enabled = false;
	Unknown08 = -1;
	Device = 0;
	MaxInterval = 3.0f;
	Interval = 0.1f;
	for (int i = 0; i < MaxEffects; i++) {
		Motors[0].EffectCount = 0;
		Motors[0].Forces[i] = 0;
		Motors[0].Priorities[i] = 0;
		Motors[0].Positions[i] = -1;
		Motors[0].Lengths[i] = 0;
		Motors[1].EffectCount = 0;
		Motors[1].Forces[i] = 0;
		Motors[1].Priorities[i] = 0;
		Motors[1].Positions[i] = -1;
		Motors[1].Lengths[i] = 0;
	}
	Forces[0] = 0.0f;
	Forces[1] = 0.0f;
}

// 0x00575930
vehFeedback::~vehFeedback()
{
	Reset(true);
}

// 0x00575510
int vehFeedback::Enable(bool enable)
{
	if (Device) {
		Enabled = enable;
		return 1;
	}
	return 0;
}

// 0x00575530
int vehFeedback::SetInterval(float interval)
{
	if (interval < MaxInterval) {
		Interval = interval;
		return 1;
	}
	return 0;
}

// 0x00575560
int vehFeedback::SetForce(int motor, float force)
{
	if (Device) {
		Forces[motor] = force;
		Timers[motor].Reset();
	}
	return 0;
}

// 0x00575590
int vehFeedback::AddEffect(int motor, int length, const float *forces, const int *priorities)
{
	for (int i = 0; i < MaxEffects; i++) {
		if (Motors[motor].Forces[i] == 0) {
			Motors[motor].Forces[i] = forces;
			Motors[motor].Priorities[i] = priorities;
			Motors[motor].Lengths[i] = length;
			Motors[motor].Positions[i] = 0;
			Motors[motor].EffectCount++;
			return 1;
		}
	}
	return 0;
}

// 0x00575600
int vehFeedback::Play(int effect)
{
	if (effect == 0) {
		if (AddEffect(0, 4, BumpForces0, BumpPriorities) && AddEffect(1, 4, BumpForces1, BumpPriorities))
			return 1;
	}
	return 0;
}

// 0x00575650
int vehFeedback::Reset(bool stopMotors)
{
	for (int i = 0; i < MaxEffects; i++) {
		Motors[0].Forces[i] = 0;
		Motors[0].Priorities[i] = 0;
		Motors[0].Lengths[i] = 0;
		Motors[0].Positions[i] = -1;
		Motors[0].EffectCount = 0;
		Motors[1].Forces[i] = 0;
		Motors[1].Priorities[i] = 0;
		Motors[1].Lengths[i] = 0;
		Motors[1].Positions[i] = -1;
		Motors[1].EffectCount = 0;
	}
	if (Device && stopMotors == true) {
		SetForce(0, 0.0f);
		SetForce(1, 0.0f);
	}
	return 1;
}

// The force of the effect with the highest priority. Moves every effect on by one and drops the ones that are over.
// 0x005756C0
float vehFeedback::NextForce(int motor)
{
	float best = 0.0f;
	int bestPriority = -1;
	for (int i = 0; i < MaxEffects; i++) {
		if (Motors[motor].Forces[i]) {
			int position = Motors[motor].Positions[i]++;
			if (position < Motors[motor].Lengths[i]) {
				int priority = Motors[motor].Priorities[i][position];
				float force = Motors[motor].Forces[i][position];
				if (priority > bestPriority) {
					bestPriority = priority;
					best = force;
				} else if (priority == bestPriority && force > best) {
					best = force;
				}
			}
			if (Motors[motor].Positions[i] == Motors[motor].Lengths[i]) {
				Motors[motor].Forces[i] = 0;
				Motors[motor].Priorities[i] = 0;
				Motors[motor].Positions[i] = -1;
				Motors[motor].Lengths[i] = 0;
				Motors[motor].EffectCount--;
			}
		}
	}
	return best;
}

// 0x005757D0
int vehFeedback::Update()
{
	if (Device) {
		int count = GetMotorCount();
		for (int i = 0; i < count; i++) {
			if (Timers[i].Time() > Interval) {
				if (Motors[i].EffectCount > 0) {
					float force = NextForce(i);
					if (Forces[i] != force)
						SetForce(i, force);
				} else if (0.0f < Forces[i]) {
					SetForce(i, 0.0f);
				}
			}
		}
		return 1;
	}
	return 0;
}

// LINK merged what follows with functions of other files.
// 0x004E5470
void vehFeedback::SetDevice(const ioPad *device)
{
	Device = device;
}
