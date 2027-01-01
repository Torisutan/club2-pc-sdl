// The file name, LoadRailNetworkOverrides, LoadOverridenRoad and the names of the three tests are from texts in the exe; the other
// names are ours.
#include "mcai/railnetwork.h"

#include <float.h>

#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/timemgr.h"
#include "data/tokenizer.h"
#include "mcai/feedroadmanager.h"
#include "mcai/railneighbors.h"
#include "mcai/trafficcontrol.h"
#include "mcgame/mcdata.h"
#include <math.h>
#include <string.h>
#include "core/new.h"
#include "data/tagfile.h"
#include "mcai/trafficlight.h"


// Writes what is wrong with the rails to the log. It has no members.
class aiRailNetworkTest {
public:
	bool Test();

private:
	void OutletTest();
	void BypassedIntersectionTest();
	void PedOnlyRoadNeighborTest();
};

// 0x004FBAC0
void aiRailNetwork::SetNumPlayers(int count)
{
	FeedRoads->NumPlayers = count;
}

// 0x004FBAD0
void aiRailNetwork::Update()
{
	for (int i = 0; i < NumTrafficControls; i++)
		TrafficControls[i].Update(datTimeManager::GetSeconds());
	Unknown64++;
	bool even = !(Unknown64 & 1);
	if (even)
		FeedRoads->Update();
}

// 0x004FBB20
void aiRailNetwork::SetPlayer(int index, const Matrix34 &matrix, float speed)
{
	FeedRoads->SetPlayer(index, matrix, speed);
}

// 0x004FBB50
int aiRailNetwork::FindRoadAt(const Vector3 &position)
{
	Vector2 place(position.x, position.z);
	float nearestDistance = FLT_MAX;
	int nearest = -1;
	int count = RAILNETWORK->NumRoads;
	for (int i = 0; i < count; i++) {
		const aiRoad *road = RAILNETWORK->GetRoad(i);
		float distance = road->Center.Dist(place);
		if (distance < road->GetRadius() && distance < nearestDistance) {
			nearestDistance = distance;
			nearest = i;
		}
	}
	return nearest;
}

// 0x004FBBE0
int aiRailNetwork::FindNearestRoad(const Vector3 &position)
{
	Vector2 place(position.x, position.z);
	float nearestDistance = FLT_MAX;
	int nearest = -1;
	int count = RAILNETWORK->NumRoads;
	for (int i = 0; i < count; i++) {
		float distance = RAILNETWORK->GetRoad(i)->Center.Dist(place);
		if (distance < nearestDistance) {
			nearestDistance = distance;
			nearest = i;
		}
	}
	return nearest;
}


// 0x004FBC70
void aiRailNetwork::MarkCurves()
{
	for (int i = 0; i < NumRails; i++) {
		aiRail *rail = &Rails[i];
		Vector3 start = RAILNETWORK->GetNode(rail->StartNode)->Direction;
		Vector3 end = RAILNETWORK->GetNode(rail->EndNode)->Direction;
		if (acosf(end.Dot(start)) > PI / 32.0f)
			rail->Flags |= aiRail::FLAG_CURVE;
		else
			rail->Flags &= ~aiRail::FLAG_CURVE;
	}
}

// 0x004FBD30
void aiRailNetwork::FindNeighbors()
{
	aiRailNeighbors neighbors;
	neighbors.Find();
}

// 0x004FBD50
void aiRailNetwork::MarkRoadsWithPeds()
{
	for (int i = 0; i < NumRails; i++) {
		const aiRail *rail = &Rails[i];
		if (rail->Flags & aiRail::FLAG_4) {
			aiRoad *road = GetRoad(rail->Road);
			if (!(road->Flags & aiRoad::FLAG_PEDS))
				road->Flags = aiRoad::FLAG_PEDS;
		}
	}
}

// 0x004FBDA0
bool aiRailNetwork::IsStart(const aiRailNode *node)
{
	if (!node->NumRails)
		return false;
	const aiRail *rail = &Rails[node->FirstRail];
	if (rail->Flags & aiRail::FLAG_SIDEWALK)
		return false;
	const aiRoad *road = GetRoad(rail->Road);
	for (int i = 0, count = road->NumRails; i < count; i++) {
		if (node == GetNode(Rails[road->Rails[i]].EndNode))
			return false;
	}
	return true;
}

