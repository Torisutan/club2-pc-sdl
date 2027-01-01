// The names RunningOnRail and RunningOnVehicleRail are in texts of the exe; the other names of functions and members are ours.
#include "mcai/railnetwork.h"

#include <float.h>
#include <malloc.h>
#include <string.h>

#include "core/new.h"
#include "core/output.h"
#include "data/stream.h"
#include "data/tagfile.h"
#include "vector/mathutil.h"


static int MaxWayBranches = 3;                              // 0x00662D98
static float MaxWayDistance = 100.0f;                       // 0x00662D9C
static float BestWayDistance = FLT_MAX;                     // 0x00662DA0

static unsigned short NearRails[16];                     // 0x0069C7E8
static unsigned short WayNodes[20];                         // 0x0069C808, of the way that FindWay tries
static int NumNearRails;                                 // 0x0069C830
static int WayDepth;                                        // 0x0069C834
static int NumWayBranches;                                  // 0x0069C838
static Vector3 WayFrom;                                     // 0x0069C840
static Vector3 WayTo;                                       // 0x0069C84C

// 0x004FEAA0
void aiRouter::FindNearRails(const Vector3 &position)
{
	unsigned short index;
	NumNearRails = 0;
	StartRoads(position);
	while (GetNextRoad(index)) {
		const aiRoad *road = RAILNETWORK->GetRoad(index);
		if (road->Type == aiRoad::TYPE_INTERSECTION) {
			if (road->Center.Dist2(Vector2(position.x, position.z)) < road->LeftRadius * road->LeftRadius) {
				NumNearRails = road->NumRails;
				if (NumNearRails > 16)
					NumNearRails = 16;
				for (int i = 0; i < NumNearRails; i++)
					NearRails[i] = road->Rails[i];
				return;
			}
		}
	}
	StartRoads(position);
	while (GetNextRoad(index)) {
		const aiRoad *road = RAILNETWORK->GetRoad(index);
		for (int i = 0; i < road->NumRails; i++) {
			unsigned short railIndex = road->Rails[i];
			const aiRail *rail = RAILNETWORK->GetRail(railIndex);
			const aiRailNode *start = RAILNETWORK->GetNode(rail->StartNode);
			const aiRailNode *end = RAILNETWORK->GetNode(rail->EndNode);
			if (FindLineDistance(start->Position, end->Position, position, true, false) < 20.0f) {
				NearRails[NumNearRails++] = railIndex;
				if (NumNearRails >= 16)
					return;
			}
		}
	}
}

static inline bool IsNearRail(unsigned short rail)
{
	for (int i = 0; i < NumNearRails; i++) {
		if (rail == NearRails[i])
			return true;
	}
	return false;
}

// 0x004FEC40
void aiRouter::FindWay(unsigned short index, float distance)
{
	const aiRail *rail = RAILNETWORK->GetRail(index);
	const aiRailNode *start = RAILNETWORK->GetNode(rail->StartNode);
	const aiRailNode *end = RAILNETWORK->GetNode(rail->EndNode);
	if (end->NumRails == 0)
		return;
	WayNodes[WayDepth] = rail->EndNode;
	bool found = IsNearRail(index);
	float rest = 0.0f;
	if (found) {
		if (WayDepth == 0 && distance < 0.0f)
			WayNodes[0] = 0xffff;
		else
			distance += start->Position.FlatDist(WayTo);
	} else {
		rest = end->Position.Dist(WayTo);
		if (rest < 20.0f) {
			found = true;
			rest = 0.0f;
		} else
			rest *= 3.0f;
		distance += rail->Length * 0.1f;
	}
	if (distance > BestWayDistance)
		return;
	rest += distance;
	if (rest < BestWayDistance) {
		BestWayDistance = rest;
		memcpy(Way, WayNodes, (WayDepth + 1) * sizeof(unsigned short));
		Way[WayDepth + 1] = 0xffff;
	}
	if (found)
		return;
	if (distance < MaxWayDistance && NumWayBranches < MaxWayBranches && WayDepth < 18) {
		WayDepth++;
		if (end->NumRails > 1)
			NumWayBranches++;
		unsigned short next = end->FirstRail;
		for (unsigned char i = 0; i < end->NumRails; i++)
			FindWay(next++, distance);
		if (end->NumRails > 1)
			NumWayBranches--;
		WayDepth--;
	}
}

