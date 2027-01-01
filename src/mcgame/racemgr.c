#include "mcgame/racemgr.h"

#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "input/keyboard.h"
#include "mcai/ambienttraffic.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/const.h"
#include "mcgame/control.h"
#include "mcgame/game.h"
#include "mcgame/input.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/pausemenu.h"
#include "mcgame/playermgr.h"
#include "mcgame/racecheckpoint.h"
#include "mcgame/racectf.h"
#include "mcgame/racedestroy.h"
#include "mcgame/racedetonate.h"
#include "mcgame/racehookmen.h"
#include "mcgame/racelosecops.h"
#include "mcgame/raceroam.h"
#include "mcgame/racestate.h"
#include "mcgame/replay.h"
#include "mchud/hud.h"
#include "mchud/popup.h"
#include "snd_control/control.h"
#include "text/fonttex.h"


mcRaceMgr *RACEMGR;

// 0x0047BF80
mcRaceMgr::~mcRaceMgr()
{
	txtFreeFontTex(Font);
	delete Sound;
	delete Race;
}

// 0x0047BFC0
void mcRaceMgr::Destroy()
{
	delete RACEMGR;
	RACEMGR = 0;
}

// 0x0047BFE0
void mcRaceMgr::Resume()
{
	GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME_SIMULATION);
	PLAYERMGR->EnableInput(true, true);
	if (RACESTATE->State == mcRaceState::STATE_RACING)
		PLAYERMGR->SetMode(0);
}

// 0x0047C020
void mcRaceMgr::CreateRace()
{
	int type = CurrentRace.RaceType;
	switch (type) {
	case mcRaceConfig::TYPE_ROAM:
	case mcRaceConfig::TYPE_CRUISE:
	case mcRaceConfig::TYPE_FOLLOW:
#line 114
		Race = NEW mcRaceRoam;
		break;
	case mcRaceConfig::TYPE_HOOKMEN:
#line 118
		Race = NEW mcRaceHookmen(CurrentRace.NumHookmen);
		break;
	case mcRaceConfig::TYPE_UNORDERED:
	case mcRaceConfig::TYPE_UNORDERED_TIME_LOCAL:
	case mcRaceConfig::TYPE_UNORDERED_TIME_GLOBAL:
	case mcRaceConfig::TYPE_ORDERED:
	case mcRaceConfig::TYPE_ORDERED_TIME_LOCAL:
	case mcRaceConfig::TYPE_ORDERED_TIME_GLOBAL:
#line 127
		Race = NEW mcRaceCheckpoint(type);
		break;
	case mcRaceConfig::TYPE_CTF:
#line 131
		Race = NEW mcRaceCTF;
		break;
	case mcRaceConfig::TYPE_DETONATE:
#line 135
		Race = NEW mcRaceDetonate;
		break;
	case mcRaceConfig::TYPE_LOSE_COPS:
#line 139
		Race = NEW mcRaceLoseCops;
		break;
	case mcRaceConfig::TYPE_DESTROY:
#line 143
		Race = NEW mcRaceDestroy;
		break;
	}
}

// 0x0047C1A0
void mcRaceMgr::PostLoad()
{
	Race->PostLoad();
}

// 0x0047C1B0
bool mcRaceMgr::Load()
{
	int unknown = 4;
	if (CurrentRace.Unknown159)
		unknown = 5;
	TRAFFIC->FUN_004e63d0(unknown);

	bool loaded = false;
	Race->LoadResetPositions();
	bool traffic = CurrentRace.Unknown162 && CurrentRace.AmbientDensity;
	bool peds = CurrentRace.Unknown164 && CurrentRace.PedestrianDensity;

	if (CurrentRace.RaceType == mcRaceConfig::TYPE_HOOKMEN) {
		mcRaceHookmen *race = (mcRaceHookmen *)Race;
		RACESTATE->BeforeCountdownLength = 0.0f;
		RACESTATE->CountdownLength = 0.0f;
		race->SetupRoads();
		race->ResetRoads();
		for (int i = 0; i < CurrentRace.NumHookmen; i++) {
			int first = CurrentRace.CruiseRaces[i];
			int second = CurrentRace.FollowRaces[i];
			if (first >= 0)
				race->LoadCruiseRace(i, CurrentRace.GetCityName(), CityData[CurrentRace.City].RaceNames[first]);
			if (second >= 0)
				race->LoadFollowRace(i, CurrentRace.GetCityName(), CityData[CurrentRace.City].RaceNames[second]);
			if (i == 0 && (CurrentRace.City == mcRaceConfig::CITY_LA && first >= 0 || CurrentRace.City == mcRaceConfig::CITY_PARIS ||
				CurrentRace.City == mcRaceConfig::CITY_TOKYO))
				Race->LoadStartPositions(CurrentRace.GetCityName());
		}
		if (traffic)
			race->SetupTraffic();
		if (peds)
			race->SetupPeds();
		race->CopyOpponents();
		loaded = true;
	} else {
		if (strlen(CurrentRace.RaceName) && !CurrentRace.Unknown039) {
			loaded = Race->Load(CurrentRace.GetCityName(), CurrentRace.RaceName, 0);
			if (loaded)
				Race->LoadPathFindingShortcuts(CurrentRace.GetCityName(), CurrentRace.GetCityName());
		} else if (CurrentRace.Unknown039) {
			loaded = Race->FUN_00489710();
		}
		if (!loaded)
			return loaded;
		if (traffic && !CurrentRace.Unknown159)
			Race->SetupTraffic();
		if (peds && !CurrentRace.Unknown159)
			Race->SetupPeds();
	}
	return loaded;
}

