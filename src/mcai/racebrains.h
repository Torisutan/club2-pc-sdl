// The names are ours. The code of these is at 0x004BCF00 to 0x004BF2BF.
#ifndef MCAI_RACEBRAINS_H
#define MCAI_RACEBRAINS_H

#include "mcai/brain.h"
#include "mcai/railnetwork.h"
#include "vector/vector2.h"

class mcRaceCTF;
class mcRaceDetonate;

// A place that a brain can drive to as if it was a racer.
class aiTargetPlace : public aiObstacle {
public:
	aiTargetPlace();                                     // 0x004BCF80
	virtual ~aiTargetPlace() {}

	virtual const Matrix34 &GetObstacleMatrix() { return Matrix; }
	virtual const Vector3 &GetVelocity() { return Velocity; }
	virtual float GetSize(Vector2 &size)
	{
		size.Set(0.5f, 0.5f);
		return 0.5f;
	}
	virtual int Virtual14() { return 6; }

	void SetPosition(const Vector3 &position) { Matrix.d = position; }

	Matrix34 Matrix;                                     // +0x10
	Vector3 Velocity;                                    // +0x40
};

// For an opponent in a race.
class aiRaceBrain : public aiBrain {
public:
	aiRaceBrain(aiOpponent *opponent, aiPathGraph *pathGraph, aiShortcut *preRacePath, int index);	// 0x004BF260
	virtual ~aiRaceBrain();

	virtual void Reset();
	virtual void UpdateBeforeStart();
	virtual void ResetGoal();
	virtual aiObstacle *GetTarget();
	virtual bool HasEscaped();
	virtual void UpdateState();
	virtual void UpdateCar();
	virtual bool TryRam(mcRacer *racer);
	virtual bool TryFishtail(mcRacer *racer);
	virtual bool TryBlock(mcRacer *racer);
	virtual bool TryAttackCop(mcRacer *racer);
	virtual bool TryUseSST();

	// These look at the two cars.
	static bool CanRam(const Vector3 &position, const Vector3 &velocity, const Vector3 &otherPosition, const Vector3 &otherVelocity,
		bool always);
	static bool CanFishtail(const Vector3 &position, const Vector3 &velocity, const Vector3 &otherPosition, const Vector3 &otherVelocity,
		bool random);

private:
	void SetIndex(int index);
	bool IsWayStraight();                                // long enough for the slipstream turbo

	static bool CanBlock(const Vector3 &position, const Vector3 &velocity, const Vector3 &otherPosition, const Vector3 &otherVelocity);
	static bool CanAttackCop(const Vector3 &toCop, const Vector3 &toRacer, const Vector3 &direction, const Vector3 &, const Vector3 &,
		const Vector3 &velocity, const Vector3 &, const Vector3 &copVelocity);

	static float LastRamTime;                            // 0x00699080

	static const float BlockMaxDistance;                // 0x00643CC8
	static const float BlockMaxSide;
	static const float BlockMinCos;                     // between the directions of the two cars
	static const float BlockMinSpeedRatio;
	static const float BlockMinSpeed;
	static const float BlockChance;
	static const float RamMaxDistance;                  // how far the other car is ahead
	static const float RamMinDistance;
	static const float RamMaxSide;                      // and to the side
	static const float RamMinSide;
	static const float RamMinCos;
	static const float RamMinCosTowards;                // while the car already drives to the other one
	static const float RamMaxSpeedRatio;
	static const float RamMinSpeedRatio;
	static const float RamMinSpeed;
	static const float RamChance;
	static const float RamDelay;                        // from one to the next, for all opponents together
	static const float RamTime;
	static const float FishtailMaxDistance;
	static const float FishtailMinDistance;
	static const float FishtailMaxSide;
	static const float FishtailMinSide;
	static const float FishtailMinCos;
	static const float FishtailMinCosTowards;
	static const float FishtailMaxSpeedRatio;
	static const float FishtailMinSpeedRatio;
	static const float FishtailMinSpeed;
	static const float FishtailChance;

	int Index;                                           // +0x3D8, among the opponents
	bool Finished;                                       // +0x3DC
};

// For the race to capture the flag.
class aiCTFBrain : public aiBrain {
public:
	aiCTFBrain(aiOpponent *opponent);                    // 0x004BD150
	virtual ~aiCTFBrain();

	virtual void Init();
	virtual void Reset();
	virtual aiObstacle *GetTarget() { return Target; }   // 0x004BD010
	virtual void UpdateState();
	virtual void Virtual30();

private:
	int CountCloser(const Vector3 &position);            // how many others on the way to it are closer
	const Vector3 &FindFreeNode();
	void UpdateEscape();

	mcRaceCTF *RaceCTF;                                  // +0x3D8
	aiObstacle *Target;                                  // +0x3DC, a racer or Place
	aiTargetPlace Place;                                 // +0x3E0
	float StealthTime;                                   // +0x42C, until it finds out again where a hidden car is
	float EscapeTime;                                    // +0x430, that it still drives to EscapePosition
	Vector3 EscapePosition;                              // +0x434
	bool TargetAbove;                                    // +0x440, the target is higher, so it looks for a ramp
	bool OnFreeway;                                      // +0x441
};

// For the race with the bomb.
class aiDetonateBrain : public aiBrain {
public:
	aiDetonateBrain(aiOpponent *opponent);               // 0x004BDC40
	virtual ~aiDetonateBrain();

	virtual void Init();
	virtual void Reset();
	virtual aiObstacle *GetTarget() { return Target; }
	virtual void UpdateState();
	virtual void Virtual30();

private:
	enum { MODE_NONE, MODE_CARRIER, MODE_BOMB, MODE_GOAL };

	int CountCloser(const Vector3 &position);
	const Vector3 &FindFreeNode();
	void UpdateEscape();

	mcRaceDetonate *RaceDetonate;                        // +0x3D8
	aiObstacle *Target;                                  // +0x3DC, a racer or Place
	aiTargetPlace Place;                                 // +0x3E0
	float StealthTime;                                   // +0x42C
	int Mode;                                            // +0x430
	float EscapeTime;                                    // +0x434
	Vector3 EscapePosition;                              // +0x438
	bool TargetAbove;                                    // +0x444
	bool OnFreeway;                                      // +0x445
};

#endif
