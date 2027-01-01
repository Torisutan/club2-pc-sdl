// The file name is in the exe, next to its allocations. For the names see the header.
#include "mcped/pedmgr.h"

#include <float.h>
#include <stdio.h>
#include "core/new.h"
#include "data/random.h"
#include "core/output.h"
#include "mcai/feedroadmanager.h"
#include "mcai/railnetwork.h"
#include "mcfe/cheatcodes.h"
#include "mcgame/mcdata.h"
#include "mcgame/racebase.h"
#include "mcped/ped.h"


// #line gives an allocation its original line number, which the exe holds.

extern const float Unknown0064E948;                      // 50
extern const float Unknown0064E94C;                      // 90
extern float Unknown006C39A0;
extern float Unknown006C39A4;

mcPedMgr *PEDMGR;                                        // 0x006C38B8
bool Unknown006C38D4;

// The variants of a man and of a woman. The city goes in front.
const char *MaleNames[3] = { "bizman01", "yngman01", "yngman02" };	// 0x006736B8
const char *FemaleNames[4] = { "bizwmn01", "yngwmn1", "yngwmn2", "yngwmn2_pants" };	// 0x006736C4

// 0x005407E0
void mcPedMgr::SetDensity(int count)
{
	MaxPeds = count;
}

// 0x005407F0
void mcPedMgr::Load()
{
	char city[8];
	char name[256];
	unsigned int i;
	switch (CurrentRace.City) {
	case mcRaceConfig::CITY_LA:
		sprintf(city, "l_");
		break;
	case mcRaceConfig::CITY_PARIS:
		sprintf(city, "p_");
		break;
	case mcRaceConfig::CITY_TOKYO:
		sprintf(city, "t_");
		break;
	default:
		sprintf(city, "t_");
		break;
	}
	Types[0] = Manager->Get("anim", "mped01", "ped");
	Types[1] = Manager->Get("anim", "fped01", "ped");
	Types[0]->Female = 0;
	Types[1]->Female = 1;
	for (i = 0; i < sizeof(MaleNames) / sizeof(MaleNames[0]); i++) {
		formatf(name, sizeof(name), "%s%s", city, MaleNames[i]);
		Types[0]->AddVariant(name);
	}
	for (i = 0; i < sizeof(FemaleNames) / sizeof(FemaleNames[0]); i++) {
		formatf(name, sizeof(name), "%s%s", city, FemaleNames[i]);
		Types[1]->AddVariant(name);
	}
	for (int j = 0; j < NumPeds; j++) {
#line 157
		Peds[j] = NEW mcPed;
	}
	if (!FeedRoads) {
#line 161
		FeedRoads = NEW FeedRoadManager(1);
	}
}

// 0x00540980
void mcPedMgr::DeactivateAll()
{
	int i;
	for (i = 0; i < NumPeds; i++) {
		if (Peds[i]->Active)
			Peds[i]->Deactivate();
	}
	for (i = 0; i < NumRacePeds; i++) {
		if (RacePeds[i]->Active)
			RacePeds[i]->DeactivateControlled();
	}
}

// 0x005409E0
void mcPedMgr::Reset()
{
	FeedRoads->NumPlayers = RAILNETWORK->FeedRoads->NumPlayers;
	FeedRoads->Reset();
	DeactivateAll();
	Unknown84 = 0;
	for (int i = 0; i < NumRacePeds; i++) {
		if (!RacePeds[i]->IsTriggerControlled())
			RacePeds[i]->ActivateControlled();
	}
	Unknown006C39A4 = Unknown0064E948;
	Unknown006C39A0 = Unknown0064E94C;
}

// 0x00540A70
void mcPedMgr::SetPlayer(int index, const Matrix34 &matrix)
{
	FeedRoads->SetPlayer(index, matrix);
}

// 0x00540A80
void mcPedMgr::SetNumRacePaths(int count)
{
	NumRacePeds = count;
	NumRaceTypes = 0;
	for (int i = 0; i < MaxRaceTypes; i++)
		RaceTypes[i] = 0;
	if (NumRacePeds) {
#line 261
		RacePeds = NEW mcPed *[NumRacePeds];
		for (int j = 0; j < NumRacePeds; j++) {
#line 264
			RacePeds[j] = NEW mcPed;
		}
	}
	NumRacePedsAdded = 0;
}

// 0x00540B30
void mcPedMgr::ReleaseRace()
{
	int i;
	if (NumRacePeds && RacePeds) {
		for (i = 0; i < NumRacePeds; i++) {
			if (RacePeds[i]->Active)
				RacePeds[i]->DeactivateControlled();
			RacePeds[i]->ReleaseType();
			delete RacePeds[i];
		}
		delete[] RacePeds;
		NumRacePeds = 0;
		RacePeds = 0;
	}
	for (i = 0; i < NumRaceTypes; i++) {
		RaceTypes[i]->Release();
		RaceTypes[i] = 0;
	}
	NumRaceTypes = 0;
}

// 0x00540BF0
void mcPedMgr::RemoveIfFar(mcPed *ped)
{
	if (!ped->Active)
		return;
	int count = RAILNETWORK->FeedRoads->NumPlayers;
	bool outside = true;
	for (int i = 0; i < count; i++) {
		if (!CurrentRace.Unknown159 || i == CurrentRace.Unknown15C) {
			Vector2 position(ped->Model.Matrix.d.x, ped->Model.Matrix.d.z);
			if (!FeedRoads->GetView(i)->IsOutside(2, position))
				outside = false;
		}
	}
	if (outside)
		ped->Deactivate();
}

