// What an opponent or a cop does now. The names of the states are what their GetName returns; the class names follow aiStateRace and
// aiStateDrive, which are in the messages of the exe. The other names are ours. Only what other files use is declared.
#ifndef MCAI_STATE_H
#define MCAI_STATE_H

#include "mcai/steersphere.h"
#include "vector/vector3.h"

class aiBrain;
class aiPathGraph;
class aiSteerSource;
class aiSteerSourceChase;
class aiSteerSourceGraph;
struct aiRoad;
struct aiShortcut;

// The place where a car is, and up to three that it drives through next.
class aiSteerSpheres {
public:
	enum { MaxNext = 3 };

	aiSteerSpheres();                                    // 0x004B33B0

	void Clear() { HasLast = false; NumNext = 0; }

	bool HasLast;                                        // +0x00
	aiSteerSphere Last;                                  // +0x04, the one that it has passed
	unsigned short NumNext;                              // +0x20
	aiSteerSphere Next[MaxNext];                         // +0x24
};

class aiState {
public:
	aiState(aiBrain *brain);                             // 0x004C2AA0
	virtual ~aiState() {}

	virtual void Restart() {}
	virtual void Enter();                                // 0x004C2AC0, clears AtEnd
	virtual void Exit() = 0;
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed) = 0;
	virtual bool GetSpheres(aiSteerSpheres &spheres, float &speed) { return false; }	// 0x004BB0E0
	virtual const char *GetName() { return "None"; }     // 0x004BAEA0
	virtual bool IgnoresObstacles() { return false; }
	virtual bool IsOver() { return false; }              // back to the state before it

	aiBrain *Brain;                                      // +0x04
	char AtEnd;                                          // +0x08, of the way
	int Param;                                           // +0x0C
};

class aiStateIdle : public aiState {
public:
	aiStateIdle(aiBrain *brain);                         // 0x004C2A00

	virtual void Enter() {}
	virtual void Exit() {}
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual const char *GetName();
};

// The base of the states that follow roads.
class aiStateSteer : public aiState {
public:
	enum { MaxSpheres = 3 };

	aiStateSteer(aiBrain *brain);                        // 0x004C2C20
	virtual ~aiStateSteer();                             // 0x004C2AD0

	virtual bool Update();                               // 0x004C2CF0, true if it has passed a sphere

	void Clear(bool resetSource);                        // 0x004C2AF0
	bool AddSphere();                                    // 0x004C2B60, the next one from the source
	void RemoveSphere();                                 // 0x004C2BA0, the first one
	void Start(bool resetSource);                        // 0x004C2CC0, and takes the first spheres

	aiSteerSource *Source;                               // +0x10
	int NumSpheres;                                      // +0x14
	aiSteerSphere Spheres[MaxSpheres];                   // +0x18
	bool HasLast;                                        // +0x6C
	aiSteerSphere Last;                                  // +0x70
	float LastHeight;                                    // +0x8C, of the car when it passed the last one
	float LastTime;                                      // +0x90, when that was, -1 before
	bool HasResetPosition;                               // +0x94
	Vector3 ResetPosition;                               // +0x98
};

class aiStateDrive : public aiStateSteer {
public:
	aiStateDrive(aiBrain *brain);                        // 0x004BAE40
	virtual ~aiStateDrive();                             // 0x004BAEB0

	virtual void Restart();
	virtual void Enter();
	virtual void Exit() {}
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual bool GetSpheres(aiSteerSpheres &spheres, float &speed);
	void Rewind();                                       // 0x004BAED0, to where the car is now
	void SetPathGraph(aiPathGraph *pathGraph);           // 0x004BAF00

	aiSteerSourceGraph *GraphSource;                     // +0xA4, the same as Source
	bool Unknown0A8;                                     // +0xA8, a hookman who drives around has false
};

class aiStateRace : public aiStateDrive {
public:
	aiStateRace(aiBrain *brain);                         // 0x004C2650

