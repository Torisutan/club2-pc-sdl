// The forces that a wheel or joystick plays. The names are ours, close to those in the messages.
#ifndef INPUT_FORCEFEEDBACK_H
#define INPUT_FORCEFEEDBACK_H

#include "force.h"

struct HWND__;

// Saturations, coefficients and magnitudes go up to 10000, a direction is in degrees, a period in milliseconds.
// Every kind of force keeps the values it was last played with, so that DirectInput is only called when they change.
class ioForceFeedback {
public:
	enum { MaxChannels = 2 };

	enum ForceType {
		SPRING,
		CONSTANT,
		DAMPER,
		SIDE_COLLISION,
		FRONTAL_COLLISION,
		DIRT_ROAD,
		BUMPY_ROAD,
		SLIPPERY_ROAD,
		SURFACE,
		AIRBORNE,
		ForceTypeCount
	};

	enum SurfaceType {
		SURFACE_SINE,
		SURFACE_SQUARE,
		SURFACE_TRIANGLE,
		SURFACE_SAWTOOTH_UP,
		SURFACE_SAWTOOTH_DOWN
	};

	ioForceFeedback(HWND__ *window);

	bool IsConnected(int channel);
	bool IsPlaying(int channel, int type);

	void PlaySpring(int channel, int offset, int saturation, int coefficient);
	void PlayConstant(int channel, int magnitude);
	void PlayConstant(int channel, int magnitude, int direction);
	void PlayDamper(int channel, int coefficient);
	void PlayFrontalCollision(int channel, int magnitude);
	void PlayDirtRoad(int channel, int magnitude);
	void PlayBumpyRoad(int channel, int magnitude);
	void PlaySlipperyRoad(int channel, int magnitude);
	void PlaySurface(int channel, int type, int magnitude, int period);
	void PlayAirborne(int channel);

	void Stop(int channel, int type);
	void StopSpring(int channel);
	void StopConstant(int channel);
	void StopDamper(int channel);
	void StopDirtRoad(int channel);
	void StopBumpyRoad(int channel);
	void StopSlipperyRoad(int channel);
	void StopSurface(int channel);
	void StopAirborne(int channel);

private:
	// Which effect of a kind plays what
	enum { CONDITION_SPRING, CONDITION_DAMPER, CONDITION_SLIPPERY_ROAD };
	enum { CONSTANT_CONSTANT, CONSTANT_SIDE_COLLISION };
	enum { PERIODIC_FRONTAL_COLLISION, PERIODIC_DIRT_ROAD, PERIODIC_BUMPY_ROAD, PERIODIC_SURFACE };

	struct SpringValues {
		int Offset;
		int Saturation;
		int Coefficient;
	};

	struct ConstantValues {
		int Magnitude;
		int Direction;
	};

	struct SurfaceValues {
		int Type;
		int Magnitude;
		int Period;
	};

	void Clear();
	void Begin(HWND__ *window);
	void InitSineTable();

	bool IsSameSpring(int channel, int offset, int saturation, int coefficient);
	bool IsSameConstant(int channel, int magnitude);
	bool IsSameDamper(int channel, int coefficient);
	bool IsSameFrontalCollision(int channel, int magnitude);
	bool IsSameDirtRoad(int channel, int magnitude);
	bool IsSameBumpyRoad(int channel, int magnitude);
	bool IsSameSlipperyRoad(int channel, int magnitude);
	bool IsSameSurface(int channel, int type, int magnitude, int period);

	char Unknown0000[0x2000];                            // +0x0000

public:
	bool Airborne[MaxChannels];                          // +0x2000

private:
	ioForce Unknown2004;                                 // +0x2004
	ioConditionForce Condition;                          // +0x2054
	ioConstantForce Constant;                            // +0x20A4
	ioPeriodicForce Periodic;                            // +0x20F4
	ioPeriodicForce Unknown2144;                         // +0x2144, one of the three kinds, never played
	bool ResumeDamper[MaxChannels];                      // +0x2194, after the slippery road
	bool ResumeSpring[MaxChannels];                      // +0x2196
	bool ResumeForces[MaxChannels][ForceTypeCount];      // +0x2198, after the car has landed
	int SineTable[360];                                  // +0x21AC, times 1000
	SpringValues SpringForce[MaxChannels];               // +0x274C
	ConstantValues ConstantForce[MaxChannels];           // +0x2764
	int DamperForce[MaxChannels];                        // +0x2774
	ConstantValues SideCollisionForce[MaxChannels];      // +0x277C
	int FrontalCollisionForce[MaxChannels];              // +0x278C
	int DirtRoadForce[MaxChannels];                      // +0x2794
	int BumpyRoadForce[MaxChannels];                     // +0x279C
	int SlipperyRoadForce[MaxChannels];                  // +0x27A4
	SurfaceValues SurfaceForce[MaxChannels];             // +0x27AC
};

extern ioForceFeedback *FORCEFEEDBACK;

#endif
