// The file name is in the exe, next to its allocations.
#include "text/hashtable.h"
#include "core/new.h"
#include "core/output.h"


// #line gives an allocation its original line number, which the exe holds.

// 0x005E2760
txtHashEntry::txtHashEntry(unsigned int hash, txtStringData *data, txtHashEntry *next)
{
	Hash = hash;
	Data = data;
	Next = next;
}

// 0x005E2780
void txtHashTable::Kill()
{
	for (int i = 0; i < Size; i++)
		while (Entries[i]) {
			txtHashEntry *next = Entries[i]->Next;
			delete Entries[i];
			Entries[i] = next;
		}
}

// 0x005E27C0
bool txtHashTable::Insert(unsigned int hash, txtStringData *data)
{
	int index = hash % Size;
	for (txtHashEntry *entry = Entries[index]; entry; entry = entry->Next)
		if (entry->Hash == hash)
			return false;

#line 74
	txtHashEntry *added = NEW txtHashEntry(hash, data, Entries[hash % Size]);
	added->Next = Entries[index];
	Entries[index] = added;
	Count++;
	return true;
}

// 0x005E2850
txtStringData *txtHashTable::Access(unsigned int hash)
{
	int index = hash % Size;
	for (txtHashEntry *entry = Entries[index]; entry; entry = entry->Next)
		if (entry->Hash == hash)
			return entry->Data;
	return 0;
}

// 0x005E2880
txtHashTable::txtHashTable(int size)
{
	Size = ComputePrime(size);
#line 20
	Entries = NEW txtHashEntry *[Size];
	for (int i = 0; i < Size; i++)
		Entries[i] = 0;
	Count = 0;
}

// 0x005E28D0
txtHashTable::~txtHashTable()
{
	int count = 0;
	for (int i = 0; i < Size; i++)
		for (txtHashEntry *entry = Entries[i]; entry; entry = entry->Next)
			count++;
	if (count) {
		Warningf("txtHashTable::~txtHashTable() - %d items still remaining", count);
		Kill();
	}
	delete[] Entries;
}

// The same as HashTable::ComputePrime, so LINK merged the two.
// 0x00611F40
int txtHashTable::ComputePrime(int size)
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
