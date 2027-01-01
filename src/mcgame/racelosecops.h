// The file name is ours. The class name is in the messages of the exe, the other names are ours.
#ifndef MCGAME_RACELOSECOPS_H
#define MCGAME_RACELOSECOPS_H

#include "mcgame/racecheckpoint.h"

// A race with the police behind the players until they get rid of them, type 12.
class mcRaceLoseCops : public mcRaceCheckpoint {
public:
	mcRaceLoseCops();

	virtual void Reset();
	virtual void Unknown14();
	virtual void Unknown18();

	int NumCops[mcRaceConfig::MaxPlayers];               // +0x10F8, behind each player at the last change of the message about them
	bool SkipCheckpoints;                                // +0x1118, to the last one when the countdown starts

private:
	bool HitFinish(int player);
	void DoSkipCheckpoints();
};

#endif
