// The code is after that of copheli.cpp, at 0x004AF310 to 0x004AFACF. All names here are ours.
#ifndef MCAI_HOOKMAN_H
#define MCAI_HOOKMAN_H

#include "mcai/brain.h"
#include "mcai/scanner.h"

// Someone who drives around in the city, until a player follows him to the start of a race.
class aiHookman : public aiBrain {
public:
	enum { FOLLOW_NONE, FOLLOW_STARTS, FOLLOW_RACE, FOLLOW_DONE };

	aiHookman(aiOpponent *opponent, aiPathGraph *cruiseGraph, aiPathGraph *followGraph);
	virtual ~aiHookman();

	virtual void Init();
	virtual void Reset();
	virtual void UpdateGoal();
	virtual void UpdateBeforeStart();
	virtual bool GetPatrolTarget(Vector3 &position);
	virtual bool HasEscaped();
	virtual void UpdateState();

	bool FUN_004afa30();                                 // the player follows, or is about to
	bool FUN_004afa50();
	bool FUN_004afa60();                                 // the player is too far behind and has only some time to catch up
	void Cruise();                                       // drives around again
	bool IsOnMap();

	void SetFollowLimits(float maxDistance, float countdown)
	{
		FollowMaxDist2 = maxDistance * maxDistance;
		FollowCountdown = countdown;
	}

	bool OnlyFollow;                                     // +0x3D8, set when there is only the race to follow him
	float CatchUpTime;                                   // +0x3DC, that the player still has
	mcRacer *Follower;                                   // +0x3E0
	int FollowState;                                     // +0x3E4, 0 while nobody follows
	bool Lost;                                           // +0x3E8, the player was too far away for too long
	aiPathGraph *CruiseGraph;                            // +0x3EC
	aiPathGraph *FollowGraph;                            // +0x3F0
	float FollowMaxDist2;                                // +0x3F4
	float FollowCountdown;                               // +0x3F8
	aiScanner Scanner;                                   // +0x3FC
	float CopTime;                                       // +0x41C, how long a cop that was near still counts

	static bool NobodyFollows;                           // 0x00699064, the player is free to follow one of them

private:
	void ResetCar();
	void RestartCruise();
};

#endif
