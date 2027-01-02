// The file name is in the exe, the class name follows it. The other names are ours.
#include "mcai/feedroadmanager.h"

#include <float.h>

#include "data/random.h"
#include "mcai/railnetwork.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"


// 0x005012E0
bool FeedRoadManager::IsPassDone()
{
	return Current >= RAILNETWORK->NumRoads;
}

// 0x00501300
aiFeedView *FeedRoadManager::GetView(int index)
{
	return &Views[index];
}

// 0x00501310
void FeedRoadManager::SetPlayer(int index, const Matrix34 &matrix, float speed)
{
	Views[index].Set(matrix, speed);
}

// 0x00501330
void FeedRoadManager::SetPlayer(int index, const Matrix34 &matrix)
{
	Views[index].Set(matrix);
}

// 0x00501350
bool FeedRoadManager::CanUse(const aiRoad *road)
{
	if (Kind == TRAFFIC)
		return road->HasRoom() && (road->Type == aiRoad::TYPE_ROAD || road->Type == aiRoad::TYPE_FREEWAY);
	return true;
}

// 0x00501400
int FeedRoadManager::GetRandomRoad(int list)
{
	int index = (int)(Random.frand() * Roads[list].GetCount());
	int count = Roads[list].GetCount();
	if (index >= count)
		index = count - 1;
	return Roads[list][index];
}

// 0x00501470
int FeedRoadManager::GetRoad()
{
	if (Random.frand() < 0.7f && Roads[0].GetCount())
		return GetRandomRoad(0);
	for (int i = 0; i < NumLists; i++) {
		if (Roads[i].GetCount())
			return GetRandomRoad(i);
	}
	return -1;
}

// 0x005014E0
bool FeedRoadManager::HasRoads()
{
	// The original asks for a list of each player. There is only one, and behind it MaxTested looks like a second that is never empty.
	return NumPlayers > 1 || (NumPlayers == 1 && Roads[0].GetCount());
}

// 0x00501510
void FeedRoadManager::Test(const aiRoad *road, bool &isVisible, bool &, bool &, bool &isTested)
{
	isTested = false;
	for (int i = 0; i < NumPlayers; i++) {
		if (Kind == PEDS && CurrentRace.Unknown159 && i != CurrentRace.Unknown15C)
			continue;
		if (((NumTested < MaxTested || OnFreeway[i]) && road->Type == aiRoad::TYPE_FREEWAY) ||
			(road->Type != aiRoad::TYPE_FREEWAY && !OnFreeway[i])) {
			isTested = true;
			if (Views[i].CanFeed(road))
				isVisible = true;
		}
	}
}

// 0x005015A0
void FeedRoadManager::Clear(int list)
{
	Roads[list].SetCount(0);
}

// 0x005015D0
void FeedRoadManager::FindFreeways()
{
	if (RAILNETWORK->Router->FirstRoads.GetCount() == 0)
		return;
	for (int i = 0; i < NumPlayers; i++) {
		if (PLAYERMGR->IsValid(i)) {
			mcPlayer *player = GetPlayer(i);
			unsigned short road = RAILNETWORK->GetRouter()->FindRoad(player->GetMatrix().d, 0, 0, FLT_MAX);
			if (road != 0xffff)
				OnFreeway[i] = RAILNETWORK->GetRoad(road)->Type == aiRoad::TYPE_FREEWAY;
		}
	}
}

// 0x00501660
FeedRoadManager::~FeedRoadManager()
{
	delete[] Views;
	Views = 0;
}

// 0x00501690
void FeedRoadManager::Add(int list, int road)
{
	Roads[list].Append(road);
}

// 0x005016D0
void FeedRoadManager::Clear()
{
	for (int i = 0; i < NumLists; i++)
		Clear(i);
}

// 0x005016E0
void FeedRoadManager::FindAll()
{
	Clear();
	for (int i = 0; i < RAILNETWORK->NumRoads; i++) {
		const aiRoad *road = RAILNETWORK->GetRoad(i);
		if (road->Type != aiRoad::TYPE_ROAD && road->Type != aiRoad::TYPE_FREEWAY)
			continue;
		for (int j = 0; j < NumPlayers; j++) {
			if (!Views[j].IsOutside(aiFeedView::ZONE_NEAR, road->Center, road->GetRadius())) {
				Add(0, i);
				break;
			}
		}
	}
}

// 0x005017A0
void FeedRoadManager::NextPass()
{
	Current = 0;
	Pass++;
	Clear();
}

// 0x005017C0
void FeedRoadManager::Reset()
{
	Current = 0;
	Pass = 0;
	Clear();
}

// 0x005017D0
void FeedRoadManager::FindNext()
{
	FindFreeways();
	int numRoads = RAILNETWORK->NumRoads;
	int numVisible = 0;
	if (Current >= numRoads && !HasRoads())
		Current = 0;
	while (Current < numRoads && numVisible < MaxVisible) {
		const aiRoad *road = RAILNETWORK->GetRoad(Current);
		if (CanUse(road)) {
			bool isVisible = false;
			bool unknown1 = false;
			bool unknown2 = false;
			bool isTested = false;
			Test(road, isVisible, unknown1, unknown2, isTested);
			if (isTested)
				numVisible++;
			if (isVisible)
				Add(0, Current);
		}
		Current++;
	}
}

// 0x005018A0
FeedRoadManager::FeedRoadManager(int kind) : Unknown10(0)
{
	Kind = kind;
	NumPlayers = 0;
	Views = NEW aiFeedView[MaxPlayers];
	Reset();
	for (int i = 0; i < NumLists; i++)
		Roads[i].Resize(100);
	NumTested = 0;
	Current = 0;
	Pass = 0;
	MaxTested = 12;
	Unknown10 = 8;
	MaxVisible = 14;
}

