// mcTrainBuilder, LoadTrain and LoadTrainTypes are in the messages of the exe. The other names are ours, and so is the name of the file.
#include "mcai/trainbuilder.h"

#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "mcai/railnetwork.h"
#include "mcai/train.h"

#include <string.h>


// 0x004F7B20
bool OpenTokenizer(const char *folder, const char *name, const char *extension, Stream *&stream, datBaseTokenizer &tokenizer)
{
	stream = ASSETP->Open(folder, name, extension, false, true);
	if (!stream)
		return false;
	tokenizer.Init(name, stream);
	return true;
}

// 0x004F7B60
void mcTrainBuilder::LoadProperties(mcTrain *train, datBaseTokenizer &tokenizer)
{
	tokenizer.MatchIToken("Properties");
	tokenizer.MatchIToken("{");
	tokenizer.MatchIToken("Position");
	Vector3 position;
	tokenizer.GetVector(position);
	train->SetPosition(position);
	tokenizer.MatchIToken("Speed");
	train->SetSpeed(tokenizer.GetFloat());
	tokenizer.MatchIToken("}");
}

// If the rails that follow a rail come to a road.
// 0x004F7BE0
bool LeadsToRoad(const aiRail *first, int road)
{
	const aiRail *rail = first;
	do {
		if (rail->Road == road)
			return true;
		rail = GetNextRail(rail);
	} while (rail && rail != first);
	return false;
}

// 0x004F7C20
bool mcTrainBuilder::IsTrackStart(const aiRail *rail)
{
	aiRoad *road = RAILNETWORK->GetRoad(rail->Road);
	aiRailNode *start = RAILNETWORK->GetNode(rail->StartNode);
	if (RAILNETWORK->IsStart(start)) {
		if (road->NumNeighbors != 1 || LeadsToRoad(rail, road->Neighbors[0]))
			return true;
	}
	return false;
}

// 0x004F7D90
void mcTrainBuilder::FreeTrainTypes()
{
	for (int i = 0; i < Types.GetCount(); i++)
		Types[i].Unload();
	Types.Clear();
}

// 0x004F7E00
mcTrainType *mcTrainBuilder::FindTrainType(const char *name)
{
	for (int i = 0; i < Types.GetCount(); i++) {
		if (strcmp(Types[i].ModelName, name) == 0)
			return &Types[i];
	}
	return 0;
}

// 0x004F7E80
mcTrainTrack *mcTrainBuilder::GetTrack(int index)
{
	return &Tracks[index];
}

// 0x004F7F70
void mcTrainBuilder::LoadSegments(mcTrain *train, datBaseTokenizer &tokenizer)
{
	tokenizer.MatchIToken("NumTrainSegments");
	int numSegments = tokenizer.GetInt();
	tokenizer.MatchIToken("TrackNumber");
	train->Init(numSegments, GetTrack(tokenizer.GetInt()));
	for (int i = 0; i < train->GetNumSegments(); i++) {
		char name[128];
		mcTrainSegment *segment = train->GetSegment(i);
		tokenizer.MatchIToken("TrainSegment");
		tokenizer.MatchIToken("{");
		tokenizer.MatchIToken("ModelType");
		tokenizer.GetToken(name, sizeof(name));
		segment->Init(FindTrainType(name));
		if (tokenizer.CheckIToken("Audio")) {
			tokenizer.GetToken(name, sizeof(name));
			segment->SetSound(name);
		}
		if (tokenizer.CheckIToken("ReverseDraw"))
			segment->ReverseDraw = true;
		tokenizer.MatchIToken("}");
	}
}

// 0x004F8170
bool mcTrainBuilder::LoadTrain(mcTrain *train, datBaseTokenizer &tokenizer)
{
	Train = train;
	Displayf("mcTrainBuilder::LoadTrain...");
	tokenizer.MatchIToken("Train");
	tokenizer.MatchIToken("{");
	LoadSegments(train, tokenizer);
	LoadProperties(train, tokenizer);
	tokenizer.MatchIToken("}");
	return true;
}

// 0x004F82C0
bool mcTrainBuilder::LoadTrainTypes(const char *city)
{
	FreeTrainTypes();
	Displayf("mcTrainBuilder::LoadTrainTypes - city '%s'", city);
	char path[256] = "tune/city";
	datAsciiTokenizer tokenizer;
	Stream *stream = 0;
	if (!OpenTokenizer(path, city, "TrainType", stream, tokenizer)) {
		Warningf("mcTrainBuilder:  %s.TrainType File not found ", city);
		return false;
	}
	tokenizer.MatchIToken("NumTrainTypes");
	Types.SetCount(tokenizer.GetInt());
	for (int i = 0; i < Types.GetCount(); i++) {
		char name[128];
		tokenizer.MatchIToken("TrainType");
		tokenizer.MatchIToken("{");
		tokenizer.GetToken(name, sizeof(name));
		Types[i].LoadModels(name);
		tokenizer.MatchIToken("}");
	}
	stream->Close();
	return true;
}

// 0x004F8480
mcTrainBuilder::mcTrainBuilder()
{
	Train = 0;
}

// 0x004F84B0
void mcTrainBuilder::Shutdown()
{
	Tracks.Clear();
	FreeTrainTypes();
}

// 0x004F84D0
bool mcTrainBuilder::FindTracks()
{
	Tracks.Clear();
	aiRail *starts[100];
	int count = 0;
	for (int i = 0; i < RAILNETWORK->NumRoads; i++) {
		aiRoad *road = RAILNETWORK->GetRoad(i);
		if (road->Type == aiRoad::TYPE_RAILROAD && road->NumNeighbors < 2) {
			for (int j = 0; j < road->NumRails; j++) {
				aiRail *rail = RAILNETWORK->GetRail(road->Rails[j]);
				if (IsTrackStart(rail))
					starts[count++] = rail;
			}
		}
	}
	if (count == 0)
		return false;
	Tracks.SetCount(count);
	for (int k = 0; k < Tracks.GetCount(); k++)
		Tracks[k].Init(starts[k]);
	return true;
}

// 0x004F85D0
mcTrainBuilder::~mcTrainBuilder()
{
	Shutdown();
}

// 0x004F8640
bool mcTrainBuilder::Init(const char *city)
{
	FindTracks();
	return LoadTrainTypes(city);
}
