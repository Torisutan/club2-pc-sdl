// The file name is in the exe, the names are ours.
#include <new>
#include "mcgame/racehookmen.h"

#include "core/new.h"
#include "data/string.h"
#include "data/timemgr.h"
#include "data/unicode.h"
#include "mcai/ambienttraffic.h"
#include "mcai/hookman.h"
#include "mcai/manager.h"
#include "mcai/pathgraph.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcbanger/bangermgr.h"
#include "mcgame/carmodel.h"
#include "mcgame/const.h"
#include "mcgame/input.h"
#include "mcgame/mcdata.h"
#include "mcgame/playermgr.h"
#include "mcgame/progressmanager.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/splash.h"
#include "mcped/pedmgr.h"
#include "text/stringdata.h"
#include "text/stringtable.h"


const char *const mcRaceHookmen::MessageNames[NumMessages] = {
	"hud_follow", "hud_you_lost", "hud_catch_up", 0, "hud_keep_up", "hud_flash_lights"
};
const char *const mcRaceHookmen::BreakinNames[] = { "moses", "gina", "gina_tokyo" };

// 0x00495880
void mcRaceHookmen::CopyOpponents()
{
	if (NoCruiseRaces && NoFollowRaces) {
		NumOpponents = 0;
		return;
	}
	for (int i = 0; i < NumOpponents; i++) {
		mcRaceRoam *follow = &FollowRaces[i];
		mcRaceRoam *cruise = &CruiseRaces[i];
		if (follow->NumOpponents == 1) {
			OpponentInfo[i] = follow->OpponentInfo[0];
			FollowRoutes[i] = follow->OpponentInfo[0].Route;
			NoFollowRaces = false;
		}
		if (cruise->NumOpponents == 1) {
			OpponentInfo[i] = cruise->OpponentInfo[0];
			CruiseRoutes[i] = cruise->OpponentInfo[0].Route;
			NoCruiseRaces = false;
		}
		OpponentInfo[i].Kind = mcRaceOpponent::KIND_HOOKMAN;
		OpponentInfo[i].Route = CruiseRoutes[i];
		OpponentInfo[i].Unknown44 = FollowRoutes[i];
		OpponentInfo[i].Unknown09 = (signed char)i;
	}
}

// 0x00495990
void mcRaceHookmen::Shutdown()
{
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++)
		OpponentInfo[i].Reset();
	delete[] FollowRaces;
	FollowRaces = 0;
	delete[] FollowRoutes;
	FollowRoutes = 0;
	delete[] CruiseRaces;
	CruiseRaces = 0;
	delete[] CruiseRoutes;
	CruiseRoutes = 0;
}

// 0x00495A50
void mcRaceHookmen::Reset()
{
	if (CruiseRaces || FollowRaces || CruiseRoutes || FollowRoutes) {
		for (int i = 0; i < NumOpponents; i++) {
			if (CruiseRoutes[i])
				CruiseRoutes[i]->Reset();
			if (FollowRoutes[i])
				FollowRoutes[i]->Reset();
		}
	}
	LostTime = 0.0f;
	FollowShown = false;
	Countdown = 0;
	FlashLightsTime = 5.0f;
	ResetTriggers();
}

// 0x00495AE0
void mcRaceHookmen::ResetTriggers()
{
	mcRaceBase::ResetTriggers();
	for (int i = 0; i < NumOpponents; i++) {
		CruiseRaces[i].ResetTriggers();
		FollowRaces[i].ResetTriggers();
	}
}

// 0x00495B30
void mcRaceHookmen::ShowMessage(int player, aiOpponent *opponent, int message)
{
	USES_UNICODE;
	hudSplashMgr *splash = GetPlayer(player)->GetHud()->GetSplash();
	wchar_t text[80];
	if (message == MESSAGE_KEEP_UP || message == MESSAGE_CATCH_UP)
		WStringCopy(text, Messages[message]->GetText());
	else if (message == MESSAGE_COUNTDOWN)
		WStringFormat(text, UNICODE_COPY("%d"), Countdown);
	else if (message == MESSAGE_FLASH_LIGHTS)
		WStringFormat(text, UNICODE_COPY("%s %s"), GetPlayer(0)->GetCar()->GetInput()->GetHeadlightsInputText(), Messages[MESSAGE_FLASH_LIGHTS]->GetText());
	else {
		if (!opponent)
			return;
		WStringFormat(text, UNICODE_COPY("%s %s"), Messages[message]->GetText(),
			UNICODE_COPY(CityData[CurrentRace.City].HookmanNames[opponent->Brain->Hookman]));
	}
	int index;
	if (message == MESSAGE_CATCH_UP || message == MESSAGE_COUNTDOWN)
		index = Countdown & 1 ? hudSplashMgr::HOOKMAN_TIMER : hudSplashMgr::HOOKMAN_TIMER_2;
	else if (message == MESSAGE_FLASH_LIGHTS)
		index = hudSplashMgr::HOOKMAN_WIDE;
	else
		index = hudSplashMgr::HOOKMAN;
	splash->SetText(index, text);
	splash->Start(index);
}

