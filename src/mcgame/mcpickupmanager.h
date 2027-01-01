// The file name is mcPickUpManager.cpp. The names are ours.
#ifndef MCGAME_MCPICKUPMANAGER_H
#define MCGAME_MCPICKUPMANAGER_H

#include "atl/array.h"
#include "data/base.h"
#include "mcgame/mcpickup.h"

class datBaseTokenizer;
struct mcCheckpoint;

// The powerups that lie on the streets in a race.
class mcPickUpManager : public datBase {
public:
	mcPickUpManager();                                   // 0x00528360
	virtual ~mcPickUpManager();                          // 0x00528380

	virtual void Init() {}                               // 0x004F7000
	virtual void Shutdown();                             // 0x00528100
	virtual void Reset();                                // 0x00528140
	virtual void Update();                               // 0x00528880
	virtual void Draw(int player);                       // 0x00527F50
	virtual bool Load(datBaseTokenizer &tokenizer, bool swap, bool boost);	// 0x005283D0
	// Puts some near the checkpoints.
	virtual void Virtual1C(int numCheckpoints, mcCheckpoint *checkpoints, bool boost);	// 0x00528400

	int GetCount() const { return PickUps.GetCount(); }
	mcPickUp *GetPickUp(int index);                      // 0x005282B0
	void PickUp(mcRacer *racer, int index, bool putBack, int seed);	// 0x005282F0

private:
	void InitCells(bool swap, bool boost);               // 0x00528170
	bool UpdateAll();                                    // 0x005282C0
	bool Test(int player, mcRacer *racer, mcPickUp *pickup);	// 0x00528430, player: -1 for an opponent
	void TestOpponent(int opponent);                     // 0x00528510
	void TestPlayer(int player);                         // 0x005286E0

	atArray<mcPickUp> PickUps;                           // +0x04
	mcPickUp **Cells;                                    // +0x0C, the first one of each cell, twice as large as those of the level
	int NumCells;                                        // +0x10
	int CellsX;                                          // +0x14
};

#endif
