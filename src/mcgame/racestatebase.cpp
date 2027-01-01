// The base class of mcRaceStateDerived. The file name is ours: the original is not known.
#include "mcgame/racestate.h"


mcRaceState *RACESTATE;                                  // 0x006C38A4
mcRaceState *RaceStateOwner;                             // 0x006C38A8

// 0x0053DEC0
mcRaceState::~mcRaceState()
{
}

// 0x0053DED0
void mcRaceState::FUN_0053ded0()
{
	BeforeCountdownLength = 0.5f;
	CountdownLength = 3.0f;
	Unknown20 = 1.5f;
	ShowCountdown = true;
	WaitForSpeech = false;
}

// 0x0053DEF0
void mcRaceState::SetState(int state)
{
	EnterState(state);
}

// 0x0053DF00
mcRaceState::mcRaceState()
{
	State = STATE_INVALID;
	StateTime = 0.0f;
	Time = 0.0f;
	Seconds = 0.0f;
	FUN_0053ded0();
	Saving = false;
}
