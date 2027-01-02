// Names: see forcefeedback.h.
#include "forcefeedback.h"
#include "core/output.h"
#include "vector/mathutil.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <string.h>


ioForceFeedback FORCEFEEDBACK;                           // 0x0085D3F8, a pointer there

// What was played last.
static SDL_HapticEffect Values[ioForceFeedback::MaxChannels][ioForceFeedback::ForceTypeCount];

// From 10000 to the 32767 of SDL, rounded away from zero, because it rounds towards zero on the way back.
static int ToLevel(int value)
{
	if (value < 0)
		return -ToLevel(-value);
	return (SDL_min(value, 10000) * SDL_MAX_SINT16 + 9999) / 10000;
}

// 0x00600630
void ioForceFeedback::Begin()
{
	memset(Effects, -1, sizeof(Effects));
	if (!SDL_InitSubSystem(SDL_INIT_HAPTIC)) {
		Errorf("No force feedback: %s", SDL_GetError());
		return;
	}
	for (int i = 0; i < MaxChannels; i++) {
		if (ioJoystick::GetStick(i).IsWheel()) {
			Devices[i] = SDL_OpenHapticFromJoystick(ioJoystick::GetStick(i).m_Device);
			if (Devices[i])
				SDL_SetHapticAutocenter(Devices[i], 0);
		}
	}
}

// 0x006025F0
void ioForceFeedback::End()
{
	for (int i = 0; i < MaxChannels; i++) {
		if (Devices[i])
			SDL_CloseHaptic(Devices[i]);
	}
	memset(this, 0, sizeof(*this));
	SDL_QuitSubSystem(SDL_INIT_HAPTIC);
}

void ioForceFeedback::Start(int channel, int type)
{
	if (Effects[channel][type] != -1 && SDL_RunHapticEffect(Devices[channel], Effects[channel][type], 1))
		Playing[channel][type] = true;
}

// 0x00601C60
void ioForceFeedback::Stop(int channel, int type)
{
	if (Playing[channel][type]) {
		SDL_StopHapticEffect(Devices[channel], Effects[channel][type]);
		Playing[channel][type] = false;
	}
}

void ioForceFeedback::StopAll()
{
	for (int i = 0; i < MaxChannels; i++) {
		for (int j = 0; j < ForceTypeCount; j++)
			Stop(i, j);
	}
}

void ioForceFeedback::Play(int channel, int type, const SDL_HapticEffect &effect)
{
	SDL_Haptic *device = Devices[channel];
	int &number = Effects[channel][type];
	SDL_HapticEffect &last = Values[channel][type];

	if (number != -1 && last.type != effect.type) {
		SDL_DestroyHapticEffect(device, number);
		number = -1;
		Playing[channel][type] = false;
	}
	if (number == -1) {
		number = SDL_CreateHapticEffect(device, &effect);
		last = effect;
	} else if (memcmp(&last, &effect, sizeof(effect)) != 0 && SDL_UpdateHapticEffect(device, number, &effect)) {
		last = effect;
	}
	if (!Playing[channel][type] || effect.constant.length != SDL_HAPTIC_INFINITY)
		Start(channel, type);
}

// 0x00602F80, 0x00603140
void ioForceFeedback::PlayCondition(int channel, int type, int effectType, int offset, int saturation, int coefficient, int direction)
{
	SDL_HapticEffect effect;
	memset(&effect, 0, sizeof(effect));
	SDL_HapticCondition &condition = effect.condition;
	condition.type = (SDL_HapticEffectType)effectType;
	condition.direction.type = SDL_HAPTIC_CARTESIAN;
	condition.direction.dir[0] = 1;
	condition.direction.dir[1] = direction;
	condition.length = SDL_HAPTIC_INFINITY;
	condition.center[0] = (Sint16)ToLevel(offset);
	condition.right_coeff[0] = condition.left_coeff[0] = (Sint16)ToLevel(coefficient);
	condition.right_sat[0] = condition.left_sat[0] = (Uint16)(ToLevel(saturation) * 2);
	condition.right_coeff[1] = condition.left_coeff[1] = (Sint16)ToLevel(8000);
	condition.right_sat[1] = condition.left_sat[1] = (Uint16)(ToLevel(8000) * 2);
	condition.deadband[1] = (Uint16)(ToLevel(500) * 2);
	Play(channel, type, effect);
}