// 0x0047C3F0
void mcRaceMgr::UpdatePauseUnpause()
{
	if (GAMESTATE->PausedLocally || GAMESTATE->SimulationPaused && PAUSEMENU->ControllerLost)
		return;
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (!NETMGR->IsActive() && i == CurrentRace.GetPlayer()) {
			mcPlayer *player = PLAYERMGR->GetPlayer(i);
			if ((ioKeyboard::KeyPressed(KEY_ESCAPE) || player->GetCar()->GetInput()->GetControl()->IsPressed(ACTION_PAUSE)) &&
				(PLAYERMGR->GetMode(i) == 0 || PLAYERMGR->GetMode(i) == 1)) {
				if (GAMESTATE->SimulationPaused) {
					if (GAMESTATE->State == mcGameStateBase::STATE_REPLAY) {
						PAUSEMENU->Open("Replay");
						mcReplay::PausedByMenu = 1;
						return;
					}
					if (!TransitionActive) {
						Sound->Play();
						int peer = NETMGR->GetMyIndex();
						if (peer >= 0) {
							if (PAUSEMENU->GetPlayer() == peer)
								NETMGR->SendResume();
							else
								Displayf("Sorry, only the person who paused can unpause");
						} else if (PAUSEMENU->CanResume && PAUSEMENU->GetPlayer() == i) {
							Resume();
							mcPopup::MenuHeight = 50;
							mcPopup::XOffset = 0.35f;
							PAUSEMENU->Close();
						}
					}
				} else if (NETMGR->IsActive()) {
					Sound->Play();
					NETMGR->SendPause();
				} else if (RACESTATE->State < 6 && !TransitionActive) {
					Sound->Play();
					GAMESTATE->Post(mcGameStateBase::REQUEST_PAUSE_SIMULATION);
					PAUSEMENU->OpenPause(i);
					mcReplay::PausedByMenu = 1;
				}
			}
		}
	}
}

// 0x0047C610
void mcRaceMgr::UpdatePauseUnpauseLocally()
{
	if (CurrentRace.Unknown159) {
		int index = CurrentRace.Unknown15C;
		if (CurrentRace.Players[index].Unknown18 >= 0 && (NETMGR->IsActive() || GAMESTATE->PausedLocally)) {
			mcPlayer *player = PLAYERMGR->GetPlayer(index);
			if ((ioKeyboard::KeyPressed(KEY_ESCAPE) || player->GetCar()->GetInput()->GetControl()->IsPressed(ACTION_PAUSE)) &&
				(PLAYERMGR->GetMode(index) == 0 || PLAYERMGR->GetMode(index) == 1)) {
				Displayf("UpdatePauseUnpauseLocally() - pressed by player %d", index);
				hudHud *hud = PLAYERMGR->GetPlayer(index)->GetHud();
				if (hud && hud->IsChatActive())
					return;
				if (PLAYERMGR->IsValid(index) && Race->Players[index].Finished)
					return;
				if (GAMESTATE->PausedLocally) {
					if (!TransitionActive && PAUSEMENU->GetPlayer() == index) {
						Sound->Play();
						if (PAUSEMENU->CanResume) {
							GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
							PLAYERMGR->EnableInput(true, true);
							Resume();
							mcPopup::MenuHeight = 50;
							mcPopup::XOffset = 0.35f;
							PAUSEMENU->Close();
						}
					}
				} else if (RACESTATE->State < 6) {
					Sound->Play();
					GAMESTATE->Post(mcGameStateBase::REQUEST_PAUSE_LOCALLY);
					PAUSEMENU->OpenPause(index);
				}
			}
		}
	}
}

// 0x0047C7D0
void mcRaceMgr::Update()
{
	if (!GAMESTATE->SimulationPaused)
		Race->Unknown14();
	if (PAUSEMENU->OptionsPopup->Kind != mcPopup::KIND_6) {
		UpdatePauseUnpause();
		UpdatePauseUnpauseLocally();
	}
	if (!GAMESTATE->SimulationPaused) {
		Race->Unknown18();
		Race->FUN_00485560();
	}
}

// 0x0047C830
void mcRaceMgr::Reset()
{
	RACESTATE->SetState(mcRaceState::STATE_BEFORE_COUNTDOWN);
	Race->Reset();
}

// 0x0047C850
void mcRaceMgr::Start()
{
	Race->Start();
}

// 0x0047C860
mcRaceMgr::mcRaceMgr()
{
	Race = 0;
	Font = txtGetFontTex("popup", false);
#line 54
	Sound = NEW sndControl("HUD:accept");
	Sound->SetGroup(AUDIOMGR->PauseGroup);
	CreateRace();
}

// 0x0047C8F0
mcRaceMgr *mcRaceMgr::Create()
{
#line 77
	RACEMGR = NEW mcRaceMgr;
	return RACEMGR;
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void mcRaceMgr::Draw()
{
}
