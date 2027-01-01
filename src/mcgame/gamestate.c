#include "mcgame/gamestate.h"

#include "core/new.h"
#include "core/output.h"
#include "core/time.h"
#include "data/args.h"
#include "data/memory.h"
#include "data/shiplist.h"
#include "data/timemgr.h"
#include "data/timer.h"
#include "gfx/bitmap.h"
#include "gfx/image.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/texture.h"
#include "gfx/update.h"
#include "input/forcefeedback.h"
#include "input/keyboard.h"
#include "input/pad.h"
#include "mclevel/level.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcgame/control.h"
#include "mcgame/game.h"
#include "mcgame/layermgr.h"
#include "mcgame/loadscreen.h"
#include "mcgame/netmgr.h"
#include "mcgame/pausemenu.h"
#include "mcgame/playermgr.h"
#include "mcgame/progressmanager.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mcgame/replaymgr.h"
#include "mchud/popup.h"
#include "memory/allocator.h"
#include "text/stringtable.h"
#include <stdlib.h>
#include <string.h>


static unsigned int HeapUsed;
unsigned int LegalScreenTime;
float GameSpeed;

// 0x00402AC0
void mcGameState::EnterQuit()
{
	mcLayerMgr::Get()->UnloadAll();
}

// 0x00402AD0
static void MarkHeap()
{
	datMarkAllocations();
	HeapUsed = memMemoryAllocator::GetCurrent()->GetUsed();
}

// 0x00402AF0
static void CheckHeap()
{
	datReportLeaks();
	unsigned int used = memMemoryAllocator::GetCurrent()->GetUsed();
	if (used != HeapUsed)
		Errorf("top of heap moved! Was 0x%08xm now 0x%08x", HeapUsed, used);
}

// 0x00402B20
void mcGameState::TestLeaks()
{
	enum { UNLOAD_CITY, UNLOAD_CPVS, UNLOAD_CONDITIONS, UNLOAD_RACE };

	mcLayerMgr *layers = mcLayerMgr::Get();
	layers->UnloadAll();
	mcConfig::StartRace();

	bool stopAtCity = datArgParser::Get("lt_stopatcity");
	bool stopAtAmbients = datArgParser::Get("lt_stopatambients");
	bool stopAtConditions = datArgParser::Get("lt_stopatconditions");
	bool stopAtFrontEnd = datArgParser::Get("lt_stopatfe");
	int unload = UNLOAD_CITY;
	const char *name = "city";
	datArgParser::Get("lt_unload", 0, &name);
	if (!strcmp(name, "city"))
		unload = UNLOAD_CITY;
	else if (!strcmp(name, "cpvs"))
		unload = UNLOAD_CPVS;
	else if (!strcmp(name, "conditions"))
		unload = UNLOAD_CONDITIONS;
	else if (!strcmp(name, "race"))
		unload = UNLOAD_RACE;
	else
		Errorf("unknown -lt_unload option specified, %s, using 'city'", name);

	if (unload == UNLOAD_CITY)
		MarkHeap();
	if (stopAtFrontEnd && !datArgParser::Get("nofe")) {
		layers->Load(mcLayerMgr::LAYER_FRONTEND);
		layers->Unload(mcLayerMgr::LAYER_FRONTEND);
	} else {
		layers->Load(mcLayerMgr::LAYER_CITY);
		if (!stopAtCity) {
			if (unload == UNLOAD_CPVS)
				MarkHeap();
			layers->Load(mcLayerMgr::LAYER_CPVS);
			layers->Load(mcLayerMgr::LAYER_AMBIENTS);
			if (!stopAtAmbients) {
				if (unload == UNLOAD_CONDITIONS)
					MarkHeap();
				layers->Load(mcLayerMgr::LAYER_CONDITIONS);
				if (!stopAtConditions) {
					if (unload == UNLOAD_RACE)
						MarkHeap();
					layers->Load(mcLayerMgr::LAYER_RACE);
					layers->Unload(mcLayerMgr::LAYER_RACE);
					if (unload == UNLOAD_RACE)
						CheckHeap();
				}
				layers->Unload(mcLayerMgr::LAYER_CONDITIONS);
				if (unload == UNLOAD_CONDITIONS)
					CheckHeap();
			}
			layers->Unload(mcLayerMgr::LAYER_AMBIENTS);
			layers->Unload(mcLayerMgr::LAYER_CPVS);
			if (unload == UNLOAD_CPVS)
				CheckHeap();
		}
		layers->Unload(mcLayerMgr::LAYER_CITY);
	}
	if (unload == UNLOAD_CITY)
		CheckHeap();

	gfxResetTextureHash();
	gfxResetModelHash();
	exit(0);
}

