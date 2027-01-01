// The file name is pedmgr.cpp. The names are ours.
#ifndef MCPED_PEDMGR_H
#define MCPED_PEDMGR_H

#include "data/base.h"

struct aiRoad;
class FeedRoadManager;
class Matrix34;
class mcPed;
class mcPedModelManager;
class mcPedModelType;
class mcRaceBase;

class mcPedMgr : public datBase {
public:
	enum { NumPeds = 26, MaxTypes = 4, MaxRaceTypes = 20 };

	mcPedMgr();
	virtual ~mcPedMgr();

	void Load();
	void SetDensity(int count);
	void DeactivateAll();
	void ReleaseRace();
	void SetNumRacePaths(int count);                     // 0x00540A80
	void AddRacePeds(mcRaceBase *race);                  // 0x00541040
	void Update();
	void Reset();
	void StartRace();
	void SkipStart();                                    // when the flythrough is cut short
	void SetPlayer(int index, const Matrix34 &matrix);   // 0x00540A70

	mcPedModelManager *Manager;                          // +0x04
	mcPedModelType *Types[MaxTypes];                     // +0x08, a man and a woman
	mcPed *Peds[NumPeds];                                // +0x18
	int MaxPeds;                                         // +0x80, how many of them can be there at a time
	int Unknown84;                                       // 0
	FeedRoadManager *FeedRoads;                          // +0x88
	int NumRaceTypes;                                    // +0x8C
	int NumRacePeds;                                     // +0x90
	mcPedModelType *RaceTypes[MaxRaceTypes];             // +0x94
	mcPed **RacePeds;                                    // +0xE4, the people of the race
	int NumRacePedsAdded;                                // +0xE8

private:
	void RemoveIfFar(mcPed *ped);
	mcPed *GetFree();
	unsigned short FindEmptiestRail(const aiRoad *road); // 0xffff without one
	bool CanAppear(int rail, const float &part, bool hidden);	// hidden: only where a view allows it
	void AddPeds(int count, bool anywhere);
};

extern mcPedMgr *PEDMGR;

#endif