// 0x004FBE20
void aiRailNetworkTest::OutletTest()
{
	int numRails = RAILNETWORK->NumRails;
	for (unsigned short i = 0; i < numRails; i++) {
		const aiRail *rail = RAILNETWORK->GetRail(i);
		unsigned short count = 0;
		const aiRail *outlets = RAILNETWORK->GetRails(rail->EndNode, count);
		for (int j = 0; j < count; j++) {
			const aiRail *outlet = &outlets[j];
			if (outlet->Flags & aiRail::FLAG_SIDEWALK)
				continue;
			if (outlet->StartNode != rail->EndNode)
				Displayf("Road %d,  rail %d nRail has illegal outlet rail %d nRailOut", rail->Road, i, j);
			if (outlet == rail)
				Displayf("Road %d, rail %d(%p) nRail has ITSELF as an outlet rail %p", rail->Road, i, rail, outlet);
			if (outlet->EndNode == rail->StartNode)
				Displayf("Road %d, rail %d nRail has a Duplicate as an outlet rail %d ", rail->Road, i, j);
		}
	}
}

// 0x004FBF00
void aiRailNetworkTest::BypassedIntersectionTest()
{
	for (int i = 0; i < RAILNETWORK->NumRoads; i++) {
		const aiRoad *road = RAILNETWORK->GetRoad(i);
		if (road->Type != aiRoad::TYPE_INTERSECTION)
			continue;
		for (int j = 0; j < road->NumNeighbors; j++) {
			int from = road->Neighbors[j];
			const aiRoad *fromRoad = RAILNETWORK->GetRoad(from);
			for (int k = 0; k < road->NumNeighbors; k++) {
				int to = road->Neighbors[k];
				const aiRoad *toRoad = RAILNETWORK->GetRoad(to);
				if (RAILNETWORK->IsNeighbor(fromRoad, toRoad)) {
					Errorf("BypassedIntersectionTest - failed, (%d -> %d) bypasses %d (%s)", from, to, i, road->Name);
					Errorf("  (%s) is at (%f,%f)", road->Name, road->Center.x, road->Center.y);
				}
			}
		}
	}
}

// 0x004FC010
void aiRailNetworkTest::PedOnlyRoadNeighborTest()
{
	for (int i = 0; i < RAILNETWORK->NumRoads; i++) {
		const aiRoad *road = RAILNETWORK->GetRoad(i);
		bool isPedOnly = road->IsPedOnly();
		for (int j = 0; j < road->NumNeighbors; j++) {
			int index = road->Neighbors[j];
			const aiRoad *neighbor = RAILNETWORK->GetRoad(index);
			bool isNeighborPedOnly = neighbor->IsPedOnly();
			if (isPedOnly && !isNeighborPedOnly || !isPedOnly && isNeighborPedOnly)
				Errorf("PedOnlyRoadNeighborTest - failed, (%d (%s) -> %d (%s))", i, road->Name, index, neighbor->Name);
		}
	}
}

// 0x004FC130
bool aiRailNetwork::LoadOverridenRoad(datBaseTokenizer &tokenizer)
{
	Vector3 center;
	Vector3 direction(1.0f, 0.0f, 0.0f);
	float leftRadius, rightRadius;
	int index;
	if (tokenizer.CheckIToken("Ellipse")) {
		index = tokenizer.GetInt();
		tokenizer.GetVector(center);
		tokenizer.GetVector(direction);
		leftRadius = tokenizer.GetFloat();
		rightRadius = tokenizer.GetFloat();
	} else {
		index = tokenizer.GetInt();
		tokenizer.GetVector(center);
		rightRadius = leftRadius = tokenizer.GetFloat();
	}
	int road = FindRoadAt(center);
	if (road != index) {
		if (road != -1)
			Warningf("%d road has changed to %d ", index, road);
		else
			Warningf("%d road not found in LoadOverridenRoad", index);
	}
	if (road != -1) {
		GetRoad(road)->SetEllipse(center, direction, leftRadius, rightRadius);
		return true;
	}
	Warningf("%d road is no longer valid", index);
	return false;
}

// 0x004FC2B0
void aiRailNetwork::LoadTrafficControls()
{
	char folder[128];
	formatf(folder, sizeof(folder), "tune/race/%s", CityNames[CurrentRace.City]);
	Stream *stream = ASSETP->Open(folder, CurrentRace.RaceName, "tlc", false, true);
	if (stream) {
		datAsciiTokenizer tokenizer;
		tokenizer.Init(CurrentRace.RaceName, stream);
		int count = tokenizer.MatchInt("numTrafficControls");
		for (int i = 0; i < count; i++) {
			tokenizer.GetDelimiter("{");
			aiTrafficControl *control = GetTrafficControl(tokenizer.MatchInt("trafficControlID"));
			control->CrossTraffic = tokenizer.MatchInt("crossTrafficEnabled");
			control->GreenPeriod = tokenizer.MatchFloat("greenPeriod");
			control->ForcedGreenLight = tokenizer.MatchInt("forcedGreenLightID");
			control->ForceGreenTimer = tokenizer.MatchFloat("forceGreenTimer");
			tokenizer.GetDelimiter("}");
		}
		stream->Close();
	}
}