// 0x00495D10
void mcRaceHookmen::FollowCompleted()
{
	PLAYERMGR->SetMode(3);
	AUDIOMGR->FUN_0052b380();
	Players[0].Finished = true;
	Players[0].Time = RACESTATE->GetTime();
	Players[0].Won = true;
	RACEMGR->Race->ReportResult(mcProgressManager::RESULT_WON);
	hudSplashMgr *splash = GetPlayer(0)->GetHud()->GetSplash();
	splash->SetText(hudSplashMgr::PREPARE, STRINGTABLE.Get("Follow Completed")->GetText());
	splash->Start(hudSplashMgr::PREPARE);
	if (RACESTATE->State != mcRaceState::STATE_ALL_FINISHED)
		RACESTATE->SetState(mcRaceState::STATE_ALL_FINISHED);
}

// 0x00495DB0
void mcRaceHookmen::UpdateTriggers()
{
	for (int i = 0; i < NumOpponents; i++)
		CruiseRaces[i].UpdateTriggers();
	for (int j = 0; j < NumOpponents; j++)
		FollowRaces[j].UpdateTriggers();
}

// 0x00495E20
bool mcRaceHookmen::GetArrowTarget(int player, Vector3 &position)
{
	const Vector3 &playerPosition = GetPlayer(player)->GetCar()->GetPosition();
	bool found = false;
	if (!NoFollowRaces && !NoCruiseRaces) {
		float best = FLT_MAX;
		bool following = false;
		for (int i = 0; i < NumOpponents; i++) {
			mcCar *car = OPPONENTMGR->GetOpponent(i)->GetCar();
			if (car->GetModel()->Unknown965C) {
				bool active = false;
				Vector3 target;
				if (CruiseRaces[i].Unknown04Data) {
					if (FollowRaces[i].Unknown04Data)
						continue;
					target = car->GetPosition();
					active = true;
				} else
					target = car->GetPosition();
				if (active && !following) {
					following = true;
					position = target;
					best = target.Dist2(playerPosition);
					found = true;
				} else {
					float dist2 = target.Dist2(playerPosition);
					if (dist2 < best && active == following) {
						best = dist2;
						position = target;
						found = true;
					}
				}
			}
		}
	} else if (OPPONENTMGR->GetNumOpponents() == 1) {
		mcCar *car = OPPONENTMGR->GetOpponent(0)->GetCar();
		if (car->GetModel()->Unknown965C) {
			position.Set(car->GetPosition());
			found = true;
		}
	}
	return found;
}

// 0x00496030
bool mcRaceHookmen::LoadFollowRace(int hookman, const char *city, const char *name)
{
	if (FollowRaces[hookman].Load(city, name, this)) {
		NoFollowRaces = false;
		return true;
	}
	return false;
}

// 0x00496070
bool mcRaceHookmen::LoadCruiseRace(int hookman, const char *city, const char *name)
{
	if (CruiseRaces[hookman].Load(city, name, this)) {
		NoCruiseRaces = false;
		return true;
	}
	return false;
}

// 0x004960B0
void mcRaceHookmen::PostLoad()
{
	for (int i = 0; i < NumOpponents; i++) {
		if (FollowRaces[i].NumOpponents == 1) {
			aiHookman *driver = (aiHookman *)OPPONENTMGR->GetOpponent(i)->Brain;
			driver->SetFollowLimits(FollowRaces[i].FollowMaxDistance, FollowRaces[i].FollowCountdown);
		}
	}
	mcRaceBase::PostLoad();
}

// 0x00496120
void mcRaceHookmen::DrawTriggers()
{
	for (int i = 0; i < NumOpponents; i++)
		CruiseRaces[i].DrawTriggers();
	for (int j = 0; j < NumOpponents; j++)
		FollowRaces[j].DrawTriggers();
}