// 0x00402E00
void mcGameState::UpdateFrameRate()
{
	FrameRate = BaseFrameRate / FrameRateScale;
}

// 0x00402E10
void mcGameState::ApplyFrameRate()
{
	UpdateFrameRate();
	if (FrameMode == FRAMES_REALTIME)
		datTimeManager::RealTime(0.0f);
	else
		datTimeManager::FixedFrame(FrameRate, Samples);
	if (FrameMode == FRAMES_REALTIME && MinFrameRate > 0.0f)
		datTimeManager::SetClampMax(1.0f / MinFrameRate);
	else
		datTimeManager::SetClampMax(0.1f);
	datTimeManager::SetClampMin(0.0001f);
	if (LEVEL) {
		if (FrameMode == FRAMES_REALTIME)
			LEVEL->SetFrameRate(30);
		else if (FrameInterval == 2)
			LEVEL->SetFrameRate(30);
		else
			LEVEL->SetFrameRate(60);
	}
	gfxPipeline::SetFrameInterval(FrameInterval);
}

// 0x00402EB0
void mcGameState::SetFrontEndFrameRate()
{
	FrameMode = FRAMES_REALTIME;
	MinFrameRate = -1.0f;
	FrameRate = 60.0f;
	BaseFrameRate = 60.0f;
	FrameRateScale = 1.0f;
	Samples = 1;
	FrameInterval = 1;
	SwapEarly = false;
	gfxPipeline::Flags |= gfxPipeline::FLAG_KEEP_RUNNING;
	ApplyFrameRate();
	gfxPipeline::ClearColor = 0xFF0A0A1D;
	gfxPipeline::Unknown0085AE84 = false;
}

// 0x00402F00
void mcGameState::SetMovieFrameRate()
{
	FrameMode = FRAMES_FIXED;
	MinFrameRate = -1.0f;
	FrameRate = gfxPipeline::RefreshRate * 0.5f;
	BaseFrameRate = gfxPipeline::RefreshRate * 0.5f;
	FrameRateScale = 1.0f;
	Samples = 1;
	FrameInterval = 2;
	SwapEarly = false;
	gfxPipeline::Flags &= ~gfxPipeline::FLAG_KEEP_RUNNING;
	ApplyFrameRate();
	gfxPipeline::ClearColor = 0xFF000000;
	gfxPipeline::Unknown0085AE84 = false;
	mcConfig::FreeRenderTargets();
}

// 0x00402F70
void mcGameState::SetRaceFrameRate()
{
	FrameMode = FRAMES_REALTIME;
	MinFrameRate = 25.0f;
	FrameRate = 60.0f;
	BaseFrameRate = 60.0f;
	Samples = 1;
	FrameInterval = 1;
	SwapEarly = true;

	int rate = gfxPipeline::RefreshRate;
	int interval = 2;
	if (datArgParser::Get("framerate", 0, rate)) {
		FrameMode = FRAMES_FIXED;
		Samples = 1;
		BaseFrameRate = FrameRate = rate;
		FrameInterval = 60.0f / FrameRate;
	} else if (datArgParser::Get("framelock", 0, interval)) {
		FrameInterval = interval;
		FrameMode = FRAMES_REALTIME;
	} else if (datArgParser::Get("realtime")) {
		MinFrameRate = -1.0f;
		FrameInterval = 0;
		FrameMode = FRAMES_REALTIME;
	}

	if (datArgParser::Get("swapearly"))
		SwapEarly = true;
	else if (datArgParser::Get("noswapearly"))
		SwapEarly = false;

	FrameRateScale = 1.0f;
	if (GameSpeed != 0.0f && !CurrentRace.Unknown159)
		FrameRateScale = GameSpeed / FrameInterval;
	gfxPipeline::Flags |= gfxPipeline::FLAG_KEEP_RUNNING;
	ApplyFrameRate();
	gfxPipeline::ClearColor = 0xFF0A0A1D;
	gfxPipeline::Unknown0085AE84 = CurrentRace.NumViews > 1;
}