// 0x004FEE60
bool aiRouter::FindWay(unsigned short index, const Vector3 &position, int maxBranches, float maxDistance)
{
	const aiRailNode *node = RAILNETWORK->GetNode(RAILNETWORK->GetRail(index)->EndNode);
	if (node->NumRails < 1)
		return false;
	if (node->NumRails < 2) {
		const aiRail *rail = RAILNETWORK->GetRail(node->FirstRail);
		Way[0] = rail->StartNode;
		Way[1] = rail->EndNode;
		return true;
	}
	MaxWayBranches = maxBranches;
	MaxWayDistance = maxDistance;
	WayFrom = node->Position;
	WayTo = position;
	BestWayDistance = FLT_MAX;
	WayDepth = 0;
	NumWayBranches = 0;
	FindNearRails(position);
	for (int i = 0; i < node->NumRails; i++)
		FindWay(node->FirstRail + i, 0.0f);
	return Way[0] != 0xffff;
}

// 0x004FEF70
float aiRouter::FindWayDistance(const aiRail *rail, const Vector3 &position, int maxBranches, float maxDistance)
{
	const aiRailNode *node = RAILNETWORK->GetNode(rail->EndNode);
	if (node->NumRails < 1)
		return FLT_MAX;
	FindNearRails(position);
	float nearest = FLT_MAX;
	for (int i = 0; i < node->NumRails; i++) {
		unsigned short next = node->FirstRail + i;
		MaxWayBranches = maxBranches;
		MaxWayDistance = maxDistance;
		const aiRailNode *end = RAILNETWORK->GetNode(RAILNETWORK->GetRail(next)->EndNode);
		BestWayDistance = FLT_MAX;
		WayDepth = 0;
		NumWayBranches = 0;
		WayFrom = end->Position;
		WayTo = position;
		FindWay(next, 0.0f);
		if (BestWayDistance < nearest)
			nearest = BestWayDistance;
	}
	return nearest;
}

// 0x004FF080
void aiRouter::SetNextRoad(unsigned short from, unsigned short to, unsigned short next)
{
	const aiRoad *road = RAILNETWORK->GetRoad(from);
	int numNeighbors = road->NumNeighbors;
	unsigned char index = 15;
	for (int i = 0; i < numNeighbors; i++) {
		if (road->Neighbors[i] == next)
			index = i;
	}
	if (to % 2) {
		NextRoads[from][to >> 1] &= 0x0f;
		NextRoads[from][to >> 1] |= index << 4;
	} else {
		NextRoads[from][to >> 1] &= 0xf0;
		NextRoads[from][to >> 1] |= index & 0x0f;
	}
}

// 0x004FF110
unsigned short aiRouter::FindNextRoad(unsigned short from, unsigned short to)
{
	const aiRoad *road = RAILNETWORK->GetRoad(from);
	unsigned char index;
	if (to % 2)
		index = NextRoads[from][to >> 1] >> 4;
	else
		index = NextRoads[from][to >> 1] & 0x0f;
	if (index == 15)
		return 0xffff;
	return road->Neighbors[index];
}

// 0x004FF170
bool aiRouter::FindNextRoads(unsigned short from, unsigned short to, unsigned short &first, unsigned short &second)
{
	first = 0xffff;
	second = 0xffff;
	first = FindNextRoad(from, to);
	if (first != 0xffff)
		second = FindNextRoad(first, to);
	return true;
}

// 0x004FF1C0
bool aiRouter::FindNextRoads(unsigned short from, unsigned short except, unsigned short to, unsigned short &first, unsigned short &second)
{
	unsigned short next, afterNext;
	if (FindNextRoads(from, to, next, afterNext)) {
		if (next != except) {
			first = next;
			second = afterNext;
			return true;
		}
		float nearest = FLT_MAX;
		unsigned short other = 0xffff;
		const aiRoad *road = RAILNETWORK->GetRoad(from);
		for (int i = 0; i < road->NumNeighbors; i++) {
			unsigned short neighbor = road->Neighbors[i];
			if (neighbor != except) {
				float distance2 = road->Center.Dist2(RAILNETWORK->GetRoad(neighbor)->Center);
				if (distance2 < nearest) {
					nearest = distance2;
					other = neighbor;
				}
			}
		}
		if (other != 0xffff) {
			if (FindNextRoads(other, from, to, second, except)) {
				first = other;
				return true;
			}
		}
	}
	return false;
}

