#include "data/hash.h"
#include "core/new.h"
#include "core/output.h"
#include "data/string.h"
#include <string.h>


bool HashAutoRecompute = true;                           // 0x00679778
HashTable *HashTable::First;                             // 0x008600E8
extern int CurrentHeap;

// #line gives an allocation its original line number, which the exe holds.

inline HashEntry::HashEntry(const char *name, void *data, HashEntry *next)
{
#line 57
	Name = StringDuplicate(name, __FILE__, __LINE__);
	Data = data;
	Next = next;
}

// 0x00611DD0
void HashTable::AddToList()
{
	if (!Next) {
		Next = First;
		First = this;
	}
}

// 0x00611DF0
void HashTable::MakePermanent()
{
	HashTable **link = &First;
	while (*link && *link != this)
		link = &(*link)->Next;
	*link = Next;
	Next = 0;
}

// 0x00611E20
HashEntry &HashTable::GetEmptySlot(const char *name, void *data, HashEntry *next)
{
	for (int i = 0; i < Size; i++)
		if (!FixedEntries[i].Name[-1]) {
			HashEntry *entry = &FixedEntries[i];
			strcpy(entry->Name, name);
			entry->Data = data;
			entry->Next = next;
			FixedEntries[i].Name[-1] = 1;
			return FixedEntries[i];
		}
	Quitf("Couldn't find an empty hash table slot");
	return FixedEntries[0];
}

// 0x00611EA0
int HashTable::Hash(const char *name)
{
	if (!Table) {
		BeginAllocate();
#line 709
		Table = NEW HashEntry *[Size];
		EndAllocate();
		memset(Table, 0, Size * sizeof(HashEntry *));
	}

	unsigned int hash = 0;
	for (const char *s = name; *s; s++) {
		hash = (hash << 4) + *s;
		unsigned int high = hash & 0xF0000000;
		if (high)
			hash ^= high ^ (high >> 24);
	}
	return hash % Size;
}

// 0x00611F40
int HashTable::ComputePrime(int size)
{
	if (size % 2 == 0)
		size++;
	int i;
	do {
		for (i = 3; i <= size >> 1; i += 2) {
			if (size % i == 0) {
				size += 2;
				i = size;
				break;
			}
		}
	} while (i == size);
	return size;
}

// 0x00611F90
HashEntry *HashTable::GetEntry(int index)
{
	HashEntry *entry = 0;
	HashEntry *first = 0;
	int state = 0;
	int slot = -1;
	int count = -1;
	while (index != count) {
		if (slot >= Size)
			return 0;
		switch (state) {
		case 0:
			if (slot >= Size - 1)
				return 0;
			slot++;
			entry = Table[slot];
			if (entry) {
				state = 1;
				first = entry;
				count++;
			}
			break;
		case 1:
			entry = entry->Next;
			if (!entry)
				state = 0;
			else if (entry == first)
				state = 0;
			else
				count++;
			break;
		}
	}
	return entry;
}

// 0x00612010
bool HashTable::GetFirstEntry(HashPosition &position)
{
	if (Table) {
		HashEntry *entry = GetEntry(0);
		if (entry) {
			position.Index = 0;
			position.Name = entry->Name;
			position.Data = entry->Data;
			return true;
		}
	}
	return false;
}

// 0x00612050
bool HashTable::GetNextEntry(HashPosition &position)
{
	int index = position.Index;
	HashEntry *entry = GetEntry(index + 1);
	if (entry) {
		position.Index = index + 1;
		position.Name = entry->Name;
		position.Data = entry->Data;
		return true;
	}
	return false;
}

// 0x00612080
void HashTable::Kill()
{
	if (Table) {
		BeginAllocate();
		if (Fixed) {
			delete[] (FixedEntries[0].Name - 1);
			delete[] FixedEntries;
			FixedEntries = 0;
		} else {
			for (int i = 0; i < Size; i++) {
				HashEntry *entry = Table[i];
				while (entry) {
					HashEntry *dead = entry;
					entry = entry->Next;
					delete dead;
				}
			}
		}
		delete[] Table;
		EndAllocate();
		Table = 0;
		Count = 0;
	}
}

// 0x00612160
void HashTable::KillAll()
{
	for (HashTable *table = First; table; table = table->Next)
		table->Kill();
}

// 0x00612180
bool HashTable::Insert(const char *name, void *data)
{
	int hash = Hash(name);
	HashEntry *first = Table[hash];
	for (HashEntry *entry = first; entry; entry = entry->Next)
		if (!strcmp(entry->Name, name))
			return false;

	if (Fixed) {
		Table[hash] = &GetEmptySlot(name, data, first);
		Count++;
		return true;
	}

	BeginAllocate();
#line 493
	Table[hash] = NEW HashEntry(name, data, Table[hash]);
	EndAllocate();
	Count++;
	if (Count > Size && HashAutoRecompute) {
		int heap = CurrentHeap;
		CurrentHeap = 5;
		Recompute(Size * 4);
		CurrentHeap = heap;
	}
	return true;
}

