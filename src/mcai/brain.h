// The file name is brain.cpp, aiBrain and EnterPersonality are in the messages. The other names are ours; those of the personality follow
// what the race files call it (mcRaceOpponent).
#ifndef MCAI_BRAIN_H
#define MCAI_BRAIN_H

#include "mcai/drivegoal.h"
#include "mcai/raceline.h"
#include "mcai/state.h"
#include "vector/matrix34.h"

class aiCarInput;
class aiObstacle;
class aiOpponent;
class aiPathGraph;
class mcCar;
class mcRacer;
struct aiShortcut;

// Decides where a car of the computer drives. The base class drives a race.
class aiBrain {
public:
	enum { TYPE_BASE, TYPE_COP, TYPE_HOOKMAN, TYPE_RACE, TYPE_CTF, TYPE_DETONATE };

	enum {
		STATE_IDLE,
		STATE_RACE,
		STATE_SHORTCUT,
		STATE_PATROL,
		STATE_PATROL_ROUTE,
		STATE_CHASE,
		STATE_ATTACK,
		STATE_BLOCK,
		STATE_AVOID_SST
	};

	// Of Personality: who it is for, or the number of an opponent.
	enum { FOR_ALL = -5, ALWAYS = -4, FOR_OPPONENTS = -3, FOR_PLAYERS = -2, NEVER = -1 };
	enum { NUM_PERSONALITY = 10, NO_PERSONALITY = 11 };

	enum { DefaultRaceLine = 200 };

	aiBrain(aiOpponent *opponent, aiPathGraph *pathGraph, aiShortcut *preRacePath);
	virtual ~aiBrain();

	virtual void Init() {}
	virtual void Reset();
	virtual void UpdateGoal();                           // 0x004B4C60
	virtual void UpdateBeforeStart();
	virtual void SkipPreRacePath();
	virtual void ResetGoal();                            // after the car was put somewhere else
	virtual bool Virtual1C(int) { return false; }
	virtual bool GetPatrolTarget(Vector3 &position) { return false; }
	virtual aiObstacle *GetTarget() { return 0; }        // whom a cop is after, or where to in the races for the flag and the bomb
	virtual bool HasEscaped() { return false; }          // the players lose the race to destroy all opponents if it is true for one
	virtual void UpdateState() {}
	virtual void Virtual30() {}
	virtual void UpdateCar();
	// The personality: these look whether now is a good time.
	virtual bool TryRam(mcRacer *racer) { return false; }
	virtual bool TryFishtail(mcRacer *racer) { return false; }
	virtual bool TryBlock(mcRacer *racer) { return false; }
	virtual bool TryAvoidSST(mcCar *car) { return false; }
	virtual bool TryAttackCop(mcRacer *racer) { return false; }
	virtual bool TryUseSST() { return false; }
	virtual bool TryUseNitro();
	virtual bool TryBurnout() { return false; }

	void ResetRubberBand();
	// Less than 0 for the default.
	void SetRubberBandMinSpeed(float speed) { RubberBandMinSpeed = speed >= 0.0f ? speed : DefaultMinSpeed; }
	void SetRubberBandMinDist(float distance) { RubberBandMinDist = distance >= 0.0f ? distance : DefaultMinDist; }
	void SetRubberBandMaxDist(float distance) { RubberBandMaxDist = distance >= 0.0f ? distance : DefaultMaxDist; }
	void SetRubberBandMinThrottle(float throttle) { RubberBandMinThrottle = throttle >= 0.0f ? throttle : DefaultMinThrottle; }
	void SetRubberBandBehindMinDist(float distance) { RubberBandBehindMinDist = distance >= 0.0f ? distance : DefaultBehindMinDist; }
	void SetRubberBandBehindMaxDist(float distance) { RubberBandBehindMaxDist = distance >= 0.0f ? distance : DefaultBehindMaxDist; }
	void SetRubberBandBehindMaxThrottle(float throttle) { RubberBandBehindMaxThrottle = throttle >= 0.0f ? throttle : DefaultBehindMaxThrottle; }
	void ClearGoal();
	void SetThrottleLimit(float limit);                  // 0x004B28C0, merged by LINK
	void SetMaxSpeed(float speed);
	void SaveGoal();
	void UseNitro();
	bool TakeUseSST();
	bool TakeUseNitro();
	int TakeUsePowerup();
	aiState *GetState(int state);
	void EnterState(int state, int param);
	void SetState(int state, int param);
	void ChangeState(int state, int param);              // only if it is another one

	const Vector3 &GetPosition();
	const Vector3 &GetVelocity();
	float GetSpeed();
	const Vector3 &GetBackward();
	const Vector3 &GetDirection();
	const Matrix34 &GetMatrix();
	aiOpponent *GetOpponent();                           // 0x004B2AD0, merged by LINK
	mcCar *GetCar();
	aiCarInput *GetInput();
	bool IgnoresObstacles();