	virtual void Restart();                              // 0x004C2680
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual bool GetSpheres(aiSteerSpheres &spheres, float &speed);
	virtual const char *GetName();
	virtual bool Update();                               // 0x004C26B0
	bool UpdateRecoveryTeleport();                       // 0x004C27A0

	float RecoveryTime;                                  // +0xAC, how long the car may take to the next sphere, less than 0 for not known
	int Teleports;                                       // +0xB0, how often the car was put back on its route
};

class aiStateShortcut : public aiState {
public:
	aiStateShortcut(aiBrain *brain, aiShortcut *shortcut);	// 0x004C1280

	virtual void Restart();
	virtual void Enter();
	virtual void Exit() {}
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual bool GetSpheres(aiSteerSpheres &spheres, float &speed);
	virtual const char *GetName();
	void Advance();                                      // 0x004C1210, if the car is at the point
	void FUN_004c11f0();                                 // to its end, a guess

	aiShortcut *Shortcut;                                // +0x10
	int Point;                                           // +0x14
};

class aiStatePatrol : public aiState {
public:
	enum { NoRail = 0xffff };

	aiStatePatrol(aiBrain *brain);                       // 0x004C1DB0

	virtual void Enter();                                // 0x004C1DE0
	virtual void Exit() {}
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual const char *GetName();                       // 0x004C1DD0
	virtual bool IgnoresObstacles() { return true; }     // 0x004BB570
	virtual bool Update();                               // 0x004C2540

	unsigned short Rail;                                 // +0x10, where the car drives, or NoRail
};

class aiStatePatrolRoute : public aiStatePatrol {
public:
	aiStatePatrolRoute(aiBrain *brain);                  // 0x004BB550

	virtual void Enter();
	virtual void Exit() {}
	virtual const char *GetName();
	virtual bool Update();
	bool GetTarget(Vector3 &position);                   // 0x004BB230, the next intersection
};

class aiStateChase : public aiStateSteer {
public:
	aiStateChase(aiBrain *brain);                        // 0x004BA6F0
	virtual ~aiStateChase();                             // 0x004BA770

	virtual void Enter();
	virtual void Exit() {}
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual bool GetSpheres(aiSteerSpheres &spheres, float &speed);
	virtual const char *GetName();
	void FUN_004ba790(bool on);
	void FUN_004ba7b0(bool on);
	void SetRoads(aiRoad *from, aiRoad *to);             // 0x004BA7D0
	void UpdateRoads();                                  // 0x004BA7F0

	aiSteerSourceChase *ChaseSource;                     // +0xA4, the same as Source
	aiRoad *From;                                        // +0xA8
	aiRoad *To;                                          // +0xAC
};

class aiStateAttack : public aiState {
public:
	// Of Param
	enum {
		COP_RAM = 0x1,                               // guesses from here on, except those that race files name
		RAM = 0x2,
		NUDGE = 0x4,
		FISHTAIL = 0x8,
		BLOCK = 0x10,
		NOT_FIRST = 0x20,                            // another cop attacks already
		FIRST = 0x40,
		OTHER_SIDE = 0x80,
		ALONGSIDE = 0x100
	};

	aiStateAttack(aiBrain *brain);                       // 0x004C1550
	virtual ~aiStateAttack();                            // 0x004C1590

	virtual void Enter();                                // 0x004C15A0
	virtual void Exit() {}
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual const char *GetName();
	virtual bool IgnoresObstacles() { return true; }     // 0x004BB570
	virtual bool IsOver();

	bool Over;                                           // +0x10
	float Unknown14;                                     // +0x14, 5 to 15 for BLOCK
};

class aiStateBlock : public aiState {
public:
	aiStateBlock(aiBrain *brain);                        // 0x004C1520

	virtual void Enter() {}
	virtual void Exit() {}
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual const char *GetName();
};

class aiStateAvoidSST : public aiState {
public:
	aiStateAvoidSST(aiBrain *brain);                     // 0x004C13A0

	virtual void Enter();
	virtual void Exit() {}
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual const char *GetName();

	bool First;                                          // +0x10, since it began
};

#endif