// 0x006122E0
bool HashTable::Delete(const char *name)
{
	if (!Table)
		return false;

	int hash = Hash(name);
	if (!Table[hash])
		return false;

	HashEntry *entry = Table[hash];
	if (!strcmp(Table[hash]->Name, name)) {
		Table[hash] = Table[hash]->Next;
		if (Fixed) {
			entry->Name[-1] = 0;
		} else {
			BeginAllocate();
			delete entry;
			EndAllocate();
		}
		if (--Count == 0)
			Kill();
		return true;
	}

	while (entry->Next) {
		if (!strcmp(entry->Next->Name, name)) {
			HashEntry *dead = entry->Next;
			entry->Next = entry->Next->Next;
			if (Fixed) {
				dead->Name[-1] = 0;
			} else {
				BeginAllocate();
				delete dead;
				EndAllocate();
			}
			if (--Count == 0)
				Kill();
			return true;
		}
		entry = entry->Next;
	}
	return false;
}

// 0x00612470
bool HashTable::FUN_00612470(const void *data)
{
	HashPosition position;
	for (bool found = GetFirstEntry(position); found; found = GetNextEntry(position))
		if (position.Data == data) {
			Delete(position.Name);
			return true;
		}
	return false;
}

// 0x006124D0
void *HashTable::Access(const char *name)
{
	if (!Table)
		return 0;
	int hash = Hash(name);
	for (HashEntry *entry = Table[hash]; entry; entry = entry->Next)
		if (!strcmp(entry->Name, name))
			return entry->Data;
	return 0;
}

// 0x00612550
bool HashTable::Access(const char *name, const void **data)
{
	int hash = Hash(name);
	for (HashEntry *entry = Table[hash]; entry; entry = entry->Next)
		if (!strcmp(entry->Name, name)) {
			*data = entry->Data;
			return true;
		}
	return false;
}

// 0x006125D0
void HashTable::Recompute(int size)
{
	int oldSize = Size;
	Size = ComputePrime(size);
	HashEntry **oldTable = Table;
	BeginAllocate();
#line 764
	Table = NEW HashEntry *[Size];
	memset(Table, 0, Size * sizeof(HashEntry *));
	if (Fixed)
		Count = 0;
	for (int i = 0; i < oldSize; i++) {
		HashEntry *entry = oldTable[i];
		while (entry) {
			if (!Fixed) {
				int hash = Hash(entry->Name);
				HashEntry *moved = entry;
				entry = entry->Next;
				moved->Next = Table[hash];
				Table[hash] = moved;
			} else {
				Insert(entry->Name, entry->Data);
				HashEntry *dead = entry;
				entry = entry->Next;
				delete dead;
			}
		}
	}
	delete[] oldTable;
	EndAllocate();
}

// 0x006126E0
HashTable::~HashTable()
{
	HashTable **link = &First;
	while (*link && *link != this)
		link = &(*link)->Next;
	if (*link)
		*link = (*link)->Next;
	Kill();
}

// 0x00612710
void HashTable::InitCommon(int size)
{
	Kill();
	Size = ComputePrime(size < 100 ? 100 : size);
	Count = 0;
	BeginAllocate();
	delete[] Table;
	EndAllocate();
	Table = 0;
}

// 0x00612770
int HashTable::FUN_00612770(const void *data)
{
	int count = 0;
	bool found;
	do {
		HashPosition position;
		found = false;
		for (bool more = GetFirstEntry(position); more; more = GetNextEntry(position))
			if (position.Data == data) {
				Delete(position.Name);
				count++;
				found = true;
				break;
			}
	} while (found);
	return count;
}

// 0x006127C0
void HashTable::InitFixed(int size, int stringSize)
{
	InitCommon(size);
	Fixed = true;
	StringSize = stringSize;
	BeginAllocate();
#line 249
	FixedEntries = NEW FixedHashEntry[Size];
	EndAllocate();
	char *names = NEW char[(StringSize + 1) * Size];
	for (int i = 0; i < Size; i++) {
		HashEntry &entry = FixedEntries[i];
		entry.Name = names + (StringSize + 1) * i + 1;
		entry.Name[-1] = 0;
	}
}

// 0x00612880
HashTable::HashTable(int size, bool fixed, int stringSize, bool addToList, bool noHeapSwitch)
{
	NoHeapSwitch = noHeapSwitch;
	Table = 0;
	if (fixed) {
		InitFixed(size, stringSize);
	} else {
		Fixed = false;
		InitCommon(size);
	}
	Next = 0;
	if (addToList)
		AddToList();
}

// 0x006128E0
HashTable *HashTable::FUN_006128e0(int size, bool fixed, int stringSize, bool noHeapSwitch)
{
	if (!noHeapSwitch)
		EnterStringHeap();
#line 185
	HashTable *table = NEW HashTable(size, fixed, stringSize, false, noHeapSwitch);
	if (!noHeapSwitch)
		LeaveStringHeap();
	return table;
}
