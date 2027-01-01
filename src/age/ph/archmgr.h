#ifndef PH_ARCHMGR_H
#define PH_ARCHMGR_H

#include "data/base.h"
#include "ph/archetype.h"
#include "ph/bound.h"

class HashTable;
class datBaseTokenizer;

// GetArchetype and Shutdown are known names, the others are ours.
// Keeps every archetype under its name, so that a file is loaded only once.
class phArchetypeMgr : public datBase {
public:
	phArchetypeMgr(int size);
	~phArchetypeMgr();

	static phArchetypeMgr *CreateInstance(int size);
	static phArchetypeMgr *GetInstance() { return Instance ? Instance : CreateInstance(400); }
	static bool Exists() { return Instance != 0; }
	static void DeleteInstance() { delete Instance; Instance = 0; }

	void Init(int size);
	void Shutdown();
	void RemoveUnused(bool removeDefault);
	void Prune();

	phArchetype *Find(const char *name) const;
	phArchetype *Add(phArchetype *archetype, const char *name);
	phArchetype *AddUnique(phArchetype *archetype, const char *name);
	phArchetype *CreateArchetype(phBound *bound, const char *name, bool computeMass, int type, float density);

	// Reads the bound from the tokenizer if there is one, or from the file with this name.
	phArchetype *GetArchetype(const char *name, bool computeMass, datBaseTokenizer *tokenizer, int type);

private:
	struct Entry {
		char *Name;
		phArchetype *Archetype;
	};

	int FindEmpty() const;
	Entry *AddEntry(const char *name);
	void ComputeMass(const char *name, phArchetype *archetype, phBound *bound, float density, bool computeMass, int type);

	Entry *Entries;                      // +0x04
	HashTable *Table;                    // +0x08
	int Size;                            // +0x0C
	phArchetype Default;                 // +0x10, stands for files that are missing

	static phArchetypeMgr *Instance;
};

#endif