// 0x004FF2E0
unsigned short aiRouter::RunningOnRail(const Vector3 &position, float maxDist)
{
	int column = (int)(position.x - Min.x) / CellSize;
	int row = (int)(position.z - Min.z) / CellSize;
	if (column >= 0 && column < NumColumns && row >= 0 && row < NumRows) {
		int cell = row * NumColumns + column;
		int count = RoadCounts[cell];
		int index = FirstRoads[cell];
		float nearest = maxDist;
		unsigned short rail = 0xffff;
		for (int i = 0; i < count; i++) {
			const aiRoad *road = RAILNETWORK->GetRoad(CellRoads[index + i]);
			for (int j = 0; j < road->NumRails; j++) {
				const aiRail *candidate = RAILNETWORK->GetRail(road->Rails[j]);
				const aiRailNode *start = RAILNETWORK->GetNode(candidate->StartNode);
				const aiRailNode *end = RAILNETWORK->GetNode(candidate->EndNode);
				float distance = FindLineDistance(start->Position, end->Position, position, true, true);
				if (distance < nearest) {
					nearest = distance;
					rail = road->Rails[j];
				}
			}
		}
		return rail;
	}
	Errorf("aiRouter:RunningOnRail - outside of router bounds");
	return 0xffff;
}

// 0x004FF440
unsigned short aiRouter::FindRail(const Vector3 &position, float maxDist)
{
	int column = (int)(position.x - Min.x) / CellSize;
	int row = (int)(position.z - Min.z) / CellSize;
	if (column >= 0 && column < NumColumns && row >= 0 && row < NumRows) {
		int cell = row * NumColumns + column;
		int count = RoadCounts[cell];
		int index = FirstRoads[cell];
		float nearest = maxDist;
		unsigned short rail = 0xffff;
		for (int i = 0; i < count; i++) {
			const aiRoad *road = RAILNETWORK->GetRoad(CellRoads[index + i]);
			for (int j = 0; j < road->NumRails; j++) {
				const aiRail *candidate = RAILNETWORK->GetRail(road->Rails[j]);
				if (!(candidate->Flags & aiRail::FLAG_SIDEWALK)) {
					const aiRailNode *start = RAILNETWORK->GetNode(candidate->StartNode);
					const aiRailNode *end = RAILNETWORK->GetNode(candidate->EndNode);
					float distance = FindLineDistance(start->Position, end->Position, position, true, true);
					if (distance < nearest) {
						nearest = distance;
						rail = road->Rails[j];
					}
				}
			}
		}
		return rail;
	}
	Errorf("aiRouter:RunningOnVehicleRail - outside of router bounds");
	return 0xffff;
}

// 0x004FF5A0
void aiRouter::FindNearestRoad(const Vector3 &position, int cell, bool sidewalks, bool railroads, float &nearest, unsigned short &road)
{
	int count = RoadCounts[cell];
	int index = FirstRoads[cell];
	for (int i = 0; i < count; i++) {
		if (CellRoads[index + i] != road) {
			const aiRoad *candidate = RAILNETWORK->GetRoad(CellRoads[index + i]);
			if (railroads || candidate->Type != aiRoad::TYPE_RAILROAD) {
				for (int j = 0; j < candidate->NumRails; j++) {
					const aiRail *rail = RAILNETWORK->GetRail(candidate->Rails[j]);
					if (!(rail->Flags & aiRail::FLAG_SIDEWALK) || sidewalks) {
						const aiRailNode *start = RAILNETWORK->GetNode(rail->StartNode);
						const aiRailNode *end = RAILNETWORK->GetNode(rail->EndNode);
						float distance = FindLineDistance(start->Position, end->Position, position, true, true);
						if (distance < nearest) {
							nearest = distance;
							road = CellRoads[index + i];
						}
					}
				}
			}
		}
	}
}

