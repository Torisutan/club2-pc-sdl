// The file name and the names of the functions here are in the messages, the other names are ours.
#include "mcai/manager.h"

#include "core/new.h"
#include "core/output.h"
#include "gfx/rstate.h"
#include "mcai/cop.h"
#include "mcai/copheli.h"
#include "mcai/railnetwork.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcgame/car.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"
#include "mcgame/racebase.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "vector/mathutil.h"
#include <string.h>


void operator delete[](void *block);

aiOpponentManager *OPPONENTMGR;

aiCopHelicopter *aiCopMgr::Helicopters[MaxHelicopters];
aiCop *aiCopMgr::Cops[MaxCops];
int aiCopMgr::NumAreas;
mcAutoCopNode *aiCopMgr::Areas[MaxAreas];
int aiCopMgr::NumCops;
int aiCopMgr::NumPursuits;
int aiCopMgr::NumHelicopters;
aiPursuit aiCopMgr::Pursuits[MaxPursuits];

int aiCopMgr::MaxPursuers = 3;
float aiCopMgr::WrongWaySpeed = 60.0f;
float aiCopMgr::SpeedLimit = 100.0f;

// 0x004A9E60
aiOpponentManager::aiOpponentManager()
{
	NumOpponents = 0;
	Opponents = 0;
	UpdateIndex = 0;
}

// 0x004A9E70
aiOpponentManager::~aiOpponentManager()
{
	if (NumOpponents)
		delete[] Opponents;
}

// 0x004A9EA0
aiOpponentManager *aiOpponentManager::Create()
{
#line 59 "manager.cpp"
	return OPPONENTMGR = NEW aiOpponentManager;
}

// 0x004A9ED0
void aiOpponentManager::Shutdown()
{
	if (NumOpponents) {
		delete[] Opponents;
		NumOpponents = 0;
		Opponents = 0;
	}
}

// 0x004A9F20
void aiOpponentManager::Reset()
{
	UpdateIndex = 0;
	aiCopMgr::ClearPursuits();
	for (int i = 0; i < NumOpponents; i++)
		Opponents[i].Reset();
}

// 0x004A9F60
void aiOpponentManager::Update()
{
	int state = RACESTATE->State;
	float time = RACESTATE->Time;
	for (int i = 0; i < NumOpponents; i++) {
		bool started = true;
		if (state == mcRaceState::STATE_COUNTDOWN || state == mcRaceState::STATE_BEFORE_COUNTDOWN) {
			started = Opponents[i].UseEarlyStart < time;
			if (started)
				Opponents[i].Car->GetSim()->SetMode(vehCarSim::MODE_DRIVE);
		}
		if (started)
			Opponents[i].Update();
		else
			Opponents[i].UpdateBeforeStart();
	}
	UpdateIndex++;
	if (UpdateIndex >= NumOpponents)
		UpdateIndex = 0;
}

// 0x004A9FF0
bool aiOpponentManager::NeedsGoal(aiOpponent *)
{
	return true;
}

// 0x004AA000
void aiOpponentManager::FUN_004aa000()
{
	for (int i = 0; i < NumOpponents; i++)
		OPPONENTMGR->Opponents[i].Brain->SkipPreRacePath();
}

// 0x004AA040
void aiOpponentManager::Draw()
{
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetZTestEnable(true);
	gfxRenderState::SetZWriteEnable(false);
}

// 0x004AA070
void aiOpponentManager::Destroy()
{
	delete OPPONENTMGR;
	OPPONENTMGR = 0;
}

// 0x004AA0A0
void aiOpponentManager::Init(bool useResources)
{
	Displayf("aiOpponentManager:Init");
	if (CurrentRace.Unknown163) {
		mcRaceBase *race = RACEMGR->Race;
		NumOpponents = race->NumOpponents;
		NumCompetitors = 0;
		if (NumOpponents) {
			int numPlayers = CurrentRace.NumPlayers;
#line 99 "manager.cpp"
			Opponents = NEW aiOpponent[NumOpponents];
			for (int i = 0; i < NumOpponents; i++) {
				Opponents[i].Init(i, CarNames[race->OpponentInfo[i].Car], &race->OpponentInfo[i], i, useResources);
				Opponents[i].Unknown60 = false;
				int team;
				switch (NextRace.Teams) {
				case 0:
					team = 1;
					break;
				case 1:
					team = numPlayers + i < (numPlayers + NumOpponents) / 2 ? 2 : 1;
					break;
				default:
					team = (numPlayers + i) & 1 ? 1 : 2;
					break;
				}
				Opponents[i].Team = team;
				if (race->OpponentInfo[i].Competitor)
					NumCompetitors++;
			}
		}
		UpdateIndex = 0;
	}
}