// 0x004030C0
void mcGameState::DoPauseSimulation()
{
	if (SimulationPaused)
		Warningf("DoPauseSimulation() - simulation already paused");
	ioForceFeedback *device = FORCEFEEDBACK;
	if (device->IsConnected(SelectedStick)) {
		device->StopSurface(SelectedStick);
		device->StopConstant(SelectedStick);
		device->StopDamper(SelectedStick);
		device->StopSpring(SelectedStick);
		device->StopAirborne(SelectedStick);
	}
	for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
		if (PLAYERMGR->IsValid(i)) {
			vehFeedback *feedback = PLAYERMGR->GetPlayer(i)->GetCar()->GetFeedback();
			if (feedback)
				feedback->Reset(true);
		}
	}
	StepReplay = false;
	SimulationPaused = true;
	if (PAUSEMENU->Popup->Active && State == STATE_REPLAY)
		mcReplay::PausedByMenu = 1;
}

// 0x004031B0
void mcGameState::DoResumeSimulation()
{
	if (!SimulationPaused)
		Warningf("DoResumeSimulation() - simulation not paused");
	StepReplay = false;
	SimulationPaused = false;
}

// 0x004031E0
void mcGameState::DoPauseLocally()
{
	ioForceFeedback *device = FORCEFEEDBACK;
	if (device->IsConnected(SelectedStick)) {
		device->StopSurface(SelectedStick);
		device->StopConstant(SelectedStick);
		device->StopDamper(SelectedStick);
		device->StopSpring(SelectedStick);
		device->StopAirborne(SelectedStick);
	}
	if (PausedLocally)
		Warningf("DoPauseLocally() - already paused locally");
	for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
		if (PLAYERMGR->IsValid(i)) {
			vehFeedback *feedback = PLAYERMGR->GetPlayer(i)->GetCar()->GetFeedback();
			if (feedback)
				feedback->Reset(true);
		}
	}
	StepReplay = false;
	PausedLocally = true;
}

// 0x004032B0
void mcGameState::DoResume()
{
	if (!PausedLocally)
		Warningf("DoResume() - not paused locally");
	StepReplay = false;
	PausedLocally = false;
}

// 0x004032E0
void mcGameState::DoStepReplay()
{
	if (State == STATE_REPLAY)
		StepReplay = true;
}

// 0x004032F0
void mcGameState::DoRestart()
{
	EnterState(STATE_GAME);
}

// 0x00403300
void mcGameState::DoReloadRace()
{
	mcLayerMgr *layers = mcLayerMgr::Get();
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_RACE);
	EnterState(STATE_GAME);
}

// 0x00403350
void mcGameState::DoChangeAmbients()
{
	mcLayerMgr *layers = mcLayerMgr::Get();
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_RACE);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_CONDITIONS);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_AMBIENTS);
	EnterState(STATE_GAME);
}

// 0x00403410
void mcGameState::DoChangeConditions()
{
	mcLayerMgr *layers = mcLayerMgr::Get();
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_RACE);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_CONDITIONS);
	EnterState(STATE_GAME);
}

// 0x004034A0
void mcGameState::DoReloadCity()
{
	mcLayerMgr *layers = mcLayerMgr::Get();
	if (layers->GetLayer(mcLayerMgr::LAYER_CPVS)->IsLoaded()) {
		layers->GetLayer(mcLayerMgr::LAYER_CPVS)->Reload();
		layers->GetLayer(mcLayerMgr::LAYER_CITY)->Reload();
	}
	EnterState(STATE_GAME);
}