	void Teleport(Matrix34 &matrix, const Vector3 &velocity);
	void SetSpeed(float speed);
	void SetPersonality(const signed char *personality);
	void ClearPersonality();
	void EnterPersonality(int personality, float time, mcRacer *racer);
	void LeavePersonality();
	void UpdatePersonality();                            // 0x004B48B0

	float MaxSpeed;                                      // +0x004
	int Type;                                            // +0x008
	aiOpponent *Opponent;                                // +0x00C
	aiPathGraph *PathGraph;                              // +0x010
	aiShortcut *PreRacePath;                             // +0x014
	signed char Hookman;                                 // +0x018, a number in the city, less than 0 for others
	int RaceLine;                                        // +0x01C, the option raceline or DefaultRaceLine
	float DistanceToPlayer;                              // +0x020, how much closer to the finish than the last player, a guess
	float ThrottleLimit;                                 // +0x024
	float Throttle;                                      // +0x028, the limit with the rubber band
	bool Unknown02C;                                     // +0x02C
	Matrix34 LastMatrix;                                 // +0x030, where the car was on the race line, a guess
	Vector3 LastPosition;                                // +0x060, the same on the line
	float RubberBandMinSpeed;                            // +0x06C, the names of these are in the race files
	float RubberBandMinDist;                             // +0x070
	float RubberBandMaxDist;                             // +0x074
	float RubberBandMinThrottle;                         // +0x078
	float RubberBandBehindMinDist;                       // +0x07C
	float RubberBandBehindMaxDist;                       // +0x080
	float RubberBandBehindMaxThrottle;                   // +0x084
	int Unknown088;
	aiSteerSpheres Spheres;                              // +0x08C
	aiRaceLine Line;                                     // +0x104
	aiDriveGoal Goal;                                    // +0x300
	aiDriveGoal LastGoal;                                // +0x338
	bool GoalNeeded;                                     // +0x370, even if it is not the turn of this one
	bool WantsSST;                                       // +0x371
	bool WantsNitro;                                     // +0x372
	signed char WantsPowerup;                            // +0x373, 1 forwards, -1 backwards
	char WantsBurnout;                                   // +0x374
	char Unknown375;                                     // +0x375, just before the start
	char Unknown376;                                     // +0x376
	char Unknown377;                                     // +0x377, 10 of every 16 seconds
	float Unknown378;                                    // +0x378, the time for that
	float PowerupTime;                                   // +0x37C, since it has a powerup
	float BurnoutTime;                                   // +0x380, when it begins the burnout before the start
	bool PushToLine;                                     // +0x384
	float PushScale;                                     // +0x388
	aiState *State;                                      // +0x38C
	int StateIndex;                                      // +0x390
	int StateParam;                                      // +0x394
	aiStateIdle *Idle;                                   // +0x398
	aiStateRace *Race;                                   // +0x39C
	aiStateShortcut *Shortcut;                           // +0x3A0
	aiStatePatrol *Patrol;                               // +0x3A4
	aiStatePatrolRoute *PatrolRoute;                     // +0x3A8
	aiStateChase *Chase;                                 // +0x3AC
	aiStateAttack *Attack;                               // +0x3B0
	aiStateBlock *Block;                                 // +0x3B4
	aiStateAvoidSST *AvoidSST;                           // +0x3B8
	signed char Personality[NUM_PERSONALITY];            // +0x3BC
	int ActivePersonality;                               // +0x3C8
	float PersonalityTime;                               // +0x3CC, that it still lasts
	bool ReactsToPlayers;                                // +0x3D0
	bool ReactsToOpponents;                              // +0x3D1
	mcRacer *PersonalityTarget;                          // +0x3D4

	// For what a race file does not set.
	static float DefaultMinDist;                         // 0x0066294C
	static float DefaultMaxDist;
	static float DefaultMinThrottle;
	static float DefaultBehindMinDist;
	static float DefaultBehindMaxDist;
	static float DefaultBehindMaxThrottle;
	static float DefaultMinSpeed;

	static bool DrawSpheres;                             // 0x00699065, the option brainspheres

	float GetLineDistance(const Vector3 &position) { return Line.GetDistance(position); }	// our name

protected:
	bool WantsToUsePowerup();
	bool TryUsePowerup();
	int GetShootDirection(mcRacer *racer);
	bool TryShoot(mcRacer *racer);
	bool IsNitroUseful();
	void UpdateUnknown377();
	void Clear();
	void ApplyDifficulty();
	void StopAtPosition();
	void PushToRaceLine();
	void FUN_004b3980();
	bool UpdateRaceLine();
};

#endif
