// The effects that DirectInput plays on a wheel or joystick. All names are ours, except those of DirectInput; the messages speak
// of channels, and of periodic, constant and condition effects.
// The types are those of dinput.h, written without its names (DWORD, LONG, HRESULT) to keep windows.h out of the game.
#ifndef INPUT_FORCE_H
#define INPUT_FORCE_H

struct IDirectInputDevice8A;
struct IDirectInputEffect;
struct _GUID;

// The effects of one kind, for every channel.
class ioForce {
public:
	enum { MaxChannels = 2, MaxEffects = 8 };

	ioForce();

	void Clear();
	long Start(int channel, int effect, IDirectInputDevice8A **device);
	long Stop(int channel, int effect, IDirectInputDevice8A **device);
	long Unload(int channel, int effect, IDirectInputDevice8A **device);

	bool Playing[MaxChannels][MaxEffects];                 // +0x00
	IDirectInputEffect *Effects[MaxChannels][MaxEffects];  // +0x10
};

class ioPeriodicForce : public ioForce {
public:
	ioPeriodicForce();

	long Create(int channel, int effect, IDirectInputDevice8A **device, unsigned long flags, unsigned long duration, unsigned long samplePeriod, unsigned long gain,
		unsigned long triggerButton, unsigned long triggerRepeat, unsigned long axisCount, unsigned long axis0, unsigned long axis1, long direction0, long direction1,
		unsigned long magnitude, long offset, unsigned long phase, unsigned long period, unsigned long startDelay,
		unsigned long attackLevel, unsigned long attackTime, unsigned long fadeLevel, unsigned long fadeTime, const _GUID &type);
	long Update(int channel, int effect, unsigned long flags, unsigned long duration, unsigned long samplePeriod, unsigned long gain,
		unsigned long triggerButton, unsigned long triggerRepeat, unsigned long axisCount, unsigned long axis0, unsigned long axis1, long direction0, long direction1,
		unsigned long magnitude, long offset, unsigned long phase, unsigned long period, unsigned long startDelay,
		unsigned long attackLevel, unsigned long attackTime, unsigned long fadeLevel, unsigned long fadeTime);
};

class ioConstantForce : public ioForce {
public:
	ioConstantForce();

	long Create(int channel, int effect, IDirectInputDevice8A **device, unsigned long flags, unsigned long duration, unsigned long samplePeriod, unsigned long gain,
		unsigned long triggerButton, unsigned long triggerRepeat, unsigned long axisCount, unsigned long axis0, unsigned long axis1, long direction0, long direction1,
		long magnitude, unsigned long startDelay,
		unsigned long attackLevel, unsigned long attackTime, unsigned long fadeLevel, unsigned long fadeTime, const _GUID &type);
	long Update(int channel, int effect, unsigned long flags, unsigned long duration, unsigned long samplePeriod, unsigned long gain,
		unsigned long triggerButton, unsigned long triggerRepeat, unsigned long axisCount, unsigned long axis0, unsigned long axis1, long direction0, long direction1,
		long magnitude, unsigned long startDelay,
		unsigned long attackLevel, unsigned long attackTime, unsigned long fadeLevel, unsigned long fadeTime);
};

// A force that depends on the position or the speed of the wheel: a spring or a damper.
class ioConditionForce : public ioForce {
public:
	ioConditionForce();

	long Create(int channel, int effect, IDirectInputDevice8A **device, unsigned long flags, unsigned long duration, unsigned long samplePeriod, unsigned long gain,
		unsigned long triggerButton, unsigned long triggerRepeat, unsigned long axisCount, unsigned long axis0, unsigned long axis1, long direction0, long direction1,
		long offset, long positiveCoefficient, long negativeCoefficient, unsigned long positiveSaturation, unsigned long negativeSaturation, long deadBand,
		unsigned long startDelay, const _GUID &type);
	long Update(int channel, int effect, unsigned long flags, unsigned long duration, unsigned long samplePeriod, unsigned long gain,
		unsigned long triggerButton, unsigned long triggerRepeat, unsigned long axisCount, unsigned long axis0, unsigned long axis1, long direction0, long direction1,
		long offset, long positiveCoefficient, long negativeCoefficient, unsigned long positiveSaturation, unsigned long negativeSaturation, long deadBand,
		unsigned long startDelay);
};

// Prints to the debugger.
void DebugPrint(const char *format, ...);

#endif
