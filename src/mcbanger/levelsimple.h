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

	virtual void Virtual04(phImpact *impact);            // 0x0047A110
	virtual bool Virtual08();                            // 0x00479870
	virtual void Virtual10();
	virtual void Virtual14(phImpact *impact);

private:
	bool IsDeepWater(phImpact *impact);
	void LimitCarVelocities();                           // how fast they can go up
	void FUN_00479c40();                                 // keeps the cars apart
};

#endif