// 0x004034F0
void mcGameState::DoChangeCity()
{
	mcLayerMgr *layers = mcLayerMgr::Get();
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_RACE);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_CONDITIONS);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_AMBIENTS);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_CPVS);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_CITY);
	EnterState(STATE_GAME);
}

// 0x00403620
void mcGameState::DoReplay()
{
	EnterState(STATE_REPLAY);
}

// 0x00403630
void mcGameState::DoEndRace()
{
	Post(REQUEST_PAUSE_SIMULATION);
}

// 0x00403640
void mcGameState::DoMovie()
{
	mcLayerMgr *layers = mcLayerMgr::Get();
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_FRONTEND);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_RACE);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_CONDITIONS);
	EnterState(STATE_MOVIE);
}

// 0x00403700
void mcGameState::DoFrontEnd()
{
	EnterState(STATE_FRONTEND);
}

// 0x00403710
void mcGameState::DoReloadFrontEnd()
{
	mcLayerMgr *layers = mcLayerMgr::Get();
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_FRONTEND);
	EnterState(STATE_FRONTEND);
}

// 0x00403760
void mcGameState::DoRaceEditor()
{
	EnterState(STATE_RACE_EDITOR);
}

// 0x00403770
void mcGameState::DoCarViewer()
{
	EnterState(STATE_CAR_VIEWER);
}

// 0x00403780
void mcGameState::DoLeaveCarViewer()
{
	mcLayerMgr::Get()->UnloadAllButCity();
	Post(REQUEST_FRONTEND);
}

// 0x004037A0
void mcGameState::DoQuit()
{
	EnterState(STATE_QUIT);
}

// 0x004037F0
mcGameState::~mcGameState()
{
	FreeLoadingIcons();
}

// 0x00403810
void mcGameState::Post(int request)
{
	Requests.Push(request);
}

// 0x00403840
void mcGameState::EnterBoot()
{
	datShiplist::SetSection(":BOOT");
	SetFrontEndFrameRate();
	State = STATE_BOOT;
}

// 0x00403860
void mcGameState::EnterMovie()
{
	datShiplist::SetSection(":MOVIE");
	SetMovieFrameRate();
	mcLayerMgr *layers = mcLayerMgr::Get();
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_RACE);
	layers->Load(mcLayerMgr::LAYER_MOVIE);
}

// 0x004038E0
void mcGameState::EnterFrontEnd()
{
	datShiplist::SetSection(":FRONTEND");
	if (datArgParser::Get("leaktest")) {
		TestLeaks();
		exit(0);
	}
	SetFrontEndFrameRate();
	if (NETMGR->IsActive())
		NETMGR->Virtual70();
	if (REPLAYMGR)
		REPLAYMGR->Reset();

	mcLayerMgr *layers = mcLayerMgr::Get();
	if (datArgParser::Get("preload") && !layers->GetLayer(mcLayerMgr::LAYER_CITY)->IsLoaded()) {
		layers->Load(mcLayerMgr::LAYER_CITY);
		layers->Load(mcLayerMgr::LAYER_CPVS);
	}
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_RACE_EDITOR);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_RACE);
	if (layers->GetLayer(mcLayerMgr::LAYER_CONDITIONS)->IsLoaded()) {
		Warningf("Unloading conditions layer so heap doesn't overflow");
		layers->Unload(mcLayerMgr::LAYER_CONDITIONS);
	}
	if (datArgParser::Get("loadunloadload")) {
		datMarkAllocations();
		layers->Load(mcLayerMgr::LAYER_FRONTEND);
		layers->Unload(mcLayerMgr::LAYER_FRONTEND);
		datReportLeaks();
	}
	layers->Load(mcLayerMgr::LAYER_FRONTEND);
}

// 0x00403AE0
void mcGameState::EnterRaceEditor()
{
	datShiplist::SetSection(":RACE_EDITOR");
	SetFrontEndFrameRate();
	mcLayerMgr *layers = mcLayerMgr::Get();
	layers->UnloadAll();
	mcConfig::StartRace();
	layers->Load(mcLayerMgr::LAYER_RACE_EDITOR);
}

