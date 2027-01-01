// The file name and the names are ours.
#include "mcai/steersources.h"
#include "core/output.h"
#include "mcai/pathgraph.h"
#include "mcgame/racebase.h"


extern bool DebugSteerSource;                            // 0x00698710

// 0x004C3E90
void aiSteerSourceGraph::SetPathGraph(aiPathGraph *pathGraph)
{
	PathGraph = pathGraph;
}

// 0x004C3EA0
bool aiSteerSourceGraph::AddIntersections(bool first)
{
	bool added = false;
	if (PathGraph) {
		aiRoad *road = PathGraph->GetCurrentIsect();
		int shortcut = 0xffff;
		if (first)
			AddIntersection(road, 0, PathGraph->GetCurrentSpeed(), PathGraph->GetCurrentUnknown02());
		while (HasRoom() && !PathGraph->IsAtEnd()) {
			PathGraph->AdvanceCurrentIsect(shortcut);
			road = PathGraph->GetCurrentIsect();
			aiShortcut *way = shortcut != 0xffff ? PathGraph->Race->GetShortcut(shortcut) : 0;
			if (road)
				AddIntersection(road, way, PathGraph->GetCurrentSpeed(), PathGraph->GetCurrentUnknown02());
			else
				AddIntersection(0, way, PathGraph->GetCurrentSpeed(), PathGraph->GetCurrentUnknown02());
			added = true;
		}
		if (DebugSteerSource && PathGraph->IsAtEnd())
			Displayf("-- at path end --");
	}
	return added;
}

// 0x004C3FD0
void aiSteerSourceGraph::Reset()
{
	aiSteerSource::Reset();
	AddIntersections(true);
}

// 0x004C3FF0
bool aiSteerSourceGraph::AdvanceSS()
{
	AddIntersections(false);
	return aiSteerSource::AdvanceSS();
}

// 0x004C4010
void aiSteerSourceGraph::Rewind(const Vector3 &position)
{
	PathGraph->RewindToPoint(position);
	aiSteerSource::Reset();
	AddIntersections(true);
}

// 0x004C4040
aiSteerSourceGraph::aiSteerSourceGraph(aiPathGraph *pathGraph)
{
	PathGraph = pathGraph;
	Reset();
}
