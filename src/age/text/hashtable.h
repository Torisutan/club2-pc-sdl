// Names: age/text/hashtable.h in mc2hook (MIT). Kill, Access and the parameter names are ours.
#ifndef TEXT_HASHTABLE_H
#define TEXT_HASHTABLE_H

struct txtStringData;

struct txtHashEntry {
	txtHashEntry(unsigned int hash, txtStringData *data, txtHashEntry *next);

	unsigned int Hash;
	txtStringData *Data;
	txtHashEntry *Next;
};

// Finds strings by the hash of their identifier. It does not own them.
class txtHashTable {
public:
	txtHashTable(int size);
	~txtHashTable();

	void Kill();
	void DeleteStrings();                // our name, in stringtable.c
	bool Insert(unsigned int hash, txtStringData *data);
	txtStringData *Access(unsigned int hash);

private:
	int ComputePrime(int size);

	int Size;
	txtHashEntry **Entries;
	int Count;
};

#endif
