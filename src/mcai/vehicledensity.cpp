// InitializeTokenizer and mcVehicleDensityTable::Normalize are in the messages of the exe. The other names are ours, and so is the
// name of the file.
#include "mcai/vehicledensity.h"

#include <string.h>

#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"


// 0x004F5810
bool InitializeTokenizer(datBaseTokenizer &tokenizer, const char *city, const char *name)
{
	char path[256];
	char file[256];
	formatf(path, sizeof(path), "tune/traffic/%s", city);
	formatf(file, sizeof(file), "%s_%s", city, name);
	Stream *stream = ASSETP->Open(path, file, "density", false, true);
	if (!stream) {
		Warningf("InitializeTokenizer - race file not found '%s', '%s'", city, file);
		return false;
	}
	tokenizer.Init(file, stream);
	return true;
}

// 0x004F58C0
void aiAmbientTable::LoadHeader(datBaseTokenizer &tokenizer)
{
	char city[128];
	tokenizer.MatchIToken("City");
	tokenizer.GetToken(city, sizeof(city));
	City = mcConfig::LookupCity(city);

	char time[128];
	tokenizer.MatchIToken("Time");
	tokenizer.GetToken(time, sizeof(time));
	TimeOfDay = mcConfig::LookupTOD(time);

	tokenizer.MatchIToken("Pool_Size");
	for (int i = 0; i < CityData[City].NumHoods; i++)
		tokenizer.MatchIToken(CityData[City].HoodNames[i]);
}

// 0x004F5990
void mcVehicleDensityTable::Normalize()
{
	int count = Weights.GetCount();
	float sum = 0.0f;
	for (int i = 0; i < count; i++)
		sum += Weights[i];
	if (sum > 0.0f) {
		float scale = 1.0f / sum;
		for (int i = 0; i < count; i++)
			Weights[i] *= scale;
	} else {
		Warningf("mcVehicleDensityTable::Normalize() the sum is zero");
	}
}

// 0x004F5A70
aiAmbientTable::Entry *aiAmbientTable::GetEntry(int type)
{
	return &Entries[type];
}

// 0x004F5A80
int aiAmbientTable::GetCount()
{
	return Entries.GetCount();
}

// 0x004F5A90
float aiAmbientTable::GetWeight(int hood, int type)
{
	if (Loaded)
		return Densities[hood].Weights[type];
	return 1.0f;
}

// 0x004F5AC0
void aiAmbientTable::LoadEntry(datBaseTokenizer &tokenizer, int index)
{
	tokenizer.GetToken(Entries[index].Name, Entry::MaxName);
	Entries[index].Count = tokenizer.GetInt();
	for (int i = 0; i < CityData[City].NumHoods; i++)
		Densities[i].Weights[index] = tokenizer.GetFloat();
}

// 0x004F5B50
void aiAmbientTable::Normalize()
{
	int count = Densities.GetCount();
	for (int i = 0; i < count; i++)
		Densities[i].Normalize();
}

// 0x004F5C30
int aiAmbientTable::Find(const char *name)
{
	int count = GetCount();
	for (int i = 0; i < count; i++) {
		if (strcmp(name, Entries[i].Name) == 0)
			return i;
	}
	return -1;
}

// 0x004F5D90
aiAmbientTable::aiAmbientTable()
{
	Loaded = false;
}

// 0x004F5DC0
aiAmbientTable::~aiAmbientTable()
{
}

// 0x004F5E10
void aiAmbientTable::SetSize(int numHoods, int numEntries)
{
	Densities.Clear();
	Densities.SetCount(numHoods);
	for (int i = 0; i < CityData[City].NumHoods; i++)
		Densities[i].Weights.SetCount(numEntries);
	Entries.Clear();
	Entries.SetCount(numEntries);
	Loaded = true;
}

// 0x004F5EC0
void aiAmbientTable::CountEntries(datBaseTokenizer &tokenizer)
{
	LoadHeader(tokenizer);
	int count = 0;
	char line[500];
	while (tokenizer.GetLine(line, sizeof(line)) > 0)
		count++;
	SetSize(CityData[City].NumHoods, count - 1);         // the first line is the end of the header
}

// 0x004F5F50
void aiAmbientTable::Load(const char *city, const char *name)
{
	Loaded = false;
	datAsciiTokenizer tokenizer;
	if (InitializeTokenizer(tokenizer, city, name)) {
		CountEntries(tokenizer);
		tokenizer.GetStream()->Close();
		if (InitializeTokenizer(tokenizer, city, name)) {
			LoadHeader(tokenizer);
			int count = GetCount();
			for (int i = 0; i < count; i++)
				LoadEntry(tokenizer, i);
			tokenizer.GetStream()->Close();
			Normalize();
		}
	}
}