// 0x004FC3E0
bool aiRailNetworkTest::Test()
{
	Displayf("Starting Rail Validity Test");
	bool valid = true;
	int numRails = RAILNETWORK->NumRails;
	for (unsigned short i = 0; i < numRails; i++) {
		const aiRail *rail = RAILNETWORK->GetRail(i);
		const aiRoad *road = RAILNETWORK->GetRoad(rail->Road);
		if (!road->HasRail(rail))
			valid = false;
	}
	if (valid)
		Displayf("All Rails are Valid");
	OutletTest();
	BypassedIntersectionTest();
	PedOnlyRoadNeighborTest();
	Displayf("End Rail Validity Test");
	return valid;
}

// 0x004FC480
bool aiRailNetwork::LoadRailNetworkOverrides(const char *city)
{
	char folder[] = "tune/race";
	Stream *stream = ASSETP->Open(folder, city, "override", false, true);
	if (!stream) {
		Warningf("aiRailNetwork::LoadRailNetworkOverrides - Override file not found '%s'", city);
		return false;
	}
	datAsciiTokenizer tokenizer;
	tokenizer.Init(city, stream);
	tokenizer.MatchIToken("NumIntersectionRoad");
	int count = tokenizer.GetInt();
	if (count > 0) {
		tokenizer.MatchIToken("IntersectionRoad");
		tokenizer.MatchIToken("{");
		for (int i = 0; i < count; i++)
			LoadOverridenRoad(tokenizer);
		tokenizer.MatchIToken("}");
	}
	stream->Close();
	return true;
}

// 0x004FC580
void aiRailNetwork::SetRoadControls()
{
	RoadControls.SetCount(NumRoads);
	for (int i = 0; i < RoadControls.GetCount(); i++)
		RoadControls[i] = 0xff;
	for (short control = 0; control < NumTrafficControls; control++) {
		const aiTrafficControl *trafficControl = GetTrafficControl(control);
		RoadControls[trafficControl->Intersection] = control;
	}
}

// 0x004FC5F0
void aiRailNetwork::Test()
{
	aiRailNetworkTest test;
	test.Test();
}


