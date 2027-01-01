// The file name and the class name are ours: "roam" is what the files of the races call type 0, which the constructor sets.
#ifndef MCGAME_RACEROAM_H
#define MCGAME_RACEROAM_H

#include "mcgame/racebase.h"

// Just driving around in the city, and what the hookmen do there: types 0, 2 and 3.
class mcRaceRoam : public mcRaceBase {
public:
	mcRaceRoam();
	virtual ~mcRaceRoam();

	virtual void Reset();
	virtual void Unknown14();
	virtual void PostLoad();
};

#endif
