#include "mcgame/playermgr.h"

#include "core/new.h"
#include "core/output.h"
#include "mcai/railnetwork.h"
#include "mceffects/turboblurx.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mchud/hud.h"
#include "mclevel/level.h"
#include "snd_control/control3d.h"
#include "vehicle/feedback.h"
#include "vehicle/manager.h"


mcPlayerManager *PLAYERMGR;

// 0x00466F70
void mcPlayerManager::Destroy()
{
	delete PLAYERMGR;
	PLAYERMGR = 0;
}

// 0x00466F90
void mcPlayerManager::Init()
{
	if (LEVEL) {
		for (int i = 0; i < NumPlayers; i++)
			if (Players[i] && CurrentRace.Players[i].View != -1)
				Players[i]->CreateHud();
	}
}

// 0x00466FE0
mcPlayer *mcPlayerManager::GetPlayer(int index)
{
	return Players[index];
}


// 0x00466FF0
void mcPlayerManager::UpdateDeadPlayers()
{
	for (int i = 0; i < NumPlayers; i++) {
		mcPlayer *player = DeadPlayers[i];
		if (player) {
		}
	}
}

// 0x00467010
void mcPlayerManager::Draw()
{
	if (CurrentRace.Unknown159) {
		DrawPlayer(CurrentRace.Unknown15C);
	} else {
		for (int i = NumPlayers - 1; i >= 0; i--)
			if (Players[i])
				DrawPlayer(i);
	}
}

// 0x00467090
void mcPlayerManager::Reset()
{
	for (int i = 0; i < NumPlayers; i++)
		if (Players[i])
			Players[i]->Reset();
}

// 0x004670C0
void mcPlayerManager::EnableInput(bool on, bool all)
{
	for (int i = 0; i < NumPlayers; i++)
		if (Players[i])
			Players[i]->EnableInput(on, all);
}

// 0x00467100
int mcPlayerManager::GetMode(int player)
{
	return Players[player]->GetMode();
}

// 0x00467110
void mcPlayerManager::SetMode(int mode)
{
	for (int i = 0; i < NumPlayers; i++)
		if (Players[i])
			Players[i]->SetMode(mode);
}

// 0x00467150
void mcPlayerManager::KillPlayer(int player)
{
	if (!Players[player]) {
		Warningf("mcPlayerManager::KillPlayer() - player %d not valid", player);
		return;
	}
	RACERS->Remove(Players[player]);
	Unknown2C[player] = 2;
	DeadPlayers[player] = Players[player];
	Players[player]->RemoveCar();
	Players[player] = 0;
}

// 0x004671B0
mcPlayerManager::mcPlayerManager()
{
	NumPlayers = CurrentRace.NumPlayers;
	mcTurboBlur::Create();
	for (int i = 0; i < MaxPlayers; i++) {
		Unknown2C[i] = 0;
		DeadPlayers[i] = 0;
	}
	for (i = 0; i < MaxPlayers; i++) {
		if (i >= NumPlayers)
			Players[i] = 0;
		else {
			if (CurrentRace.Unknown159) {
				if (NETMGR->IsActive()) {
					if (!NETMGR->IsValid(i)) {
						Warningf("Player #%d is not valid", i + 1);
						Players[i] = 0;
						continue;
					}
				} else if (i != CurrentRace.Unknown15C) {
					Warningf("Not connected so player #%d is not valid", i + 1);
					Players[i] = 0;
					continue;
				}
			}

			bool hasView = CurrentRace.Players[i].Unknown20 != -1;
			const char *carName = CarNames[CurrentRace.Players[i].Car];
			int controller = CurrentRace.Players[i].Controller;
#line 121 "playermgr.c"
			Players[i] = NEW mcPlayer(i, carName, controller, hasView);

			int team = NextRace.Players[i].Team;
			if (!CurrentRace.Unknown159 || !team) {
				switch (NextRace.Teams) {
				case 1:
					team = 2;
					break;
				default:
					team = i & 1 ? 1 : 2;
					break;
				}
			}
			Players[i]->Team = team;
		}
	}
	if (RAILNETWORK)
		RAILNETWORK->SetNumPlayers(NumPlayers);
	Current = 0;
}

// 0x00467360
mcPlayerManager::~mcPlayerManager()
{
	for (int i = NumPlayers - 1; i >= 0; i--) {
		if (DeadPlayers[i]) {
			delete DeadPlayers[i];
			DeadPlayers[i] = 0;
		} else if (Players[i]) {
			delete Players[i];
			Players[i] = 0;
		}
	}
	mcTurboBlur::Destroy();
	NumPlayers = 0;
}

// 0x004673E0
void mcPlayerManager::Update()
{
	UpdateDeadPlayers();
	snd3DControl::UpdateListeners();
	if (GAMESTATE->SimulationPaused) {
		for (int i = 0; i < NumPlayers; i++)
			if (Players[i])
				Players[i]->UpdatePaused();
		return;
	}

	for (int i = 0; i < NumPlayers; i++) {
		if (Players[i])
			Players[i]->Update();
		if (CurrentRace.Unknown159 && CurrentRace.Unknown15C == i && GAMESTATE->PausedLocally) {
			mcCar *car = Players[i]->GetCar();
			car->Feedback->Enable(false);
			car->Feedback->Reset(true);
			if (!Players[i]->GetHud()->IsChatActive()) {
				car->Sim->Throttle = 0.0f;
				car->Sim->Brakes = 0.1f;
			}
		}
	}
	vehManager::GetInstance()->Update();
}

// 0x004674B0
mcPlayerManager *mcPlayerManager::Create()
{
#line 44
	PLAYERMGR = NEW mcPlayerManager;
	return PLAYERMGR;
}