// 0x00403B30
void mcGameState::EnterCarViewer()
{
	datShiplist::SetSection(":CAR_VIEWER");
	SetFrontEndFrameRate();
	mcLayerMgr *layers = mcLayerMgr::Get();
	layers->UnloadAllButCity();
	mcConfig::StartRace();
	layers->Load(mcLayerMgr::LAYER_CAR_VIEWER);
}


static unsigned int TotalLoadTime;                       // 0x00692EA0

static unsigned int LoadCount;                           // 0x00692E9C

static unsigned int WorstLoadTime;                       // 0x00692E98

static unsigned int BestLoadTime = 99999;                // 0x006622B4

void DisplayHeap();

// 0x00403B80
void mcGameState::LoadRace(bool newRace)
{
	unsigned int start = coreGetTime();
	if (datArgParser::Get("leaktest")) {
		TestLeaks();
		exit(0);
	}
	DisplayHeap();
	if (NETMGR->IsActive())
		NETMGR->Virtual70();

	mcLayerMgr *layers = mcLayerMgr::Get();
	mcRaceConfig *next = newRace ? &NextRace : &CurrentRace;
	if (next->Unknown158 || CurrentRace.Unknown159)
		next->ChooseLoadingScreen();

	// Find out which layers have to go.
	bool city = !layers->GetLayer(mcLayerMgr::LAYER_CITY)->IsLoaded();
	bool cpvs = !layers->GetLayer(mcLayerMgr::LAYER_CPVS)->IsLoaded();
	bool conditions = !layers->GetLayer(mcLayerMgr::LAYER_CONDITIONS)->IsLoaded();
	bool ambients = !layers->GetLayer(mcLayerMgr::LAYER_AMBIENTS)->IsLoaded();
	bool race = !layers->GetLayer(mcLayerMgr::LAYER_RACE)->IsLoaded();

	if (CurrentRace.City != next->City)
		city = true;
	int i;
	for (i = 0; i < 16; i++) {
		if (CurrentRace.Hoods[i] != next->Hoods[i])
			city = true;
	}
	if (State == STATE_FRONTEND && next->Unknown159)
		city = true;
	if (city) {
		ambients = true;
		conditions = true;
		cpvs = true;
		race = true;
	}
	if (CurrentRace.UseCpvs != next->UseCpvs)
		cpvs = true;
	if (CurrentRace.Unknown162 != next->Unknown162 || (!CurrentRace.AmbientDensity && next->AmbientDensity) || (CurrentRace.AmbientDensity && !next->AmbientDensity))
		ambients = true;
	if (CurrentRace.Unknown161 != next->Unknown161)
		ambients = true;
	if (CurrentRace.Unknown159 != next->Unknown159)
		ambients = true;
	if (CurrentRace.Unknown164 != next->Unknown164 || (!CurrentRace.PedestrianDensity && next->PedestrianDensity) || (CurrentRace.PedestrianDensity && !next->PedestrianDensity))
		ambients = true;
	if (ambients) {
		race = true;
		conditions = true;
	}
	if (CurrentRace.TimeOfDay != next->TimeOfDay || CurrentRace.Weather != next->Weather) {
		race = true;
		conditions = true;
		ambients = true;
		cpvs = true;
		city = true;
	}
	if (strcmp(CurrentRace.RaceName, next->RaceName) != 0)
		race = true;
	if (CurrentRace.RaceType != next->RaceType)
		race = true;
	if (next->Unknown039 && CurrentRace.Unknown159)
		race = true;
	if (!race && CurrentRace.RaceType == 1) {
		if (CurrentRace.NumHookmen != next->NumHookmen)
			race = true;
		else
			for (i = 0; i < CurrentRace.NumHookmen; i++) {
				if (CurrentRace.Hookmen[i] != next->Hookmen[i])
					race = true;
			}
	}
	if (CurrentRace.Unknown039 && CurrentRace.Unknown038 != next->Unknown038)
		race = true;
	if (CurrentRace.NumPlayers != next->NumPlayers)
		race = true;
	if (!race) {
		for (i = 0; i < next->NumPlayers; i++) {
			const mcRaceConfig::Player &player = CurrentRace.Players[i];
			const mcRaceConfig::Player &nextPlayer = next->Players[i];
			if (player.Car != nextPlayer.Car)
				race = true;
			if (player.Paint != nextPlayer.Paint)
				race = true;
		}
	}
	if (race && datArgParser::Get("forceunloadambients")) {
		conditions = true;
		ambients = true;
	}

	bool changed = race || city || conditions || ambients || cpvs;
	if (changed)
		layers->GetLayer(mcLayerMgr::LAYER_RACE)->DisplayLoadingScreen(mcLayer::TEXT_NONE, true);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_FRONTEND);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_RACE_EDITOR);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_CAR_VIEWER);
	if (race)
		layers->UnloadIfLoaded(mcLayerMgr::LAYER_RACE);
	if (conditions)
		layers->UnloadIfLoaded(mcLayerMgr::LAYER_CONDITIONS);
	if (ambients)
		layers->UnloadIfLoaded(mcLayerMgr::LAYER_AMBIENTS);
	if (cpvs)
		layers->UnloadIfLoaded(mcLayerMgr::LAYER_CPVS);
	if (city)
		layers->UnloadIfLoaded(mcLayerMgr::LAYER_CITY);

	if (newRace)
		mcConfig::StartRace();
	SetRaceFrameRate();
	datShiplist::SetSection(":LOADING_SCREENS");
	if (!datArgParser::Get("noloadthread") && changed) {
		StartLoadingIcon();
		NETMGR->LoadingScreenAnimates = true;
	} else
		NETMGR->LoadingScreenAnimates = false;
	gfxPruneModels();
	gfxPruneTextures();

	datShiplist::SetSection(":LAYER_CITY");
	layers->LoadIfNeeded(mcLayerMgr::LAYER_CITY);
	datShiplist::SetSection(":LAYER_CPVS");
	layers->LoadIfNeeded(mcLayerMgr::LAYER_CPVS);
	datShiplist::SetSection(":LAYER_AMBIENTS");
	layers->LoadIfNeeded(mcLayerMgr::LAYER_AMBIENTS);
	datShiplist::SetSection(":LAYER_CONDITIONS");
	layers->LoadIfNeeded(mcLayerMgr::LAYER_CONDITIONS);
	datShiplist::SetSection(":LAYER_RACE");
	layers->LoadIfNeeded(mcLayerMgr::LAYER_RACE);

	unsigned int time = coreGetTime() - start;
	TotalLoadTime += time;
	LoadCount++;
	if (time > WorstLoadTime)
		WorstLoadTime = time;
	if (time < BestLoadTime)
		BestLoadTime = time;
	Displayf("*** END LOAD - %d ms (%d avg, %d worst, %d best)", time, TotalLoadTime / LoadCount, WorstLoadTime, BestLoadTime);
	CurrentRace.Print();
	datShiplist::SetSection(":GAMEPLAY");
}

