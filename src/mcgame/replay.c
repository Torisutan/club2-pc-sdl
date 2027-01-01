#include "mcgame/replay.h"

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/random.h"
#include "data/replay.h"
#include "input/keyboard.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/mcdata.h"
#include "mcgame/playermgr.h"
#include "mcgame/racestate.h"
#include "mcgame/replaymgr.h"
#include "vehicle/sim.h"


int mcReplay::PausedByMenu;
int mcReplay::SingleStep;

// How many frames there are between two checks of the player's position.
static const int CheckInterval = 30;

static const unsigned int BufferPercent = 100;
static const unsigned int MinFreeMemory = 128 * 1024;

// 0x00404C80
mcReplay::~mcReplay()
{
	delete Stream;
	delete Buffer;
}

// 0x00404CB0
void mcReplay::StartPlayback()
{
	Random.SetSeed(Seed);
	if (!GAMESTATE->SimulationPaused)
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME_SIMULATION);
	FrameCount = 0;
	Printf("mcReplay::StartPlayback %p %d\n", Stream, File.Size);
	datReplay::BeginPlayback(Stream);
	ShowHelp = true;
	PausedByMenu = 0;
	SingleStep = 0;
}

// 0x00404D10
void mcReplay::StartRecord()
{
	Displayf("mcReplay::StartRecord()...");
	Stream->Clear();
	datReplay::BeginRecord(Stream);
	Seed = irand();
	Random.SetSeed(Seed);
	FrameCount = 0;
}

// 0x00404D70
void mcReplay::Reset()
{
	datReplay::Reset();
	datReplay::FramesRecorded = 0;
}

// Returns false when the race is no longer the one that was recorded.
// 0x00404D80
bool mcReplay::BeginFrame()
{
	if (CurrentRace.NumPlayers) {
		datReplay::BeginFrame();
		if (++FrameCount >= CheckInterval) {
			FrameCount = 0;
			int player = CurrentRace.Unknown159 ? CurrentRace.Unknown15C : 0;
			Vector3 position;
			position.Set(GetPlayer(player)->GetCar()->Sim->GetICS()->Matrix.d);
			if (datReplay::File) {
				if (datReplay::Playback) {
					Vector3 recorded;
					recorded.x = datReplay::GetFloat();
					recorded.y = datReplay::GetFloat();
					recorded.z = datReplay::GetFloat();
					if (recorded.x != position.x || recorded.y != position.y || recorded.z != position.z) {
						Warningf("Replay diverged!  Was (%f, %f, %f), but is instead (%f, %f, %f)!\n", recorded.x, recorded.y, recorded.z, position.x, position.y, position.z);
						return false;
					}
				} else {
					datReplay::RecordFloat(position.x);
					datReplay::RecordFloat(position.y);
					datReplay::RecordFloat(position.z);
				}
			}
		}
	}
	return true;
}

// 0x00404EE0
void mcReplay::Close()
{
	datReplay::Close();
}

// 0x00404EF0
void mcReplay::StepFrame()
{
	if (GAMESTATE->SimulationPaused && !PausedByMenu) {
		if (!SingleStep)
			SingleStep = 1;
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME_SIMULATION);
	} else if (!SingleStep) {
		mcVolumeGroup::PauseAllButMusic();
		GAMESTATE->Post(mcGameStateBase::REQUEST_PAUSE_SIMULATION);
		SingleStep = 1;
	} else {
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME_SIMULATION);
	}
}

// 0x00404F50
void mcReplay::TogglePause()
{
	if (SingleStep)
		SingleStep = 0;
	if (!GAMESTATE->SimulationPaused) {
		mcVolumeGroup::PauseAllButMusic();
		GAMESTATE->Post(mcGameStateBase::REQUEST_PAUSE_SIMULATION);
	} else {
		AUDIOMGR->Resume();
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME_SIMULATION);
	}
	PausedByMenu = 0;
}

// 0x00404FA0
void mcReplay::ToggleHelp()
{
	ShowHelp = !ShowHelp;
}

// 0x00404FB0
void mcReplay::UpdateInput()
{
	if (!datReplay::IsPlaying())
		return;
	if (!GAMESTATE->SimulationPaused)
		PausedByMenu = 0;
	if (RACESTATE->State < mcRaceState::STATE_RACING || REPLAYMGR->Ended)
		return;
	if (ioKeyboard::KeyPressed(KEY_RIGHT) && !PausedByMenu)
		StepFrame();
	if (ioKeyboard::KeyPressed(KEY_DOWN))
		TogglePause();
	if (ioKeyboard::KeyPressed(KEY_UP))
		ToggleHelp();
}

// The recording takes what is left of the heap, except for the last 128 KB.
// 0x00405080
mcReplay::mcReplay()
{
	unsigned int available = GetFreeMemory();
	unsigned int size = available * BufferPercent / 100;
	if (available - size < MinFreeMemory) {
		size = available - MinFreeMemory;
		if (size < 1024)
			size = 1024;
	}
	if (size > 512 * 1024)
		size = 512 * 1024;

	if (!datArgParser::Get("noreplay") && !CurrentRace.Unknown159) {
		if (size < 256 * 1024)
			Warningf("Only allocated %0.3f K for replay buffers", size / 1024.0f);
	} else {
		size = 128;
	}
	Printf("replay using %d bytes\n", size);

#line 89
	Buffer = NEW char[size];
	File.Data = Buffer;
	File.Capacity = size;
	File.Size = 0;
	Seed = 0;
	Unknown0C = 0;
#line 98
	Stream = NEW datMemStream;
	Stream->Open(&File);
	PausedByMenu = 0;
	SingleStep = 0;
	ShowHelp = true;
}

// 0x004051B0
bool mcReplay::EndFrame()
{
	if (PLAYERMGR->IsValid(0)) {
		PLAYERMGR->GetPlayer(0);
		PLAYERMGR->GetPlayer(0);
		PLAYERMGR->GetPlayer(0);
	}
	if (!datReplay::EndFrame()) {
		Displayf("Replay playback ended.");
		return false;
	}
	if (SingleStep == 1)
		GAMESTATE->Post(mcGameStateBase::REQUEST_PAUSE_SIMULATION);
	return true;
}