// 0x004AA270
void aiCopMgr::Init()
{
	NumCops = 0;
	NumHelicopters = 0;
	NumAreas = 0;
	NumPursuits = 0;
}

// 0x004AA290
bool aiCopMgr::AddCop(aiCop *cop)
{
	if (NumCops < MaxCops) {
		Cops[NumCops++] = cop;
		return true;
	}
	Quitf("aiCopMgr:AddCop - too many cops");
	return false;
}

// 0x004AA2C0
bool aiCopMgr::RemoveCop(aiCop *cop)
{
	bool found = false;
	for (int i = 0; i < NumCops; i++) {
		if (Cops[i] == cop) {
			found = true;
			NumCops--;
			for (; i < NumCops; i++)
				Cops[i] = Cops[i + 1];
			break;
		}
	}
	return found;
}

// 0x004AA310
void aiCopMgr::CallCops(aiCop *caller, aiPursuit *pursuit)
{
	if (pursuit && pursuit->Racer->Virtual14() == 0)
		AUDIOMGR->FUN_0052b390(caller == 0);
	int count = 1;
	for (int i = 0; i < NumCops && count < MaxPursuers; i++) {
		if (Cops[i] != caller && Cops[i]->IsNear(pursuit) && Cops[i]->Join(pursuit))
			count++;
	}
}

// 0x004AA390
int aiCopMgr::CountAll(const aiPursuit *pursuit)
{
	int count = 0;
	for (int i = 0; i < NumCops; i++) {
		aiCop *cop = Cops[i];
		if ((cop->Mode == aiCop::MODE_CHASE || cop->Mode == aiCop::MODE_SURPRISE || cop->Mode == aiCop::MODE_ATTACK) &&
			cop->GetPursuit().Racer == pursuit->Racer && cop->GetCar()->GetSim()->Mode == vehCarSim::MODE_DRIVE)
			count++;
	}
	return count;
}

// 0x004AA410
int aiCopMgr::GetLevel(const aiSighting *sighting)
{
	int index = aiRailNetwork::Get()->FindRail(sighting->Racer->GetPosition());
	if (index < 0)
		return 0;
	aiRail *rail = RAILNETWORK->GetRail(index);
	aiRoad *road = RAILNETWORK->GetRoad(rail->Road);
	float speed = sighting->Racer->GetVelocity().Mag();
	if (speed > SpeedLimit * MPH)
		return sighting->IsPlayer ? 4 : 3;

	if (speed > WrongWaySpeed * MPH)
		return sighting->IsPlayer ? 2 : 1;
	switch (road->FindCurb(sighting->Racer->GetPosition())) {
	case 1:
		return sighting->IsPlayer ? 2 : 1;
	case 2:
		return sighting->IsPlayer ? 2 : 1;
	}
	switch (road->Type) {
	case aiRoad::TYPE_RAILROAD:
		if (aiRailNetwork::Get()->GetDistance(index, sighting->Racer->GetPosition()) < 10.0f)
			return sighting->IsPlayer ? 2 : 1;
		break;
	case aiRoad::TYPE_ROAD:
	case aiRoad::TYPE_FREEWAY:
		if (aiRailNetwork::Get()->GetDistance(index, sighting->Racer->GetPosition()) < 10.0f) {
			const Vector3 &start = RAILNETWORK->GetNode(rail->StartNode)->Direction;
			const Vector3 &end = RAILNETWORK->GetNode(rail->EndNode)->Direction;
			Vector3 direction(start.x, 0.0f, start.z);
			direction.Add(end);
			const Vector3 &backward = sighting->Racer->GetObstacleMatrix().c;
			if (direction.x * backward.x + direction.z * backward.z > 0.0f)
				return sighting->IsPlayer ? 2 : 1;
		}
		break;
	}
	return 0;
}

// 0x004AA5C0
void aiCopMgr::ClearPursuits()
{
	NumPursuits = 0;
	memset(Pursuits, 0, sizeof(Pursuits));
}

// 0x004AA5E0
void aiCopMgr::AddPursuit(const aiPursuit *pursuit)
{
	for (int i = 0; i < NumPursuits; i++) {
		if (Pursuits[i].Racer == pursuit->Racer) {
			if (pursuit->Level > Pursuits[i].Level)
				Pursuits[i].Level = pursuit->Level;
			return;
		}
	}
	if (NumPursuits < MaxPursuits)
		Pursuits[NumPursuits++] = *pursuit;
}

