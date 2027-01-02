// The forces that a wheel plays. The names are ours, close to those in the messages of the exe.
#ifndef INPUT_FORCEFEEDBACK_H
#define INPUT_FORCEFEEDBACK_H

#include "joystick.h"

struct SDL_Haptic;
union SDL_HapticEffect;

// A channel is the number of a joystick. Saturations, coefficients and magnitudes go up to 10000, a direction is in degrees, a period
// in milliseconds. Every force keeps the values it was last played with, so that the device is only told when they change.
class ioForceFeedback {
public:
	enum { MaxChannels = ioJoystick::MaxSticks };

	enum ForceType {
		SPRING,
		CONSTANT,
		DAMPER,
		FRONTAL_COLLISION,
		DIRT_ROAD,
		BUMPY_ROAD,
		SLIPPERY_ROAD,
		SURFACE,
		ForceTypeCount
	};

	enum SurfaceType {
		SURFACE_SINE,
		SURFACE_SQUARE,
		SURFACE_TRIANGLE,
		SURFACE_SAWTOOTH_UP,
		SURFACE_SAWTOOTH_DOWN
	};

	void Begin();                                        // after the joysticks
	void End();

	bool IsConnected(int channel) const { return channel >= 0 && channel < MaxChannels && Devices[channel]; }	// 0x006006C0

	void PlaySpring(int channel, int offset, int saturation, int coefficient);
	void PlayConstant(int channel, int magnitude, int direction);
	void PlayDamper(int channel, int coefficient);
	void PlayFrontalCollision(int channel, int magnitude);
	void PlayDirtRoad(int channel, int magnitude);
	void PlayBumpyRoad(int channel, int magnitude);
	void PlaySlipperyRoad(int channel, int magnitude);
	void PlaySurface(int channel, int type, int magnitude, int period);
	void PlayAirborne(int channel);                      // no forces until StopAirborne

	void StopSpring(int channel) { Stop(channel, SPRING); }                 // 0x006007F0
	void StopConstant(int channel) { Stop(channel, CONSTANT); }             // 0x006020F0
	void StopDamper(int channel) { Stop(channel, DAMPER); }                 // 0x00600880
	void StopDirtRoad(int channel) { Stop(channel, DIRT_ROAD); }            // 0x00602110
	void StopBumpyRoad(int channel) { Stop(channel, BUMPY_ROAD); }          // 0x00602130
	void StopSlipperyRoad(int channel) { Stop(channel, SLIPPERY_ROAD); }    // 0x00602150
	void StopSurface(int channel) { Stop(channel, SURFACE); }               // 0x00602170
	void StopAirborne(int channel);
	void StopAll();                                      // while the window does not have the focus

	bool Airborne[MaxChannels];

private:
	void Play(int channel, int type, const SDL_HapticEffect &effect);
	void Start(int channel, int type);
	void Stop(int channel, int type);
	void PlayCondition(int channel, int type, int effectType, int offset, int saturation, int coefficient, int direction);
	void PlayPeriodic(int channel, int type, int effectType, int magnitude, int period, unsigned int length, int fade);

	SDL_Haptic *Devices[MaxChannels];
	int Effects[MaxChannels][ForceTypeCount];            // the numbers that SDL has for them, -1 for none
	bool Playing[MaxChannels][ForceTypeCount];
	bool Resume[MaxChannels][ForceTypeCount];            // after the car has landed
};

extern ioForceFeedback FORCEFEEDBACK;

#endif