// 0x004FF6B0
unsigned short aiRouter::FindRoad(const Vector3 &position, bool sidewalks, bool railroads, float maxDist)
{
	float half = CellSize >> 1;
	int column = (int)(position.x - Min.x + half) / CellSize;
	int row = (int)(position.z - Min.z + half) / CellSize;
	if (column < 0 || column >= NumColumns || row < 0 || row >= NumRows)
		return 0xffff;
	int center = row * NumColumns + column;
	int numCells = NumRows * NumColumns;
	unsigned short road = 0xffff;
	for (int radius = 1; radius <= 4; radius++) {
		if (!((radius - 1) * CellSize < maxDist))
			break;
		int cell = center - (NumColumns + 1) * radius;
		for (int i = -radius; i < radius; i++) {
			if (i == -radius || i == radius - 1) {
				int next = cell;
				for (int j = -radius; j < radius; j++, next++) {
					if (next < numCells && next >= 0)
						FindNearestRoad(position, next, sidewalks, railroads, maxDist, road);
				}
			} else {
				if (cell < numCells && cell >= 0)
					FindNearestRoad(position, cell, sidewalks, railroads, maxDist, road);
				int last = cell + 2 * radius - 1;
				if (last < numCells && last >= 0)
					FindNearestRoad(position, last, sidewalks, railroads, maxDist, road);
			}
			cell += NumColumns;
		}
	}
	return road;
}

// 0x004FF890
bool aiRouter::FindFirstRoads(const Vector3 &position, unsigned short to, unsigned short &first, unsigned short &second, unsigned short &third)
{
	first = FindRoad(position, false, false, FLT_MAX);
	if (first != 0xffff && first != to)
		return FindNextRoads(first, to, second, third);
	second = 0xffff;
	third = 0xffff;
	return false;
}

// 0x004FF8F0
bool aiRouter::FindFirstRoads(const Vector3 &position, const Vector3 &direction, unsigned short to, unsigned short &first, unsigned short &second,
	unsigned short &third)
{
	first = FindRoad(position, false, false, FLT_MAX);
	if (first != 0xffff && first != to) {
		const aiRoad *road = RAILNETWORK->GetRoad(first);
		Vector2 from;
		from.x = position.x;
		from.y = position.z;
		Vector2 forward;
		forward.x = direction.x;
		forward.y = direction.z;
		forward.Normalize();
		float best = -0.5f;
		unsigned short next = 0xffff;
		for (int i = 0; i < road->NumNeighbors; i++) {
			unsigned short neighbor = road->Neighbors[i];
			Vector2 toNeighbor;
			const Vector2 &center = RAILNETWORK->GetRoad(neighbor)->Center;
			toNeighbor.Set(center.x - from.x, center.y - from.y);
			float scale = toNeighbor.InvMag();
			toNeighbor.Scale(scale);
			float cosine = toNeighbor.Dot(forward);
			if (cosine < best) {
				best = cosine;
				next = neighbor;
			}
		}
		if (next != 0xffff)
			return FindNextRoads(first, next, to, second, third);
		return FindNextRoads(first, to, second, third);
	}
	second = 0xffff;
	third = 0xffff;
	return false;
}

// 0x005005B0
int aiRouter::GetCell(const Vector3 &position)
{
	int column = (int)(position.x - Min.x) / CellSize;
	int row = (int)(position.z - Min.z) / CellSize;
	if (column >= 0 && column < NumColumns && row >= 0 && row < NumRows)
		return row * NumColumns + column;
	return -1;
}

// 0x00500610
bool aiRouter::FindNextRail(unsigned short from, const Vector3 &position, unsigned short *rail)
{
	if (IsInside(position)) {
		unsigned short nodes[20];
		Way = nodes;
		memset(nodes, 0xff, sizeof(nodes));
		FindWay(from, position, 5, 1000.0f);
		if (Way[0] != 0xffff) {
			*rail = RAILNETWORK->GetNode(Way[0])->FirstRail;
			return true;
		}
	}
	return false;
}

// 0x005006C0
float aiRouter::FindDistance(const aiRail *rail, const Vector3 &position)
{
	if (IsInside(position)) {
		unsigned short nodes[20];
		Way = nodes;
		memset(nodes, 0xff, sizeof(nodes));
		return FindWayDistance(rail, position, 5, 1000.0f);
	}
	return FLT_MAX;
}

// 0x00500740
bool aiRouter::GetNextRoad(unsigned short &road)
{
	if (RoadsDone >= RoadCount)
		return false;
	road = CellRoads[RoadIndex];
	RoadIndex++;
	RoadsDone++;
	return true;
}

// 0x005007E0
void aiRouter::ClearCells()
{
	FirstRoads.Clear();
	RoadCounts.Clear();
}

// 0x00500820
int aiRouter::FindRoads(const Vector3 &position, unsigned short *roads, int maxRoads)
{
	int cell = GetCell(position);
	if (cell == -1)
		return 0;
	int count = RoadCounts[cell];
	if (count > maxRoads)
		count = maxRoads;
	int index = FirstRoads[cell];
	for (int i = 0; i < count; i++)
		roads[i] = CellRoads[index++];
	return count;
}


