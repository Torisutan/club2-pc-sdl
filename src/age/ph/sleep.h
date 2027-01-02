// The file and class names are those of later versions of the engine as far as we know them. The other names are ours.
#ifndef PH_SLEEP_H
#define PH_SLEEP_H

#include "vector/transform.h"

class phInertialCS;

// Decides when an object that hardly moves can stop. The sums hide a small shaking to and fro.
class phSleep {
public:
	enum { ASLEEP, AWAKE, READY };

	phSleep() { Init(0); }
	void Init(phInertialCS *inertialCS);
	void Reset();
	void Restart();
	void PutToSleep();
	void Update();
	bool IsReady() const { return State == READY; }
	bool IsAwake() const { return State == AWAKE; }
	bool IsAsleep() const { return State == ASLEEP; }
	bool IsTestedAsleep() const { return TestedAsleep; }
	void SetTestedAsleep(bool on) { TestedAsleep = on; }

private:
	bool IsStill();
	bool IsSlow(float maxSpeed2, float maxAngSpeed2) const;
	bool HasNotMoved() const;

	int State;                           // +0x00
	phInertialCS *InertialCS;            // +0x04
	int StillSamples;                    // +0x08
	int FrozenSamples;                   // +0x0C
	bool TestedAsleep;                   // +0x10
	Vector3 VelocitySum;                 // +0x14
	Vector3 AngVelocitySum;              // +0x20
	Transform Start;                     // +0x2C, where it was MoveSamples ago
	int MoveSamples;                     // +0x48

public:
	static float MaxSpeed2;
	static float MaxAngSpeed2;

private:
	static int SamplesToSleep;
	static int SamplesToReady;
	static bool TestMovement;
	static int SamplesToMove;
	static float SpeedScale;
	static float MoveSpeedScale;
	static float AngSpeedScale;
	static float MoveAngSpeedScale;
};

#endif
