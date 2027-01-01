// mcReplay, StartPlayback and StartRecord are in the messages of the exe. The other names are ours.
#ifndef MCGAME_REPLAY_H
#define MCGAME_REPLAY_H

#include "data/base.h"
#include "data/memstream.h"

// The recording of a race, and the state of its playback.
class mcReplay : public datBase {
public:
	mcReplay();
	virtual ~mcReplay();

	void StartPlayback();
	void StartRecord();
	void Reset();
	bool BeginFrame();
	bool EndFrame();
	void Close();
	static void StepFrame();
	static void TogglePause();
	void ToggleHelp();
	void UpdateInput();

	// Set while the replay stands still because of the pause menu.
	static int PausedByMenu;
	// Set to play one frame and then stop.
	static int SingleStep;

	bool ShowHelp;                                       // +0x04
	int Seed;                                            // +0x08
	int Unknown0C;                                       // +0x0C
	int FrameCount;                                      // +0x10
	datMemStream *Stream;                                // +0x14
	char *Buffer;                                        // +0x18
	datMemFile File;                                     // +0x1C
};

#endif