// 0x00496190
void mcRaceHookmen::DrawPickUps(int player)
{
	for (int i = 0; i < NumOpponents; i++)
		CruiseRaces[i].DrawPickUps(player);
	for (int j = 0; j < NumOpponents; j++)
		FollowRaces[j].DrawPickUps(player);
}

// 0x00496210
bool mcRaceHookmen::StartFlythrough()
{
	if (NumOpponents > 1)
		return mcRaceBase::StartFlythrough();
	if (NumOpponents == 1)
		return FollowRaces[0].StartFlythrough();
	return false;
}

// 0x00496230
bool mcRaceHookmen::UpdateFlythrough()
{
	if (NumOpponents > 1)
		return mcRaceBase::UpdateFlythrough();
	if (NumOpponents == 1)
		return FollowRaces[0].UpdateFlythrough();
	return false;
}

// 0x00496250
int mcRaceHookmen::Unknown78()
{
	if (NumOpponents > 0)
		return FollowRaces[0].Unknown78();
	return CameraTransition;
}

// 0x00496270
mcRaceHookmen::~mcRaceHookmen()
{
	Shutdown();
}

// 0x00496290
void mcRaceHookmen::Allocate()
{
	OpponentInfo = NEW mcRaceOpponent[NumOpponents];
	Opponents = NEW mcOpponentProgress[NumOpponents];
	CruiseRaces = NEW mcRaceRoam[NumOpponents];
	FollowRaces = NEW mcRaceRoam[NumOpponents];
	CruiseRoutes = NEW aiPathGraph *[NumOpponents];
	FollowRoutes = NEW aiPathGraph *[NumOpponents];
	for (int i = 0; i < NumOpponents; i++) {
		CruiseRoutes[i] = 0;
		FollowRoutes[i] = 0;
	}
}

// 0x004964A0
void mcRaceHookmen::SetupTraffic()
{
	if (NoCruiseRaces && NoFollowRaces)
		return;
	int count = 0;
	if (!NoCruiseRaces) {
		for (int i = 0; i < NumOpponents; i++)
			count += CruiseRaces[i].ControlledAmbients.GetCount();
	}
	if (!NoFollowRaces) {
		for (int i = 0; i < NumOpponents; i++)
			count += FollowRaces[i].ControlledAmbients.GetCount();
	}
	if (count) {
		TRAFFIC->SetNumRaceVehicles(count);
		if (!NoCruiseRaces) {
			for (int i = 0; i < NumOpponents; i++)
				TRAFFIC->AddRaceVehicles(&CruiseRaces[i]);
		}
		if (!NoFollowRaces) {
			for (int i = 0; i < NumOpponents; i++)
				TRAFFIC->AddRaceVehicles(&FollowRaces[i]);
		}
	}
}

// 0x004965A0
void mcRaceHookmen::SetupPeds()
{
	int count = 0;
	if (NoCruiseRaces && NoFollowRaces)
		return;
	if (!NoCruiseRaces) {
		for (int i = 0; i < NumOpponents; i++)
			for (int j = 0; j < CruiseRaces[i].ControlledPeds.GetCount(); j++)
				count += CruiseRaces[i].ControlledPeds[j].NumVariants;
	}
	if (!NoFollowRaces) {
		for (int i = 0; i < NumOpponents; i++)
			for (int j = 0; j < FollowRaces[i].ControlledPeds.GetCount(); j++)
				count += FollowRaces[i].ControlledPeds[j].NumVariants;
	}
	PEDMGR->SetNumRacePaths(count);
	if (count) {
		if (!NoCruiseRaces) {
			for (int i = 0; i < NumOpponents; i++)
				PEDMGR->AddRacePeds(&CruiseRaces[i]);
		}
		if (!NoFollowRaces) {
			for (int i = 0; i < NumOpponents; i++)
				PEDMGR->AddRacePeds(&FollowRaces[i]);
		}
	}
}

// 0x004966C0
void mcRaceHookmen::Unknown14()
{
	if (CurrentRace.Unknown3C0 && RACESTATE->GetTime() > 5.0f && !ResultReported) {
		PROGRESSMGR->SelectHookman(0);
		FollowCompleted();
	}
	if (NoCruiseRaces && NoFollowRaces) {
		if (!ResultReported) {
			PROGRESSMGR->SelectHookman(0);
			FollowCompleted();
		}
		Unknown04Data = true;
	} else if (NoCruiseRaces)
		((aiHookman *)OPPONENTMGR->GetOpponent(0)->Brain)->OnlyFollow = true;
	mcRaceBase::Unknown14();
}

