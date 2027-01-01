// The file name and LoadCityTrains are in the exe, the other names are ours.
#include "mcai/trainmanager.h"

#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"


mcTrainManager *TRAINMGR;                                // 0x00699498


// 0x004E9240
void mcTrainManager::Destroy()
{
	delete TRAINMGR;
	TRAINMGR = 0;
	mcTrainTypeManager::Free();
}

// 0x004E9290
void mcTrainManager::Update()
{
	for (int i = 0; i < Trains.GetCount(); i++)
		Trains[i].Update();
}

// 0x004E92C0
void mcTrainManager::Draw()
{
	for (int i = 0; i < Trains.GetCount(); i++)
		Trains[i].DrawDebug();
}

// 0x004E92F0
void mcTrainManager::Free()
{
	Trains.Clear();
	Builder.Shutdown();
}

// 0x004E9340
void mcTrainManager::Reset()
{
	for (int i = 0; i < Trains.GetCount(); i++) {
		Trains[i].Reset();
		Trains[i].Show();
	}
}

// 0x004E94A0
void mcTrainManager::Shutdown()
{
	Free();
}

// 0x004E94B0
mcTrainManager::mcTrainManager()
{
}

// 0x004E94E0
mcTrainManager::~mcTrainManager()
{
	Free();
}

// 0x004E95C0
void mcTrainManager::Create()
{
#line 18
	TRAINMGR = NEW mcTrainManager;
	mcTrainTypeManager::Acquire();
}

// 0x004E97C0
void mcTrainManager::LoadCityTrains(const char *city)
{
	Shutdown();
	Builder.Init(city);
	char folder[256] = "tune/city";
	datAsciiTokenizer tokenizer;
	Stream *stream = ASSETP->Open(folder, city, "Train", false, true);
	if (!stream) {
		Warningf("mcTrainManager::LoadCityTrains:  %s.Train File not found ", city);
		return;
	}
	tokenizer.Init(city, stream);
	tokenizer.MatchIToken("NumTrains");
	int count = tokenizer.GetInt();
	Trains.SetCount(count);
	for (int i = 0; i < count; i++)
		Builder.LoadTrain(&Trains[i], tokenizer);
	stream->Close();
}