// 0x004FC600
bool aiRailNetwork::LoadNetwork(const char *city, bool lights)
{
	datTagFile file;
	if (strstr(city, ".aib")) {
		if (!file.Open(city))
			return false;
	} else {
		char folder[256];
		formatf(folder, sizeof(folder), "city/%s", city);
		if (!file.Open(folder, city, "aib"))
			return false;
	}

	enum {
		TAG_COUNTS = 0x4100,
		TAG_NODES,
		TAG_OLD_RAILS,
		TAG_ROAD,
		TAG_TRAFFIC_LIGHT,
		TAG_TRAFFIC_CONTROL,
		TAG_ROUTER,
		TAG_ROAD_2,
		TAG_HEADER,
		TAG_RAILS,
		TAG_TRAFFIC_LIGHT_2
	};
	int i;
	unsigned short tag;
	int size;
	bool hasCounts = false;
	short road = 0;
	short light = 0;
	short control = 0;
	while (file.NextTag(tag, size)) {
		switch ((short)tag) {
		case TAG_COUNTS:
			hasCounts = true;
			file.GetFile()->Read(&NumNodes, sizeof(NumNodes));
			if (NumNodes)
#line 244
				Nodes = NEW aiRailNode[NumNodes];

			file.GetFile()->Read(&NumRails, sizeof(NumRails));
			if (NumRails)
#line 249
				Rails = NEW aiRail[NumRails];

			file.GetFile()->Read(&NumRoads, sizeof(NumRoads));
			if (NumRoads)
#line 254
				Roads = NEW aiRoad[NumRoads];

			file.GetFile()->Read(&NumTrafficLights, sizeof(NumTrafficLights));
			if (NumTrafficLights)
#line 259
				TrafficLights = NEW aiTrafficLight[NumTrafficLights];

			file.GetFile()->Read(&NumTrafficControls, sizeof(NumTrafficControls));
			if (NumTrafficControls)
#line 264
				TrafficControls = NEW aiTrafficControl[NumTrafficControls];

			Displayf("Rail Network components:");
			Displayf("  Rails:    %d\n  Nodes:    %d\n  Roads:    %d\n  Lights:   %d\n  Controls: %d", NumRails, NumNodes, NumRoads,
				NumTrafficLights, NumTrafficControls);
			break;
		case TAG_HEADER:
			file.GetFile()->Read(Unknown04, sizeof(Unknown04));
			file.GetFile()->Read(&Flags, sizeof(Flags));
			break;
		case TAG_NODES:
			if (!hasCounts)
				return false;
			for (i = 0; i < NumNodes; i++) {
				file.GetFile()->Read(&Nodes[i].Position, sizeof(Nodes[i].Position));
				file.GetFile()->Read(&Nodes[i].Direction, sizeof(Nodes[i].Direction));
				file.GetFile()->Read(&Nodes[i].FirstRail, sizeof(Nodes[i].FirstRail));
				file.GetFile()->Read(&Nodes[i].NumRails, sizeof(Nodes[i].NumRails));
				file.GetFile()->Read(&Nodes[i].Flags, sizeof(Nodes[i].Flags));
			}
			break;
		case TAG_OLD_RAILS:
			Errorf("Old format rails - please re-export city");
			break;
		case TAG_RAILS:
			if (!hasCounts)
				return false;
			for (i = 0; i < NumRails; i++) {
				file.GetFile()->Read(&Rails[i].StartNode, sizeof(Rails[i].StartNode));
				file.GetFile()->Read(&Rails[i].EndNode, sizeof(Rails[i].EndNode));
				file.GetFile()->Read(&Rails[i].SpeedLimit, sizeof(Rails[i].SpeedLimit));
				file.GetFile()->Read(&Rails[i].Occupied, sizeof(Rails[i].Occupied));
				file.GetFile()->Read(&Rails[i].Length, sizeof(Rails[i].Length));
				file.GetFile()->Read(&Rails[i].Width, sizeof(Rails[i].Width));
				file.GetFile()->Read(&Rails[i].Left, sizeof(Rails[i].Left));
				file.GetFile()->Read(&Rails[i].Right, sizeof(Rails[i].Right));
				file.GetFile()->Read(&Rails[i].Road, sizeof(Rails[i].Road));
				file.GetFile()->Read(&Rails[i].Flags, sizeof(Rails[i].Flags));
				char unused;
				file.GetFile()->Read(&unused, sizeof(unused));
			}
			break;
		case TAG_ROAD:
			if (!hasCounts)
				return false;
			Roads[road].Load(file, 1);
			road++;
			break;
		case TAG_ROAD_2:
			if (!hasCounts)
				return false;
			Roads[road].Load(file, 2);
			road++;
			break;
		case TAG_TRAFFIC_LIGHT:
			if (!hasCounts)
				return false;
			TrafficLights[light].Load(file, 1, lights);
			light++;
			break;
		case TAG_TRAFFIC_LIGHT_2:
			if (!hasCounts)
				return false;
			TrafficLights[light].Load(file, 2, lights);
			light++;
			break;
		case TAG_TRAFFIC_CONTROL:
			if (!hasCounts)
				return false;
			TrafficControls[control].Load(file, 1);
			control++;
			break;
		case TAG_ROUTER:
			Router->Load(file);
			break;
		}
	}
	file.Close();

	CreateObstacles();
	NumWaitNodes = 0;
	for (i = 0; i < NumNodes; i++) {
		if (Nodes[i].Flags & aiRailNode::FLAG_CROSSING)
			NumWaitNodes++;
	}
	if (NumWaitNodes) {
#line 375
		WaitNodes = NEW aiWaitNode[NumWaitNodes];
		NumWaitNodes = 0;
		for (i = 0; i < NumNodes; i++) {
			if (Nodes[i].Flags & aiRailNode::FLAG_CROSSING) {
				WaitNodes[NumWaitNodes].Init(i);
				NumWaitNodes++;
			}
		}
	}
	Reset();
	InitRails();
	MarkCurves();
	MarkRoadsWithPeds();
	Test();
	SetRoadControls();
	FindNeighbors();
	Test();
	return true;
}

// 0x004FCC90
bool aiRailNetwork::Load(const char *city, bool overrides, bool lights)
{
	LoadNetwork(city, lights);
	if (!overrides) {
		Warningf(" Not Loading Road Overrides ");
		return true;
	}
	LoadRailNetworkOverrides(city);
	return true;
}