#define ADD_ROADS(column, row) \
	{ \
		int cell = (row) * NumColumns + (column); \
		int count = RoadCounts[cell]; \
		int index = FirstRoads[cell]; \
		for (int i = 0; i < count && numRoads < 8; i++) { \
			int j; \
			for (j = 0; j < numRoads; j++) { \
				if (roads[j] == CellRoads[index + i]) \
					break; \
			} \
			if (j >= numRoads) \
				roads[numRoads++] = CellRoads[index + i]; \
		} \
	}

// 0x00500880
unsigned short aiRouter::FindRailAround(const Vector3 &position)
{
	int column = (int)(position.x - Min.x) / CellSize;
	int row = (int)(position.z - Min.z) / CellSize;
	if (column >= 0 && column < NumColumns && row >= 0 && row < NumRows) {
		unsigned short roads[8];
		int numRoads = 0;
		for (int radius = 1; radius < 10 && numRoads < 8; radius++) {
			for (int ring = 1; ring <= radius && numRoads < 8; ring++) {
				for (int y = ::Max(row - ring, 0); y <= ::Min(row + ring, NumRows - 1); y++) {
					ADD_ROADS(::Max(column - ring, 0), y)
					ADD_ROADS(::Min(column + ring, NumColumns - 1), y)
				}
				for (int x = ::Max(column - ring + 1, 0); x <= ::Min(column + ring - 1, NumColumns - 1); x++) {
					ADD_ROADS(x, ::Max(row - ring, 0))
					ADD_ROADS(x, ::Min(row + ring, NumRows - 1))
				}
			}
		}
		float nearest = FLT_MAX;
		unsigned short rail = 0xffff;
		for (int i = 0; i < numRoads; i++) {
			const aiRoad *road = RAILNETWORK->GetRoad(roads[i]);
			for (int j = 0; j < road->NumRails; j++) {
				unsigned short candidate = road->Rails[j];
				float distance = FindRailDistance(RAILNETWORK->GetRail(candidate), position, true, true);
				if (distance < nearest) {
					nearest = distance;
					rail = candidate;
				}
			}
		}
		return rail;
	}
	return 0xffff;
}

// 0x00500CB0
bool aiRouter::FindNodes(const Vector3 &from, const Vector3 &to, unsigned short *nodes)
{
	if (IsInside(from) && IsInside(to)) {
		unsigned short *oldWay = Way;
		Way = nodes;
		memset(nodes, 0xff, 20 * sizeof(unsigned short));
		unsigned short rail = RunningOnRail(from, 30.0f);
		if (rail == 0xffff) {
			rail = FindRailAround(from);
			if (rail == 0xffff) {
				Way = oldWay;
				return false;
			}
			const aiRail *way = RAILNETWORK->GetRail(rail);
			Way[0] = way->StartNode;
			Way[1] = way->EndNode;
			Way = oldWay;
			return true;
		}
		FindWay(rail, to, 5, 1000.0f);
		if (Way[0] == 0xffff) {
			Way = oldWay;
			return false;
		}
		Way = oldWay;
		return true;
	}
	return false;
}

// 0x00500DE0
void aiRouter::StartRoads(const Vector3 &position)
{
	int cell = (int)(position.z - Min.z) / CellSize * NumColumns + (int)(position.x - Min.x) / CellSize;
	RoadCount = RoadCounts[cell];
	RoadIndex = FirstRoads[cell];
	RoadsDone = 0;
}

// 0x00500E40
void aiRouter::Clear()
{
	if (NextRoads) {
		for (int i = 0; i < NumRoads; i++) {
			if (NextRoads[i])
				delete[] NextRoads[i];
		}
		delete[] NextRoads;
		NextRoads = 0;
	}
	if (CellRoads)
		delete[] CellRoads;
	CellRoads = 0;
	ClearCells();
	Min.Set(0.0f, 0.0f, 0.0f);
	Max.Set(0.0f, 0.0f, 0.0f);
	Unknown18.Set(0.0f, 0.0f, 0.0f);
	NumRows = 0;
	NumColumns = 0;
}

