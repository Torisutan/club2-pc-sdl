// The code is after that of opponent.cpp, at 0x004B12C0 to 0x004B287F. aiCop is ours after aiCopMgr, and so are the other names; those
// of the behaviours follow what the race files call them (mcRaceOpponent).
#ifndef MCAI_COP_H
#define MCAI_COP_H

#include "mcai/brain.h"
#include "mcai/manager.h"
#include "mcai/scanner.h"
#include "mcgame/car.h"

// Someone whom a cop sees.
struct aiSighting {
	aiSighting() : Racer(0), IsPlayer(false) {}

	mcRacer *Racer;                                      // +0x00
	bool IsPlayer;                                       // +0x04
};

// A police car: it drives around, and goes after those who drive too fast.
class aiCop : public aiBrain {
public:
	enum {
		MODE_IDLE,
		MODE_WAIT,                                   // stands and looks around
		MODE_PATROL,
		MODE_PATROL_ROUTE,
		MODE_SURPRISE,                               // someone drove past it while it stood
		MODE_RESPAWNED,                              // just put on the road in front of a player
		MODE_CHASE,
		MODE_ATTACK,
		MODE_RACE,
		MODE_SHORTCUT
	};
	enum { ALONGSIDE, BLOCK, NUDGE, RAM, NUM_BEHAVIOURS };
	enum { MaxSightings = 8 };

	aiCop(aiOpponent *opponent, aiPathGraph *pathGraph, aiShortcut *preRacePath, bool respawn, bool attackPlayersOnly, bool alongside,
		bool block, bool nudge, bool ram);
	virtual ~aiCop();

	virtual void Init();
	virtual void Reset();
	virtual void UpdateBeforeStart();
	virtual bool GetPatrolTarget(Vector3 &position);
	virtual aiObstacle *GetTarget();
	virtual void UpdateState();
	virtual void UpdateCar();

	bool IsNear(const aiPursuit *pursuit);
	bool Join(const aiPursuit *pursuit);

	aiPursuit GetPursuit() const { return Pursuit; }
	bool IsRunning() { return GetOpponent()->GetCar()->GetSim()->Mode == vehCarSim::MODE_DRIVE; }

	int Mode;                                            // +0x3D8
	bool RespawnCop;                                     // +0x3DC
	bool AttackPlayersOnly;                              // +0x3DD
	bool Behaviours[NUM_BEHAVIOURS];                     // +0x3DE, what it may do in an attack
	int NumBehaviours;                                   // +0x3E4
	int NumSightings;                                    // +0x3E8
	aiSighting Sightings[MaxSightings];                  // +0x3EC
	aiPursuit Pursuit;                                   // +0x42C, whom it is after
	float ModeTime;                                      // +0x434, since the last change
	aiScanner Scanner;                                   // +0x438
	int LightTime;                                       // +0x458, in milliseconds

	void Idle();
	void PatrolRoads();
	void FUN_004b1370();                                 // drives its way, or goes after someone when it has none

private:
	void Wait();
	void StartPatrol();
	void ResetLights();
	void Scan();
	void CallOthers();
	void FindRespawnRail(int depth, const aiRoad *road, const Matrix34 &matrix, const Vector2 &position, const Vector2 &direction,
		float minCos, unsigned short *rail, float *distance, int *tries);
	bool Respawn();

	static float TurnSpeed;                              // of the scanner
	static float ChaseScanRadius;
	static float ScanRadius;
	static float LoseDistance;
	static float AttackDistance;
	static float StopSpeed;                              // below it a racer has given up
	static float SurpriseLoseDistance;
	static float SurpriseLoseTime;
	static float RemoveDistance;                         // from all players
};

#endif
