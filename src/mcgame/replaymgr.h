// The file name is replaymgr.c; the names here are ours.
#ifndef MCGAME_REPLAYMGR_H
#define MCGAME_REPLAYMGR_H

#include "data/base.h"
#include "mcgame/mcdata.h"
#include "mcgame/replay.h"

class txtFontTex;

class mcReplayMgr : public datBase {
public:
	mcReplayMgr();
	virtual ~mcReplayMgr();

	static mcReplayMgr *Create();
	static void Destroy();

	void BeginFrame();
	void EndFrame();
	void StartPlayback();
	void StopPlayback();
	void StartRecord();
	void Reset();
	void DrawHelp();

	bool FeedbackWasEnabled[mcRaceConfig::MaxPlayers];   // +0x04
	mcReplay Replay;                                     // +0x0C
	bool Ended;                                          // +0x34
	bool ClosePending;                                   // +0x35
	txtFontTex *Font;                                    // +0x38
};

extern mcReplayMgr *REPLAYMGR;

#endif
