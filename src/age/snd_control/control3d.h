// All names here are ours, the file name too. That these classes had a file of their own shows in the code of the default
// constructor of snd3DControl (it does not know which registers that of sndControl leaves alone) and in the static data.
#ifndef SND_CONTROL_CONTROL3D_H
#define SND_CONTROL_CONTROL3D_H

#include "snd_control/control.h"
#include "vector/matrix34.h"
#include "vector/vector3.h"

// A camera that hears the sounds with a position.
class sndListener {
public:
	sndListener();

	void Reset();
	void Update();

	Matrix34 Matrix;                     // +0x00
	Vector3 Position;                    // +0x30, where distances are measured from
	bool Moved;                          // +0x3C, jumped to another place: no Doppler effect
	Matrix34 LastMatrix;                 // +0x40
	Vector3 LastPosition;                // +0x70
};

// A sound with a position in the world.
class snd3DControl : public sndControl {
public:
	enum {
		PanMode = 0x07,
		PanHalf = 0x02,              // only half as far to the side, and never behind
		PanRandom = 0x03,
		PanCenter = 0x01,
		Doppler = 0x08,
		DopplerWeak = 0x10,
		DopplerStrong = 0x20,
		DopplerDistance = 0x40       // by the distance instead of the speed
	};

	snd3DControl();
	snd3DControl(const char *name);
	~snd3DControl();

	virtual void Play();
	virtual void Stop();
	virtual float GetVolume();
	virtual float GetFrequency()
	{
		float frequency = Frequency;
		if (!HardwareDoppler)
			frequency *= DopplerScale;
		return frequency;
	}
	virtual void Update(unsigned short changes);
	virtual void Update();

	void SetRadius(float inner, float outer);
	void SetPosition(const Vector3 &position) { Position = position; Changes |= PositionChanged; }
	void SetFlags(int flags) { Flags |= flags; }
	void ClearFlags(int flags) { Flags &= ~flags; }
	bool IsIdle() const { return Idle; }
	float GetDistanceVolume() const { return DistanceVolume; }

	static void SetDopplerFactor(float factor) { DopplerFactor = factor; }

	static void SetListener(const Matrix34 &matrix, const Vector3 *position, bool moved);
	static void UpdateListeners();

	static bool HardwarePositional;
	static bool HardwareDoppler;

protected:
	enum { MaxListeners = 4 };

	void ComputeSquaredRadius();
	void ComputeSound(const sndListener &listener, const Vector3 &position, float *volume, float *pan);
	void UpdateSound();

	Vector3 Position;                    // +0x38
	Vector3 LastPosition;                // +0x44
	float InnerRadius;                   // +0x50, full volume inside
	float OuterRadius;                   // +0x54, silent outside
	float OuterRadius2;                  // +0x58, squared
	float DistanceVolume;                // +0x5C
	float DopplerScale;                  // +0x60
	bool Idle;                           // +0x64, Update does not have to start the sound again
	char Listener;                       // +0x65, the nearest
	int Flags;                           // +0x68

	static int ListenerCount;
	static sndListener Listeners[MaxListeners];
	static float DefaultOuterRadius;
	static float DefaultInnerRadius;
	static float DopplerFactor;
};

#endif
