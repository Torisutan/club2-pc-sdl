// All names are ours, and so is the name of the file.
#define ATL_MAP_FILE "../../../age/src\\atl/map.h"

#include "mcai/railmerge.h"

#include "core/output.h"
#include "mcai/ambientvehicle.h"
#include "mcai/railnetwork.h"


// 0x004F6050
void aiMergeMgr::Leave(aiAmbientVehicle *vehicle)
{
	vehicle->Merge->Leave(vehicle);
}

// 0x004F6210
aiMergeNode *aiMergeMgr::Enter(aiAmbientVehicle *vehicle, unsigned char &rail)
{
	if (vehicle->Rail) {
		int *index = NodeOfRail.Access(vehicle->Rail);
		if (index) {
			aiMergeNode *node = &Nodes[*index];
			node->Enter(vehicle, rail);
			return node;
		}
	}
	return 0;
}

// 0x004F6260
void aiMergeMgr::FindMerges(atArray<aiMerge> &merges, int &count)
{
	count = 0;
	for (int i = 0; i < RAILNETWORK->NumRoads; i++) {
		aiRoad *road = RAILNETWORK->GetRoad(i);
		if (road->Type == aiRoad::TYPE_INTERSECTION)
			continue;
		for (int j = 0; j < road->NumRails; j++) {
			aiRail *rail = RAILNETWORK->GetRail(road->Rails[j]);
			if (rail->Flags & aiRail::FLAG_SIDEWALK)
				continue;
			if (merges[rail->EndNode].AddRail(rail)) {
				if (merges[rail->EndNode].GetNumRails() == aiMerge::NumRails)
					count++;
			}
		}
	}
	Displayf("Found %d Two rail Merge Nodes", count);
}

// 0x004F6490
aiMergeMgr::aiMergeMgr()
{
}

// 0x004F64C0
aiMergeMgr::~aiMergeMgr()
{
}

// 0x004F64E0
void aiMergeMgr::CreateMap()
{
	for (int i = 0; i < Nodes.GetCount(); i++) {
		aiMergeNode &node = Nodes[i];
		NodeOfRail.Insert(node.Rails[0], i);
		NodeOfRail.Insert(node.Rails[1], i);
	}
}

// 0x004F6620
void aiMergeMgr::CreateNodes(atArray<aiMerge> &merges, int count)
{
	Nodes.SetCount(count);
	int numNodes = 0;
	for (int i = 0; i < merges.GetCount(); i++) {
		if (merges[i].GetNumRails() == aiMerge::NumRails) {
			Nodes[numNodes].SetRails(merges[i]);
			numNodes++;
		}
	}
}

// 0x004F66C0
void aiMergeMgr::Init()
{
	atArray<aiMerge> merges;
	merges.SetCount(RAILNETWORK->NumNodes);
	int count = 0;
	FindMerges(merges, count);
	CreateNodes(merges, count);
	CreateMap();
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void aiMergeMgr::Reset()
{
}
