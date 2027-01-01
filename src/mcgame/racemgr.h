// The file name is racemgr.c, and UpdatePauseUnpauseLocally is in a message of the exe; the other names are ours.
#ifndef MCGAME_RACEMGR_H
#define MCGAME_RACEMGR_H

#include "data/base.h"
#include "mcgame/racebase.h"

class sndControl;
class txtFontTex;

// What kind of race a type stands for. The first is true for both of the others.
bool IsCheckpointRace(int type);                         // 0x0053D6D0, types 4 to 9
bool IsOrderedRace(int type);                            // 0x0053D6F0, types 7 to 9
bool IsUnorderedRace(int type);                          // 0x0053D710, types 4 to 6

class mcRaceMgr : public datBase {
public:
	mcRaceMgr();
	~mcRaceMgr();

	static mcRaceMgr *Create();
	static void Destroy();

	bool Load();
	void PostLoad();
	void Update();
	void Reset();
	void Start();
	void Draw();                                         // empty

	mcRaceBase *Race;                                    // +0x04

private:
	void CreateRace();
	void Resume();
	void UpdatePauseUnpause();
	void UpdatePauseUnpauseLocally();

	sndControl *Sound;                                   // +0x08, for the pause button
	txtFontTex *Font;                                    // +0x0C
};

extern mcRaceMgr *RACEMGR;

#endif