// 0x004043C0
void mcGameState::DoEndMovie()
{
	mcLayerMgr *layers = mcLayerMgr::Get();
	if (layers->GetLayer(mcLayerMgr::LAYER_MOVIE)->IsLoaded()) {
		layers->Unload(mcLayerMgr::LAYER_MOVIE);
		bool attract = AttractMode;
		mcLayer *movie = layers->GetLayer(mcLayerMgr::LAYER_MOVIE);
		if (attract) {
			Displayf("**********Returning to FE after Attract Mode**********");
			GAMESTATE->Post(REQUEST_FRONTEND);
			return;
		}
		if (strncmp(NextRace.MovieName, "rockstar", 8) == 0) {
			Displayf("**********Starting rockstarSD Movie**********");
			NextRace.SetMovieName("sdlogo.pss");
			GAMESTATE->Post(REQUEST_MOVIE);
			return;
		}
		if (strncmp(NextRace.MovieName, "sdlogo", 6) == 0) {
			Displayf("**********Starting mc2intro Movie**********");
			NextRace.SetMovieName("mc2intro.pss");
			GAMESTATE->Post(REQUEST_MOVIE);
			return;
		}
		if (strncmp(NextRace.MovieName, "mc2intro", 8) == 0) {
			Displayf("**********Starting Legal screen**********");
			gfxBeginFrame(true);
			gfxBitmap *bitmap = 0;
			gfxImage *image = gfxLoadTargaImage("legal", false);
			if (image && (bitmap = gfxBitmap::Create(image)) != 0)
				gfxPipeline::CopyBitmap((gfxPipeline::m_iWidth - 640) / 2, 0, bitmap);
			else
				Warningf("DoEndMovie: failed to create gfxBitmap for legal");
			if (image)
				image->Release();
			if (bitmap)
				bitmap->Release();
			gfxEndFrame();
			GAMESTATE->Post(REQUEST_FRONTEND);
			LegalScreenTime = coreGetTime();
			return;
		}
	}
	switch (GameMode) {
	case MODE_CAREER:
		PROGRESSMGR->SetupNextCareerRace();
		PROGRESSMGR->PostRequest();
		break;
	case MODE_FRONTEND:
		EnterState(STATE_FRONTEND);
		break;
	default:
		Warningf("mcGameState::DoEndMovie: unhandled game mode - defaulting to resuming the game");
		EnterState(STATE_GAME);
		break;
	}
}

