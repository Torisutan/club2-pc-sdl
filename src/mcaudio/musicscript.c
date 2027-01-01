// The file name is ours. dmusici.h needs PlatformSDK/Include/prerelease of the compiler on the include path.
#include "mcaudio/mcmusic.h"
#include "data/unicode.h"

#include <windows.h>
#undef GetClassName	// it would rename the virtual functions of the classes that follow
#include <dmusici.h>


// Our name.
static int CheckpointsTotal;

// 0x005347D0
void mcMusicScript::LoadRace()
{
	Call("LoadRace");
}

// 0x005347E0
void mcMusicScript::UnloadRace()
{
	Call("UnloadRace");
}

// 0x005347F0
void mcMusicScript::RaceIntro()
{
	Call("RaceIntro");
}

// 0x00534800
void mcMusicScript::RaceStart()
{
	Call("RaceStart");
}

// 0x00534810
void mcMusicScript::RaceDone()
{
	Call("RaceDone");
}

// 0x00534820
void mcMusicScript::PlayerWon()
{
	Call("PlayerWon");
}

// 0x00534830
void mcMusicScript::PlayerCheckpoint()
{
	CheckpointsTotal++;
	if (CheckpointsTotal == 5)
		CheckpointsTotal = 1;
	SetVariable("CheckpointsTotal", CheckpointsTotal);
	Call("PlayerCheckpoint");
}

// 0x00534870
void mcMusicScript::OpponentWon()
{
	Call("OpponentWon");
}

// 0x00534880
bool mcMusicScript::SetVariable(const char *name, int value)
{
	USES_UNICODE;
	if (!Script)
		return false;

	DMUS_SCRIPT_ERRORINFO error;
	return SUCCEEDED(Script->SetVariableNumber(UNICODE_COPY(name), value, &error)) ? true : false;
}

// 0x00534910
bool mcMusicScript::Call(const char *routine)
{
	USES_UNICODE;
	if (!Script)
		return false;

	DMUS_SCRIPT_ERRORINFO error = { sizeof(error) };
	return SUCCEEDED(Script->CallRoutine(UNICODE_COPY(routine), &error)) ? true : false;
}
