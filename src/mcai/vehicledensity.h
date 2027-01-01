// mcVehicleDensityTable and Normalize are in a message of the exe. The other names are ours, and so is the name of the file.
#ifndef MCAI_VEHICLEDENSITY_H
#define MCAI_VEHICLEDENSITY_H

#include "atl/array.h"

class datBaseTokenizer;

// How often each kind of vehicle is in one part of a city.
class mcVehicleDensityTable {
public:
	void Normalize();                                    // 0x004F5990, makes the sum 1

	atArray<float> Weights;
};

// Which kinds of vehicles a city has, and how often they are in each part of it. From a file.
class aiAmbientTable {
public:
	struct Entry {
		enum { MaxName = 100 };

		Entry() { Count = 0; Name[0] = 0; }

		int Count;                                       // +0x00, how many vehicles
		char Name[MaxName];                              // +0x04
	};

	aiAmbientTable();                                    // 0x004F5D90
	virtual ~aiAmbientTable();                           // 0x004F5DC0

	void Load(const char *city, const char *name);       // 0x004F5F50
	Entry *GetEntry(int type);                           // 0x004F5A70
	int GetCount();                                      // 0x004F5A80
	float GetWeight(int hood, int type);                 // 0x004F5A90
	int Find(const char *name);                          // 0x004F5C30, -1 without one

	void LoadHeader(datBaseTokenizer &tokenizer);
	void LoadEntry(datBaseTokenizer &tokenizer, int index);
	void CountEntries(datBaseTokenizer &tokenizer);
	void SetSize(int numHoods, int numEntries);
	void Normalize();

	atArray<Entry> Entries;                              // +0x04
	atArray<mcVehicleDensityTable> Densities;            // +0x0C, for each part of the city
	int City;                                            // +0x14
	int TimeOfDay;                                       // +0x18
	bool Loaded;                                         // +0x1C
};

#endif
