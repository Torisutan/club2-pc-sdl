// The class name and the names DoPauseSimulation, DoResumeSimulation, DoPauseLocally, DoResume, DoEndMovie and EnterState are in the
// messages of the exe. The other names are ours.
#ifndef MCGAME_GAMESTATE_H
#define MCGAME_GAMESTATE_H

#include "atl/queue.h"
#include "mcgame/mcdata.h"

// When the legal screen came up, by coreGetTime.
extern unsigned int LegalScreenTime;

class mcGameState : public mcGameStateBase {
public:
	mcGameState();
	virtual ~mcGameState();

	static void Create();

	virtual void Post(int request);
	virtual void Update();
	virtual void EnterState(int state);

private:
	enum { FRAMES_FIXED, FRAMES_REALTIME };

	void TestLeaks();

	void UpdateFrameRate();
	void ApplyFrameRate();
	void SetFrontEndFrameRate();
	void SetMovieFrameRate();
	void SetRaceFrameRate();

	void DoPauseSimulation();
	void DoResumeSimulation();
	void DoPauseLocally();
	void DoResume();
	void DoStepReplay();
	void DoRestart();
	void DoReloadRace();
	void DoChangeAmbients();
	void DoChangeConditions();
	void DoReloadCity();
	void DoChangeCity();
	void DoReplay();
	void DoEndRace();
	void DoMovie();
	void DoEndMovie();
	void DoFrontEnd();
	void DoReloadFrontEnd();
	void DoRaceEditor();
	void DoCarViewer();
	void DoLeaveCarViewer();
	void DoQuit();

	void EnterBoot();
	void EnterGameState();
	void EnterReplay();
	void EnterMovie();
	void EnterFrontEnd();
	void EnterRaceEditor();
	void EnterCarViewer();
	void EnterQuit();

	void LoadRace(bool newRace);

	atQueue<int, 10> Requests;                           // +0x0C
	int FrameMode;                                       // +0x40
	float FrameRate;                                     // +0x44
	float FrameRateScale;                                // +0x48
	float BaseFrameRate;                                 // +0x4C
	float MinFrameRate;                                  // +0x50, or less than 0
	unsigned int Samples;                                // +0x54
	int FrameInterval;                                   // +0x58, in refreshes of the screen
	bool SwapEarly;                                      // +0x5C
};

extern float GameSpeed;                                 // 0x00692E94, a cheat: 0 or the factor for the time

#endif