// 0x00500ED0
aiRouter::aiRouter()
{
	Min.Set(0.0f, 0.0f, 0.0f);
	Max.Set(0.0f, 0.0f, 0.0f);
	Unknown18.Set(0.0f, 0.0f, 0.0f);
	CellSize = 50;
	NumColumns = 0;
	NumRows = 0;
	NumCellRoads = 0;
	CellRoads = 0;
	NumRoads = 0;
	NextRoads = 0;
	Way = 0;
}

// 0x00500F30
aiRouter::~aiRouter()
{
	Clear();
}

// 0x00500F50
void aiRouter::SetNumCells(int count)
{
	FirstRoads.SetCount(count);
	RoadCounts.SetCount(count);
	memset(&FirstRoads[0], 0, count * sizeof(unsigned short));
	memset(&RoadCounts[0], 0, count);
}

// 0x00500FC0
void aiRouter::LoadCells(datTagFile &file)
{
	int count;
	file.GetFile()->Read(&count, sizeof(count));
	if (count > 0) {
		SetNumCells(count);
		file.GetFile()->Read(&FirstRoads[0], count * sizeof(unsigned short));
		file.GetFile()->Read(&RoadCounts[0], count);
	}
}

// 0x00501010
bool aiRouter::Load(datTagFile &file)
{
	enum {
		TAG_OLD_HEADER = 0x4200,
		TAG_OLD_CELLS,
		TAG_2,
		TAG_CELLS,
		TAG_4,
		TAG_HEADER,
		TAG_NUM_ROADS,
		TAG_NEXT_ROADS
	};
	unsigned short road = 0xffff;
	unsigned short *nextRoads = 0;
	unsigned short tag;
	int size;
	while (file.NextTag(tag, size)) {
		switch ((short)tag) {
		case TAG_OLD_HEADER: {
			int unusedInt;
			short unusedShort;
			file.GetFile()->Read(&Min, sizeof(Min));
			file.GetFile()->Read(&Max, sizeof(Max));
			file.GetFile()->Read(&Unknown18, sizeof(Unknown18));
			file.GetFile()->Read(&CellSize, sizeof(CellSize));
			file.GetFile()->Read(&NumColumns, sizeof(NumColumns));
			file.GetFile()->Read(&NumRows, sizeof(NumRows));
			file.GetFile()->Read(&unusedInt, sizeof(unusedInt));
			file.GetFile()->Read(&unusedInt, sizeof(unusedInt));
			file.GetFile()->Read(&unusedShort, sizeof(unusedShort));
			file.GetFile()->Read(&unusedShort, sizeof(unusedShort));
			break;
		}
		case TAG_HEADER:
			file.GetFile()->Read(&Min, sizeof(Min));
			file.GetFile()->Read(&Max, sizeof(Max));
			file.GetFile()->Read(&Unknown18, sizeof(Unknown18));
			file.GetFile()->Read(&CellSize, sizeof(CellSize));
			file.GetFile()->Read(&NumColumns, sizeof(NumColumns));
			file.GetFile()->Read(&NumRows, sizeof(NumRows));
			break;
		case TAG_OLD_CELLS:
			Warningf("Old rail data - re-export city");
			break;
		case TAG_CELLS:
			LoadCells(file);
			file.GetFile()->Read(&NumCellRoads, sizeof(NumCellRoads));
#line 624
			CellRoads = NEW unsigned short[NumCellRoads];
			file.GetFile()->Read(CellRoads, NumCellRoads * sizeof(unsigned short));
			break;
		case TAG_NUM_ROADS:
			file.GetFile()->Read(&NumRoads, sizeof(NumRoads));
			if (NumRoads) {
#line 633
				NextRoads = NEW unsigned char *[NumRoads];
				memset(NextRoads, 0, NumRoads * sizeof(unsigned char *));
				nextRoads = (unsigned short *)_alloca(NumRoads * sizeof(unsigned short));
			}
			road = 0;
			break;
		case TAG_NEXT_ROADS: {
			unsigned short count;
			file.GetFile()->Read(&count, sizeof(count));
			if (count == NumRoads) {
#line 647
				NextRoads[road] = NEW unsigned char[(count + 1) / 2];
				file.GetFile()->Read(nextRoads, count * sizeof(unsigned short));
				for (unsigned short i = 0; i < count; i++)
					SetNextRoad(road, i, nextRoads[i]);
			} else if (count == 0)
				NextRoads[road] = 0;
			else
				Warningf("Bogus routing data");
			road++;
			break;
		}
		}
	}
	return true;
}
