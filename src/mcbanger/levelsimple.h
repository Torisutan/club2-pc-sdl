// The file name is levelsimple.cpp; the class name is ours. Only what other files use is declared.
#ifndef MCBANGER_LEVELSIMPLE_H
#define MCBANGER_LEVELSIMPLE_H

#include "ph/levelSimple.h"
#include "ph/material.h"
#include "ph/simulator.h"

// The physics level of a city.
class mcLevelSimple : public phLevelSimple {
public:
	mcLevelSimple();
	virtual ~mcLevelSimple();

	void FUN_00479280();                                 // only in the rain
	void FUN_00479420();
	void FUN_00479680();                                 // undoes FUN_00479420

private:
	void MakeWet(lvlMaterial *material);
};

// The simulator of the game.
class mcSimulator : public phSimulator {
public:
	mcSimulator() {}

	virtual void AfterImpact(phImpact *impact);          // 0x0047A110
	virtual bool MoveActive();                           // 0x00479870
	virtual void PushActive();
	virtual void HandleImpact(phImpact *impact);

private:
	bool IsDeepWater(phImpact *impact);
	void LimitCarVelocities();                           // how fast they can go up
	void FUN_00479c40();                                 // keeps the cars apart
};

#endif
