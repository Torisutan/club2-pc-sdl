// The file name is racestate.cpp. mcRaceStateDerived, EnterState and the names of the states are in the exe; the other names are ours.
#ifndef MCGAME_RACESTATE_H
#define MCGAME_RACESTATE_H

#include "data/base.h"
#include "data/timer.h"

// The clock and the phase of the race: the part that every module sees. mcRaceStateDerived has the rest.
class mcRaceState : public datBase {
public:
	mcRaceState();                                       // 0x0053DF00
	virtual ~mcRaceState();                              // 0x0053DEC0

	virtual void SetState(int state);                    // 0x0053DEF0, only calls EnterState
	virtual void Update() {}
	virtual void EnterState(int state) {}

	void FUN_0053ded0();                                 // the default lengths

	float GetTime() const { return Time; }
	float GetSeconds() const { return Seconds; }

	// The names are in the exe.
	enum {
		STATE_INVALID,
		STATE_FLYTHROUGH,
		STATE_BEFORE_COUNTDOWN,
		STATE_COUNTDOWN,
		STATE_RACING,
		STATE_FIRST_FINISHED,
		STATE_ALL_FINISHED,
		STATE_SHOW_SPLASH_SCREEN,
		STATE_SHOW_ABILITY_SPLASH_SCREEN,
		STATE_SAVE_TO_MEM_CARD,
		STATE_RESULTS,
		STATE_RACE_OVER
	};

	int State;                                           // +0x04
	float StateTime;                                     // +0x08, since the state began
	float Time;                                          // +0x0C
	float Seconds;                                       // +0x10, of this frame
	bool Saving;                                         // +0x14
	float BeforeCountdownLength;                         // +0x18
	float CountdownLength;                               // +0x1C
	float Unknown20;                                     // +0x20, 1.5
	bool ShowCountdown;                                  // +0x24
	bool WaitForSpeech;                                  // +0x25, the countdown is as long as what is said before the race
};

// The same object: the second one owns it, a guess.
extern mcRaceState *RACESTATE;
extern mcRaceState *RaceStateOwner;                      // 0x006C38A8

class mcRaceStateDerived : public mcRaceState {
public:
	mcRaceStateDerived();
	virtual ~mcRaceStateDerived();

	static void Create();

	virtual void Update();
	virtual void EnterState(int state);

private:
	void SkipFlythrough();
	void UpdateBeforeCountdown(float seconds);
	void UpdateCountdown(float seconds);

	void EnterFlythrough();
	void EnterBeforeCountdown();
	void EnterCountdown();
	void EnterRacing();
	void EnterFirstFinished();
	void EnterAllFinished();
	void EnterShowSplashScreen();
	void EnterShowAbilitySplashScreen();
	void EnterSaveToMemCard();
	void EnterResults();
	void EnterRaceOver();

	bool Unknown28;                                      // +0x28, only cleared
	bool Unknown29;                                      // +0x29, never true
	bool Unknown2A;                                      // +0x2A, the flythrough cannot be skipped, never true

public:
	bool ExitAfterSave;                                  // +0x2B

private:
	Timer Clock;                                         // +0x2C, since the last update, for games over a network
	float AbilityTime;                                   // +0x30, that the message about the new ability still has
};

#endif