// 0x004045E0
void mcGameState::Update()
{
	while (!Requests.IsEmpty()) {
		switch (Requests.Pop()) {
		case REQUEST_NONE:
			Quitf("Unimplemented request -- None");
			break;
		case REQUEST_PAUSE_SIMULATION:
			if (State == STATE_GAME || State == STATE_REPLAY)
				DoPauseSimulation();
			break;
		case REQUEST_RESUME_SIMULATION:
			DoResumeSimulation();
			break;
		case REQUEST_PAUSE_LOCALLY:
			if (State == STATE_GAME || State == STATE_REPLAY)
				DoPauseLocally();
			break;
		case REQUEST_RESUME:
			DoResume();
			break;
		case REQUEST_STEP_REPLAY:
			DoStepReplay();
			break;
		case REQUEST_RESTART:
		case REQUEST_START:
			DoRestart();
			break;
		case REQUEST_RELOAD_RACE:
			DoReloadRace();
			break;
		case REQUEST_CHANGE_AMBIENTS:
			DoChangeAmbients();
			break;
		case REQUEST_CHANGE_CONDITIONS:
			DoChangeConditions();
			break;
		case REQUEST_RELOAD_CITY:
			DoReloadCity();
			break;
		case REQUEST_CHANGE_CITY:
			DoChangeCity();
			break;
		case REQUEST_REPLAY:
			DoReplay();
			break;
		case REQUEST_END_RACE:
			DoEndRace();
			break;
		case REQUEST_MOVIE:
			DoMovie();
			break;
		case REQUEST_END_MOVIE:
			DoEndMovie();
			break;
		case REQUEST_FRONTEND:
			DoFrontEnd();
			break;
		case REQUEST_RELOAD_FRONTEND:
			DoReloadFrontEnd();
			break;
		case REQUEST_RACE_EDITOR:
			DoRaceEditor();
			break;
		case REQUEST_CAR_VIEWER:
			DoCarViewer();
			break;
		case REQUEST_LEAVE_CAR_VIEWER:
			DoLeaveCarViewer();
			break;
		case REQUEST_QUIT:
			DoQuit();
			break;
		default:
			Quitf("Unrecognized request");
			break;
		}
	}
}