// 0x00496760
void mcRaceHookmen::Unknown18()
{
	mcRaceBase::Unknown18();
	bool completed = false;
	aiOpponent *lost = 0;
	aiOpponent *followed = 0;
	aiOpponent *tooFar = 0;
	aiOpponent *cruising = 0;
	int seconds = 0;
	mcPlayer *player = PLAYERMGR->GetPlayer(0);
	for (int i = 0; i < NumOpponents; i++) {
		aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
		aiHookman *driver = (aiHookman *)opponent->Brain;
		if (driver->Type == aiBrain::TYPE_HOOKMAN) {
			if (driver->HasEscaped() && player->GetCar()->GetPosition().FlatDist2(opponent->GetCar()->GetPosition()) < 28.0f * 28.0f)
				completed = true;
			if (driver->Lost)
				lost = opponent;
			else if (driver->FUN_004afa30()) {
				followed = opponent;
				if (driver->FUN_004afa60()) {
					tooFar = opponent;
					seconds = (int)driver->CatchUpTime + 1;
				}
			} else if (NoCruiseRaces && driver->FUN_004afa50())
				cruising = opponent;
		}
	}
	if (completed) {
		if (!ResultReported) {
			FollowCompleted();
			ResultReported = true;
		}
	} else if (!ResultReported && RACESTATE->State < mcRaceState::STATE_ALL_FINISHED) {
		if (lost) {
			if (NoCruiseRaces) {
				if (LostTime == 0.0f) {
					LostTime = 4.0f;
					FlashLightsTime = 9.0f;
					PLAYERMGR->SetMode(3);
					ShowMessage(0, lost, MESSAGE_LOST);
				} else {
					LostTime -= datTimeManager::GetSeconds();
					if (LostTime < 0.0f) {
						LostTime = 0.0f;
						FlashLightsTime = 0.5f;
						player->GetCar()->GetSim()->Nitro->Reset();
						player->GetCar()->GetSim()->ResetDamage();
						player->Reset();
						((aiHookman *)lost->Brain)->Cruise();
						PROGRESSMGR->SelectHookman((unsigned char)lost->Index);
						mcBangerManager::Get()->Reset();
						player->StartHandOfGod();
					}
				}
			} else {
				player->GetCar()->GetSim()->Nitro->Reset();
				player->GetCar()->GetSim()->ResetDamage();
				player->StartHandOfGod();
				ShowMessage(0, lost, MESSAGE_LOST);
				((aiHookman *)lost->Brain)->Cruise();
			}
		} else if (followed && !FollowShown && player->GetCar()->GetSim()->Mode != vehCarSim::MODE_UNKNOWN2) {
			FollowShown = true;
			ShowMessage(0, followed, MESSAGE_FOLLOW);
			PLAYERMGR->SetMode(0);
			AUDIOMGR->Follow(0, followed->Index);
		} else if (tooFar && Countdown != seconds) {
			if (Countdown == 0) {
				Countdown = seconds;
				ShowMessage(0, tooFar, MESSAGE_CATCH_UP);
				AUDIOMGR->FUN_0052b360();
			} else {
				Countdown = seconds;
				ShowMessage(0, tooFar, MESSAGE_COUNTDOWN);
			}
		} else if (!tooFar && Countdown != 0) {
			ShowMessage(0, followed, MESSAGE_KEEP_UP);
			AUDIOMGR->FUN_0052b370();
		} else if (cruising && RACESTATE->GetTime() > 0.0f) {
			PLAYERMGR->SetMode(1);
			if (FlashLightsTime < 0.0f) {
				ShowMessage(0, 0, MESSAGE_FLASH_LIGHTS);
				FlashLightsTime = 3.0f;
			} else
				FlashLightsTime -= datTimeManager::GetSeconds();
		}
	}
	if (!followed)
		FollowShown = false;
	if (!tooFar)
		Countdown = 0;
}

// 0x00496B60
mcRaceHookmen::mcRaceHookmen(int count) : mcRaceBase(mcRaceConfig::TYPE_HOOKMEN)
{
	NumOpponents = count;
	NoCruiseRaces = true;
	NoFollowRaces = true;
	Allocate();
	for (int i = 0; i < NumMessages; i++) {
		if (MessageNames[i])
			Messages[i] = STRINGTABLE.Get(MessageNames[i]);
		else
			Messages[i] = 0;
	}
	const char *name = BreakinNames[CurrentRace.City];
	if (name)
		BreakinHookman = StringDuplicate(name, __FILE__, __LINE__);
}