// 0x00540C90
mcPed *mcPedMgr::GetFree()
{
	for (int i = 0; i < MaxPeds; i++) {
		if (!Peds[i]->Active)
			return Peds[i];
	}
	return 0;
}

// 0x00540CD0
unsigned short mcPedMgr::FindEmptiestRail(const aiRoad *road)
{
	if (!road->NumRails)
		return 0xffff;
	float least = FLT_MAX;
	unsigned short found = 0xffff;
	for (int i = 0; i < road->NumRails; i++) {
		unsigned short index = road->Rails[i];
		aiRail *rail = RAILNETWORK->GetRail(index);
		if (rail->Flags & aiRail::FLAG_SIDEWALK) {
			float density = rail->Occupied.Get() / (rail->Length * 0.1f);
			if (least > density && RAILNETWORK->GetRoad(rail->Road)->PedestrianDensity > density) {
				least = density;
				found = index;
			}
		}
	}
	return found;
}

// 0x00540DB0
bool mcPedMgr::CanAppear(int rail, const float &part, bool hidden)
{
	Vector3 position;
	RAILNETWORK->GetPosition(RAILNETWORK->GetRail(rail), part, position);
	if (hidden) {
		int count = RAILNETWORK->FeedRoads->NumPlayers;
		for (int i = 0; i < count; i++) {
			Vector2 position2(position.x, position.z);
			if (FeedRoads->GetView(i)->IsVisible(position2))
				return true;
		}
		return false;
	}
	return true;
}

// 0x00540E50
void mcPedMgr::StartRace()
{
	int i;
	if (Unknown006C38D4) {
		for (i = 0; i < NumPeds; i++) {
			if (Peds[i])
				Peds[i]->Animator.InitSpeeds();
		}
	}
	for (i = 0; i < NumRacePeds; i++)
		RacePeds[i]->StartRace();
}

// 0x00540EB0
void mcPedMgr::SkipStart()
{
	for (int i = 0; i < NumRacePeds; i++)
		RacePeds[i]->SkipStart();
}

// 0x00540EE0
mcPedMgr::mcPedMgr()
{
	int i;
	Manager = mcPedModelManager::Acquire();
	for (i = 0; i < MaxTypes; i++)
		Types[i] = 0;
	MaxPeds = NumPeds;
	for (i = 0; i < NumPeds; i++)
		Peds[i] = 0;
	FeedRoads = 0;
	NumRaceTypes = 0;
	for (i = 0; i < MaxRaceTypes; i++)
		RaceTypes[i] = 0;
	NumRacePeds = 0;
	RacePeds = 0;
	NumRacePedsAdded = 0;
	PEDMGR = this;
}

// 0x00540FA0
mcPedMgr::~mcPedMgr()
{
	int i;
	PEDMGR = 0;
	delete FeedRoads;
	DeactivateAll();
	for (i = 0; i < NumPeds; i++)
		delete Peds[i];
	for (i = 0; i < MaxTypes; i++) {
		if (Types[i])
			Types[i]->Release();
	}
	mcPedModelManager::Free();
}

// 0x00541040
void mcPedMgr::AddRacePeds(mcRaceBase *race)
{
	for (int i = 0; i < race->ControlledPeds.GetCount(); i++) {
		const char *name = race->ControlledPeds[i].Model;
		mcPedModelType *type = Manager->Get("anim", name, "ped");
		if (name[0] == 'f')
			type->Female = 1;
		RaceTypes[NumRaceTypes] = type;
		NumRaceTypes++;
		for (int j = 0; j < race->ControlledPeds[i].NumVariants; j++) {
			RacePeds[NumRacePedsAdded]->InitControlled(type, race->ControlledPeds[i].Variants[j], &race->ControlledPeds[i]);
			NumRacePedsAdded++;
		}
	}
}


// 0x00541130
void mcPedMgr::AddPeds(int count, bool anywhere)
{
	if (anywhere)
		FeedRoads->FindAll();
	if (!FeedRoads->HasRoads())
		return;
	int added = 0;
	if (count == 0)
		return;
	int tries = count * 12;
	for (int i = 0; i < tries; i++) {
		int road = FeedRoads->GetRoad();
		if (road == -1)
			break;
		mcPed *ped = GetFree();
		if (!ped)
			break;
		unsigned short rail = FindEmptiestRail(RAILNETWORK->GetRoad(road));
		if (rail != 0xffff) {
			float part = Random.frand();
			if (CanAppear(rail, part, !anywhere)) {
				ped->Activate(Types[irand() % 2], rail, part);
				added++;
			}
		}
		if (added >= count)
			break;
	}
}

// 0x005412B0
void mcPedMgr::Update()
{
	int i;
	FeedRoads->Update();
	AddPeds(4, false);
	for (i = 0; i < NumPeds; i++) {
		if (Peds[i]->Active) {
			Peds[i]->Update();
			RemoveIfFar(Peds[i]);
		}
	}
	if (NumRacePeds) {
		for (i = 0; i < NumRacePeds; i++) {
			if (RacePeds[i]->Active)
				RacePeds[i]->Update();
		}
	}
	if (FeedRoads->IsPassDone())
		FeedRoads->NextPass();
}
