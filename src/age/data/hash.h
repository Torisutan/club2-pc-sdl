#ifndef DATA_HASH_H
#define DATA_HASH_H

#include "core/new.h"

struct HashEntry {
	char *Name;
	void *Data;
	HashEntry *Next;

	HashEntry() {}
	HashEntry(const char *name, void *data, HashEntry *next);
	~HashEntry() { delete[] Name; }
};

// The names of these live in one block, which the table frees.
struct FixedHashEntry : HashEntry {
	FixedHashEntry() {}
	~FixedHashEntry() { Name = 0; }
};

struct HashPosition {
	int Index;
	char *Name;
	void *Data;
};

class HashTable {
public:
	HashTable(int size, bool fixed = false, int stringSize = 32, bool addToList = true, bool noHeapSwitch = false);
	~HashTable();

	void Init(int size) { Fixed = false; InitCommon(size); }	// our name
	void MakePermanent();
	bool GetFirstEntry(HashPosition &position);
	bool GetNextEntry(HashPosition &position);
	void Kill();
	bool Insert(const char *name, void *data);
	bool Delete(const char *name);
	HashEntry &GetEmptySlot(const char *name, void *data, HashEntry *next);
	void *Access(const char *name);
	bool Access(const char *name, const void **data);

	bool FUN_00612470(const void *data);	// deletes the first entry with this data
	int FUN_00612770(const void *data);	// deletes every entry with this data

	static void KillAll();
	static HashTable *FUN_006128e0(int size, bool fixed, int stringSize, bool noHeapSwitch);

private:
	void BeginAllocate() { if (!NoHeapSwitch) EnterStringHeap(); }
	void EndAllocate() { if (!NoHeapSwitch) LeaveStringHeap(); }
	void AddToList();
	int Hash(const char *name);
	int ComputePrime(int size);
	void Recompute(int size);
	HashEntry *GetEntry(int index);
	void InitCommon(int size);
	void InitFixed(int size, int stringSize);

	short StringSize;
	bool Fixed;
	bool NoHeapSwitch;
	FixedHashEntry *FixedEntries;
	int Size;
	int Count;
	HashEntry **Table;
	HashTable *Next;

	static HashTable *First;
};

#endif
