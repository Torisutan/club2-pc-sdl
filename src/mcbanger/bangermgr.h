// The file name is bangermgr.cpp. mcBangerManager and Update are in the community list, FindBangerType is in mc2hook
// (mcbanger/bangermgr.h, MIT); the other names are ours.
#ifndef MCBANGER_BANGERMGR_H
#define MCBANGER_BANGERMGR_H

#include "atl/array.h"
#include "mcbanger/banger.h"

// The things in a city that a car can knock over.
class mcBangerManager : public datBase {
public:
	mcBangerManager();
	virtual ~mcBangerManager();

	static mcBangerManager *Create();
	static void Destroy();
	static mcBangerManager *Get();

	void Load();
	void Unload();
	void Update();
	void FUN_00478270();                                 // puts back a part of the broken ones that no player sees
	void Reset();
	void InitLights();
	void RemoveRaceBangers();
	void SetNumRaceBangers(int count);
	mcRaceBanger *AddRaceBanger(int index, const Matrix34 &matrix, const char *type);
	mcBangerType *FindBangerType(const char *name);
	mcRaceBanger &GetRaceBanger(int index) { return RaceBangers[index]; }	// our name

	int NumTypes;                                        // +0x04, in the file of the city
	atArray<mcBangerType *> Types;                       // +0x08
	int NumBangers;                                      // +0x10
	mcBanger *Bangers;                                   // +0x14
	int NumFixed;                                        // +0x18
	mcBangerFixed *Fixed;                                // +0x1C
	int NumGfx;                                          // +0x20
	mcBangerGfx *Gfx;                                    // +0x24
	int NumRaceBangers;                                  // +0x28
	mcRaceBanger *RaceBangers;                           // +0x2C
	int NextToCheck;                                     // +0x30, for FUN_00478270
	float UpdateDistance2;                               // +0x34
	float BreakDistance2;                                // +0x38, farther away a banger just disappears

private:
	static mcBangerManager *Instance;                    // 0x006968B0
};

// How many objects a city has, from its prop file.
void FUN_004785d0(const char *city, int &statics, int &fixed, int &gfx);

#endif
