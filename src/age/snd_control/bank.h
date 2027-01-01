// sndBank and sndBankMgr with RemoveUser and DebugCheckForBankHoles are names from the exe's messages, the other names are ours.
#ifndef SND_CONTROL_BANK_H
#define SND_CONTROL_BANK_H

#include "data/base.h"
#include "atl/map.h"
#include "atl/string.h"

class sndSound;

// A set of sounds. A bank of samples is in the driver's memory while it has users.
class sndBank : public datBase {
public:
	enum EnumType { Samples, Sequences, Streams };	// only samples need a bank in the driver

	sndBank(const char *name);
	~sndBank();

	bool Load(const char *name, int type, bool delayed, bool permanent);
	bool AddUser(bool);
	void RemoveUser();
	bool IsLoaded();
	bool IsLoading();

	void AddStream(const char *name, bool looped);
	void AddSequence(const char *name, const char *bankName, int);
	sndSound *Find(const char *name);
	const char *GetName() { return Name; }
	int GetSlot() const { return Slot; }
	int GetUserCount() const { return UserCount; }

private:
	friend class sndBankMgr;

	atMap<atString, sndSound *> Sounds;  // +0x04
	int UserCount;                       // +0x0C
	int RefCount;                        // +0x10
	bool Permanent;                      // +0x14, stays in the last slot
	int Slot;                            // +0x18, in the driver, or -1
	int ProgramCount;                    // +0x1C
	int Type;                            // +0x20
	atString Name;                       // +0x24
};

// The loaded banks, by name. A bank stays as long as it is in use.
class sndBankMgr : public datBase {
public:
	sndBankMgr();
	~sndBankMgr();

	static sndBankMgr *Create(const char *path);
	static void Destroy();

	sndBank *Load(const char *name, int type, bool delayed, bool permanent);
	sndBank *Add(const char *name, int type);
	void Unload(const char *name);
	sndBank *Find(const char *name);
	sndSound *FindSound(const char *name);
	void DebugCheckForBankHoles();
	void Reserve(int count);             // makes room for this many banks

	enum { SlotCount = 64 };

	void UseSlot(int slot);
	void FreeSlot(int slot);
	int FindSlot();

	static char *Path;

private:
	sndBank *Create(const char *name, int type);

	unsigned __int64 UsedSlots;          // +0x08, one bit for each. The last is for a permanent bank
	int BankCount;                       // +0x10
	atMap<atString, sndBank *> Banks;    // +0x14
};

extern sndBankMgr *BANKMGR;

void ReplaceSpaces(char *name);

#endif