// 0x004047A0
void mcGameState::EnterGameState()
{
	LoadRace(true);
	State = STATE_GAME;
	NETMGR->WaitForSync(mcNetManager::PHASE_LOADING_GAME);
	if (REPLAYMGR)
		REPLAYMGR->StartRecord();
	GAME->Reset(false);
	if (!CurrentRace.Unknown039)
		mcGame::StartTransition();
	if (datArgParser::Get("quitonload"))
		GAMESTATE->Post(REQUEST_QUIT);
	NETMGR->WaitForSync(mcNetManager::PHASE_READY);

	if (LoadingIconActive && !KeepLoadingIcon) {
		StopLoadingIcon(true);
		mcRaceBase *race = RACEMGR->Race;
		if (race->GetName() && GameMode == MODE_CAREER && GAMESTATE->State != STATE_REPLAY) {
			int text = mcLayer::TEXT_NONE;
			if (stricmp(race->GetName(), "Tutorial") == 0)
				text = mcLayer::TEXT_TUTORIAL;
			else if (stricmp(race->GetName(), "coprace") == 0)
				text = mcLayer::TEXT_COPRACE;
			if (text != mcLayer::TEXT_NONE) {
				STRINGTABLE.Kill();
				mcLayerMgr *layers = mcLayerMgr::Get();
				layers->GetLayer(mcLayerMgr::LAYER_RACE)->DisplayLoadingText(text);
				int buttons = 0;
				if (IsActionKeyPressed(ACTION_PAUSE) || ioKeyboard::KeyPressed(KEY_ESCAPE))
					buttons = ioPad::START;
				Displayf("Waiting for you to press start in EnterStateGame-gamestate.c, %d", buttons);
				PLAYERMGR->EnableInput(false, true);
				if (!CurrentRace.Unknown3C0 && !CurrentRace.Unknown3C1) {
					while (!(buttons & ioPad::START)) {
						ioPad::UpdateAll();
						ioKeyboard::Update();
						if (IsActionKeyPressed(ACTION_PAUSE) || ioKeyboard::KeyPressed(KEY_ESCAPE))
							buttons = ioPad::START;
						Timer::Sleep(33);
						AUDIOMGR->Update();
					}
				}
				DefaultFontName = "popup";
				STRINGTABLE.Load("mcstrings", LanguageID, 2, 0);
			}
		}
	}
	mcConfig::CreateRenderTargets();
	RACESTATE->SetState(mcRaceState::STATE_BEFORE_COUNTDOWN);
	GAME->Start();
}

// 0x004049E0
void mcGameState::EnterReplay()
{
	datShiplist::SetSection(":REPLAY");
	LoadRace(false);
	State = STATE_REPLAY;
	RACESTATE->SetState(mcRaceState::STATE_BEFORE_COUNTDOWN);
	REPLAYMGR->StartPlayback();
	GAME->Reset(true);
	if (!CurrentRace.Unknown039)
		mcGame::StartTransition();
	if (LoadingIconActive && !KeepLoadingIcon)
		StopLoadingIcon(false);
	GAME->Start();
}

// 0x00404A90
void mcGameState::EnterState(int state)
{
	switch (state) {
	case STATE_BOOT:
		EnterBoot();
		break;
	case STATE_GAME:
		EnterGameState();
		break;
	case STATE_REPLAY:
		EnterReplay();
		break;
	case STATE_MOVIE:
		EnterMovie();
		break;
	case STATE_FRONTEND:
		EnterFrontEnd();
		break;
	case STATE_RACE_EDITOR:
		State = state;
		EnterRaceEditor();
		break;
	case STATE_CAR_VIEWER:
		EnterCarViewer();
		break;
	case STATE_QUIT:
		EnterQuit();
		break;
	default:
		Quitf("mcGameState::EnterState - invalid State");
		break;
	}
	State = state;
	StepReplay = PausedLocally = SimulationPaused = false;
}

// 0x00404BC0
mcGameState::mcGameState()
{
	EnterState(STATE_BOOT);
	FrameMode = FRAMES_FIXED;
	FrameRate = gfxPipeline::RefreshRate;
	BaseFrameRate = gfxPipeline::RefreshRate;
	FrameRateScale = 1.0f;
	Samples = 1;
	FrameInterval = 0;
	SwapEarly = true;
	LoadLoadingIcons();
}

// 0x00404C20
void mcGameState::Create()
{
#line 120
	GAMESTATE = GameStateOwner = NEW mcGameState;
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void DisplayHeap()
{
}
