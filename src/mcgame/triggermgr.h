// The names are ours. The code is at 0x005152E0 to 0x00515960, its file is not known.
#ifndef MCGAME_TRIGGERMGR_H
#define MCGAME_TRIGGERMGR_H

#include "atl/array.h"
#include "data/base.h"

class datBaseTokenizer;
class mcTrigger;

// The triggers of a race: places where something happens as soon as a racer gets there, or after some time.
class mcTriggerMgr : public datBase {
public:
	mcTriggerMgr();                                      // 0x005155F0
	virtual ~mcTriggerMgr();                             // 0x00515750

	virtual void Init();                                 // 0x004F7000
	virtual void Shutdown();                             // 0x00515630
	virtual void Reset();                                // 0x00515790
	virtual bool Load(datBaseTokenizer &tokenizer);      // 0x005152E0
	virtual bool LoadTimers(datBaseTokenizer &tokenizer);	// 0x00515310
	virtual void Update();                               // 0x00515910
	virtual void Draw();                                 // 0x005154B0

	void FUN_00515430();                                 // makes room for all triggers in Active
	void FUN_005155c0(int player);                       // when a car is put back on the road
	void OpponentLapDone(int opponent, int lapsLeft);    // 0x00515730
	void SetNumAmbients(int count);                      // 0x00515700, more vehicles that can set off a trigger, a guess

	bool Enabled;                                        // +0x04

private:
	static void DeleteAll(atArray<mcTrigger *> &triggers);	// 0x005153B0
	static void ResetAll(atArray<mcTrigger *> &triggers);	// 0x00515400
	static void SetAllNumAmbients(atArray<mcTrigger *> &triggers, int count);	// 0x00515530
	static void AllOpponentLapDone(int opponent, int lapsLeft, atArray<mcTrigger *> &triggers);	// 0x00515590

	bool UpdateActive();                                 // 0x00515450
	bool IsActive(const mcTrigger *trigger);             // 0x00515560
	bool AddActive(mcTrigger *trigger);                  // 0x00515670
	bool StartTimers();                                  // 0x005156B0
	void TestOpponent(int opponent);                     // 0x005157D0
	void TestPlayer(int player);                         // 0x00515860

	atArray<mcTrigger *> Triggers;                       // +0x08
	atArray<mcTrigger *> Timers;                         // +0x10, triggers that start with the race
	atArray<mcTrigger *> Active;                         // +0x18
	bool SomeDone;                                       // +0x20, a trigger was done in the last frame
};

#endif
