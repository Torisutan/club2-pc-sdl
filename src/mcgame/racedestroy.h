// The file and class names are ours, after the name of the race type in the files: destroy.
#ifndef MCGAME_RACEDESTROY_H
#define MCGAME_RACEDESTROY_H

#include "mcgame/racecheckpoint.h"

// A race in which the players win when all opponents are destroyed, type 13.
class mcRaceDestroy : public mcRaceCheckpoint {
public:
	enum { MaxOpponents = 11 };

	mcRaceDestroy();

	virtual void Reset();
	virtual void Unknown14();
	virtual bool GetArrowTarget(int player, Vector3 &position);

	int GetNumDestroyed();

	float LastDamage[MaxOpponents];                      // +0x10F8, of the cars of the opponents
	bool Destroyed[MaxOpponents];                        // +0x1124
};

#endif