// 0x004AA640
aiPursuit *aiCopMgr::FindPursuit(mcRacer *racer)
{
	for (int i = 0; i < NumPursuits; i++)
		if (Pursuits[i].Racer == racer)
			return &Pursuits[i];
	return 0;
}

// 0x004AA670
int aiCopMgr::CountPursuers(aiPursuit *pursuit)
{
	int count = 0;
	for (int i = 0; i < NumCops; i++) {
		aiCop *cop = Cops[i];
		if (cop->Mode == aiCop::MODE_ATTACK && cop->GetPursuit().Racer == pursuit->Racer && cop->IsRunning())
			count++;
	}
	return count;
}

// 0x004AA6E0
int aiCopMgr::GetPursuerIndex(const aiPursuit *pursuit, const aiCop *cop)
{
	int index = 0;
	for (int i = 0; i < NumCops; i++) {
		aiCop *other = Cops[i];
		if (cop == other)
			return index;
		if (other->Mode == aiCop::MODE_ATTACK && other->GetPursuit().Racer == pursuit->Racer &&
			other->GetCar()->GetSim()->Mode == vehCarSim::MODE_DRIVE)
			index++;
	}
	return 0;
}

// 0x004AA760
bool aiCopMgr::IsPursued(const mcRacer *racer)
{
	for (int i = 0; i < NumCops; i++) {
		aiCop *cop = Cops[i];
		if ((cop->Mode == aiCop::MODE_CHASE || cop->Mode == aiCop::MODE_ATTACK) && cop->GetPursuit().Racer == racer && cop->IsRunning())
			return true;
	}
	return false;
}

// 0x004AA7E0
int aiCopMgr::CountPursuers(const mcRacer *racer)
{
	int count = 0;
	for (int i = 0; i < NumCops; i++) {
		aiCop *cop = Cops[i];
		if ((cop->Mode == aiCop::MODE_CHASE || cop->Mode == aiCop::MODE_ATTACK) && cop->GetPursuit().Racer == racer && cop->IsRunning())
			count++;
	}
	return count;
}

// 0x004AA860
mcCar *aiCopMgr::GetCar(const aiPursuit *pursuit)
{
	mcCar *car = 0;
	switch (pursuit->Racer->Virtual14()) {
	case 0:
	case 1:
		car = pursuit->Racer->Car;
		break;
	}
	return car;
}

// 0x004AA890
bool aiCopMgr::AddCop(aiCopHelicopter *helicopter)
{
	if (NumHelicopters < MaxHelicopters) {
		Helicopters[NumHelicopters++] = helicopter;
		return true;
	}
	Errorf("aiCopMgr:AddCop - too many helicopters");
	return false;
}

// 0x004AA8C0
void aiCopMgr::Update()
{
	for (int i = 0; i < NumHelicopters; i++)
		Helicopters[i]->Update();
}

// 0x004AA8F0
void aiCopMgr::Reset()
{
	for (int i = 0; i < NumHelicopters; i++)
		Helicopters[i]->Reset();
}

// 0x004AA920
void aiCopMgr::Draw()
{
	for (int i = 0; i < NumHelicopters; i++)
		Helicopters[i]->Draw();
}

// 0x004AA950
void aiCopMgr::FUN_004aa950()
{
	for (int i = 0; i < NumHelicopters; i++)
		Helicopters[i]->DrawLight();
}

// 0x004AA980
bool aiCopMgr::AddRespawnImmuneArea(mcAutoCopNode *area)
{
	if (NumAreas < MaxAreas) {
		Areas[NumAreas++] = area;
		return true;
	}
	Errorf("aiCopMgr:AddRespawnImmuneArea - too many areas");
	return false;
}

// 0x004AA9B0
bool aiCopMgr::IsRespawnAllowed(const Vector3 &position)
{
	for (int i = 0; i < NumAreas; i++)
		if (Areas[i]->IsInside(position))
			return false;
	return true;
}

// 0x004AAA00
mcAutoCopNode *aiCopMgr::FindRespawnImmuneArea(const Vector3 &position, float &radius)
{
	for (int i = 0; i < NumAreas; i++) {
		if (Areas[i]->IsInside(position)) {
			radius = sqrtf(Areas[i]->Radius2);
			return Areas[i];
		}
	}
	return 0;
}

// 0x004AAA60
bool aiCopMgr::HasRoom(const aiPursuit *pursuit)
{
	return CountAll(pursuit) < MaxPursuers ? true : false;
}