// 0x00602970, 0x00602B20
void ioForceFeedback::PlayPeriodic(int channel, int type, int effectType, int magnitude, int period, unsigned int length, int fade)
{
	SDL_HapticEffect effect;
	memset(&effect, 0, sizeof(effect));
	SDL_HapticPeriodic &periodic = effect.periodic;
	periodic.type = (SDL_HapticEffectType)effectType;
	periodic.direction.type = SDL_HAPTIC_CARTESIAN;
	periodic.direction.dir[0] = 1;
	periodic.length = length;
	periodic.period = (Uint16)period;
	periodic.magnitude = (Sint16)ToLevel(magnitude);
	periodic.fade_length = (Uint16)fade;
	Play(channel, type, effect);
}

// 0x006009F0
void ioForceFeedback::PlaySpring(int channel, int offset, int saturation, int coefficient)
{
	if (IsConnected(channel) && !Airborne[channel] && !Playing[channel][SLIPPERY_ROAD])
		PlayCondition(channel, SPRING, SDL_HAPTIC_SPRING, offset, saturation, coefficient, 1);
}

// 0x00600C50, 0x00600E20
void ioForceFeedback::PlayConstant(int channel, int magnitude, int direction)
{
	if (IsConnected(channel) && !Airborne[channel]) {
		SDL_HapticEffect effect;
		memset(&effect, 0, sizeof(effect));
		SDL_HapticConstant &constant = effect.constant;
		constant.type = SDL_HAPTIC_CONSTANT;
		constant.direction.type = SDL_HAPTIC_CARTESIAN;
		constant.direction.dir[0] = 1;
		constant.length = SDL_HAPTIC_INFINITY;
		constant.level = (Sint16)ToLevel((int)roundf(sinf(direction * (PI / 180.0f)) * magnitude));
		Play(channel, CONSTANT, effect);
	}
}

// 0x00600E60
void ioForceFeedback::PlayDamper(int channel, int coefficient)
{
	if (IsConnected(channel) && !Airborne[channel] && !Playing[channel][SLIPPERY_ROAD])
		PlayCondition(channel, DAMPER, SDL_HAPTIC_DAMPER, 0, 10000, coefficient, 0);
}

// 0x00601050
void ioForceFeedback::PlayFrontalCollision(int channel, int magnitude)
{
	if (IsConnected(channel))
		PlayPeriodic(channel, FRONTAL_COLLISION, SDL_HAPTIC_SQUARE, magnitude, 75, 150, 20);
}

// 0x00601270
void ioForceFeedback::PlayDirtRoad(int channel, int magnitude)
{
	if (IsConnected(channel) && !Airborne[channel])
		PlayPeriodic(channel, DIRT_ROAD, SDL_HAPTIC_SINE, magnitude, 65, SDL_HAPTIC_INFINITY, 0);
}

// 0x00601460
void ioForceFeedback::PlayBumpyRoad(int channel, int magnitude)
{
	if (IsConnected(channel) && !Airborne[channel])
		PlayPeriodic(channel, BUMPY_ROAD, SDL_HAPTIC_SQUARE, magnitude, 100, SDL_HAPTIC_INFINITY, 0);
}

// 0x00601650
void ioForceFeedback::PlaySlipperyRoad(int channel, int magnitude)
{
	if (IsConnected(channel) && !Airborne[channel]) {
		StopDamper(channel);
		StopSpring(channel);
		PlayCondition(channel, SLIPPERY_ROAD, SDL_HAPTIC_DAMPER, 0, 10000, -magnitude, 0);
	}
}

// 0x00601880
void ioForceFeedback::PlaySurface(int channel, int type, int magnitude, int period)
{
	static const int Shapes[] = { SDL_HAPTIC_SINE, SDL_HAPTIC_SQUARE, SDL_HAPTIC_TRIANGLE, SDL_HAPTIC_SAWTOOTHUP, SDL_HAPTIC_SAWTOOTHDOWN };

	if (IsConnected(channel) && !Airborne[channel])
		PlayPeriodic(channel, SURFACE, Shapes[type], magnitude, SDL_clamp(period, 0, 150), SDL_HAPTIC_INFINITY, 0);
}

// 0x00602190
void ioForceFeedback::PlayAirborne(int channel)
{
	if (IsConnected(channel) && !Airborne[channel]) {
		Airborne[channel] = true;
		for (int i = 0; i < ForceTypeCount; i++) {
			Resume[channel][i] = Playing[channel][i] && i != FRONTAL_COLLISION;
			if (Resume[channel][i])
				Stop(channel, i);
		}
	}
}

// 0x006022D0
void ioForceFeedback::StopAirborne(int channel)
{
	if (IsConnected(channel) && Airborne[channel]) {
		Airborne[channel] = false;
		for (int i = 0; i < ForceTypeCount; i++) {
			if (Resume[channel][i])
				Start(channel, i);
		}
	}
}
