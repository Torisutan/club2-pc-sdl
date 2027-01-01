#include "mcai/steersource.h"
#include "mcai/pathfind.h"
#include "mcai/railnetwork.h"
#include "mcai/shortcut.h"
#include "core/output.h"
#include "vector/geometry.h"

#include <float.h>
#include <string.h>
#include "vector/mathutil.h"


bool DebugSteerSource;	// 0x00698710, steersourcegraph.cpp uses it too
aiSteerSegment FoundSegments[aiSteerSource::MaxSegments];	// 0x00698718
aiSteerSegment OtherSegments[aiSteerSource::MaxSegments];	// 0x00698BC0

// 0x004AAAB0
void aiSteerSegment::Clear()
{
	Unknown00 = false;
	Type = TYPE_NONE;
	Road = 0;
	Speed = -1;
	Place.Clear();
	FirstSphere = 0xffff;
	NumSpheres = -1;
	CurrentSphere = -1;
}

// 0x004AAAF0
void aiSteerSegment::Copy(const aiSteerSegment &segment)
{
	Unknown00 = segment.Unknown00;
	Type = segment.Type;
	Road = segment.Road;
	Place = segment.Place;
	Speed = segment.Speed;
	FirstSphere = segment.FirstSphere;
	NumSpheres = segment.NumSpheres;
	CurrentSphere = segment.CurrentSphere;
}

// 0x004AAB40
void aiSteerSegment::SetRoad(aiRoad *road)
{
	Clear();
	Type = TYPE_ROAD;
	Road = road;
}

// 0x004AAB60
void aiSteerSegment::SetRoad(aiRoad *road, float speed, bool unknown00)
{
	Clear();
	Type = TYPE_ROAD;
	Road = road;
	if (road)
		Place.Set(road->Center, road->Direction, road->LeftRadius, road->RightRadius);
	else
		Place.Clear();
	Unknown00 = unknown00;
	Speed = PackSpeed(speed);
}

// 0x004AABF0
void aiSteerSegment::SetUnknownRoad()
{
	Clear();
	Type = TYPE_ROAD;
	Road = 0;
}

// 0x004AAC10
void aiSteerSegment::SetShortcut(aiShortcut *shortcut)
{
	Clear();
	Type = TYPE_SHORTCUT;
	Shortcut = shortcut;
}

// 0x004AAC30
void aiSteerSegment::Begin(int firstSphere)
{
	FirstSphere = firstSphere;
	CurrentSphere = -1;
	NumSpheres = 0;
}

// 0x004AAC50
void aiSteerSegment::AddSphere()
{
	NumSpheres++;
}

// 0x004AAC60
int aiSteerSegment::GetCurrent() const
{
	return NumSpheres > 0 && CurrentSphere >= 0 ? FirstSphere + CurrentSphere : -1;
}

// 0x004AAC80
bool aiSteerSegment::Advance()
{
	if (CurrentSphere < 0) {
		if (NumSpheres > 0) {
			CurrentSphere = 0;
			return true;
		}
	} else if (CurrentSphere < NumSpheres - 1) {
		CurrentSphere++;
		return true;
	}
	return false;
}

// 0x004AACB0
int aiSteerSource::FindRoads(aiRoad *from, aiRoad *to, float speed, bool unknown00, int first)
{
	return PathFind->CalcRoadList(from, to, speed, unknown00, first, false, false);
}

// 0x004AACE0
bool aiSteerSource::HasRoom() const
{
	return Intersections[MaxIntersections - 1] == -1;
}

// 0x004AACF0
aiSteerSegment *aiSteerSource::GetCurrentSegment()
{
	return CurrentSegment >= 0 ? &Segments[CurrentSegment] : 0;
}

// 0x004AAD10
void aiSteerSource::RemoveFirstIntersection()
{
	if (DebugSteerSource)
		Displayf("aiSteerSource:RemoveFirstIntersection");
	int first = Intersections[1];
	int last = LastSegment;
	for (int i = first; i <= last; i++) {
		Segments[i - first] = Segments[i];
		Segments[i].Clear();
	}
	CurrentSegment -= first;
	LastSegment -= first;
	int offset = Intersections[1];
	for (int j = 0; j < MaxIntersections - 1; j++) {
		if (Intersections[j + 1] > 0)
			Intersections[j] = Intersections[j + 1] - offset;
		else
			Intersections[j] = -1;
	}
	Intersections[MaxIntersections - 1] = -1;
	NumIntersections--;
}

// Sets or clears flags of the nodes of a road.
// 0x004AAE00
void SetNodeFlags(const aiRoad *road, unsigned char flags, bool on)
{
	for (int i = 0; i < road->NumRails; i++) {
		aiRail *rail = RAILNETWORK->GetRail(road->Rails[i]);
		aiRailNode *start = RAILNETWORK->GetNode(rail->StartNode);
		aiRailNode *end = RAILNETWORK->GetNode(rail->EndNode);
		if (on) {
			start->Flags |= flags;
			end->Flags |= flags;
		} else {
			start->Flags &= ~flags;
			end->Flags &= ~flags;
		}
	}
}

// 0x004AAE70
aiRailNode *FindNextNode(const aiRoad *road, aiRailNode *node, int index)
{
	aiRailNode *next = node;
	int found = 0;
	int numRails = node->NumRails;
	for (int i = 0; i < numRails; i++) {
		if (found - 1 == index)
			break;
		aiRail *rail = RAILNETWORK->GetRail(node->FirstRail + i);
		if (rail->Road == RAILNETWORK->GetIndex(road)) {
			next = RAILNETWORK->GetNode(rail->EndNode);
			found++;
		}
	}
	return found - 1 == index ? next : 0;
}

// 0x004AAF40
aiRailNode *FindLastNode(const aiRoad *road, aiRailNode *node)
{
	aiRailNode *last = 0;
	while ((node = FindNextNode(road, node, 0)) != 0)
		last = node;
	return last;
}

// 0x004AAF80
bool FindNodesOnOtherEnd(aiRoad *road, int count, const unsigned short *nodes, unsigned short *others)
{
	int i, j;
	for (i = 0; i < count; i++)
		others[i] = RAILNETWORK->GetIndex(FindLastNode(road, RAILNETWORK->GetNode(nodes[i])));

	unsigned short ends[128];
	unsigned short starts[128];
	memset(ends, -1, sizeof(ends));
	memset(starts, -1, sizeof(starts));
	for (i = 0; i < road->NumRails; i++) {
		aiRailNode *node = RAILNETWORK->GetNode(RAILNETWORK->GetRail(road->Rails[i])->EndNode);
		node->Flags |= aiRailNode::FLAG_MARKED;
	}
	int numStarts = 0;
	for (i = 0; i < road->NumRails; i++) {
		aiRail *rail = RAILNETWORK->GetRail(road->Rails[i]);
		if (!(rail->Flags & aiRail::FLAG_SIDEWALK) && !(RAILNETWORK->GetNode(rail->StartNode)->Flags & aiRailNode::FLAG_MARKED))
			starts[numStarts++] = rail->StartNode;
	}
	for (i = 0; i < numStarts; i++) {
		ends[i] = RAILNETWORK->GetIndex(FindLastNode(road, RAILNETWORK->GetNode(starts[i])));
		if (ends[i] == 0xffff)
			Errorf("FindNodesOnOtherEnd - error 1, road '%s' (%d)", road->Name, RAILNETWORK->GetIndex(road));
	}
	for (i = 0; i < numStarts; i++) {
		for (j = 0; j < count; j++) {
			if (nodes[j] == ends[i]) {
				if (others[j] != 0xffff)
					Errorf("FindNodesOnOtherEnd - error 2, road '%s' (%d)", road->Name, RAILNETWORK->GetIndex(road));
				others[j] = starts[i];
			}
		}
	}
	bool missing = false;
	for (i = 0; i < numStarts; i++) {
		if (others[i] == 0xffff)
			missing = true;
	}
	if (missing)
		Warningf("FindNodesOnOtherEnd - warning 3, road '%s' (%d)", road->Name, RAILNETWORK->GetIndex(road));
	SetNodeFlags(road, aiRailNode::FLAG_MARKED, false);
	return !missing;
}


void SetNodeFlags(const aiRoad *road, unsigned char flags, bool on);

aiRailNode *FindLastNode(const aiRoad *road, aiRailNode *node);

void RemoveNode(unsigned short *nodes, int count, int index);

static inline int GetSharedNode(const aiRail *a, const aiRail *b)
{
	if (a->StartNode == b->StartNode || a->StartNode == b->EndNode)
		return a->StartNode;
	if (a->EndNode == b->StartNode || a->EndNode == b->EndNode)
		return a->EndNode;
	return -1;
}

static inline float FlatDist2(const Vector3 &a, const Vector3 &b)
{
	float dx = a.x - b.x;
	float dz = a.z - b.z;
	return dx * dx + dz * dz;
}

// 0x004AB2E0
int FindSharedNodes(const aiRoad *a, const aiRoad *b, unsigned short *nodes, int maxNodes)
{
	int count = 0;
	for (int i = 0; i < a->NumRails; i++) {
		aiRail *railA = RAILNETWORK->GetRail(a->Rails[i]);
		if (railA->Flags & aiRail::FLAG_SIDEWALK)
			continue;
		for (int j = 0; j < b->NumRails; j++) {
			if (count == maxNodes)
				return count;
			aiRail *railB = RAILNETWORK->GetRail(b->Rails[j]);
			if (railB->Flags & aiRail::FLAG_SIDEWALK)
				continue;
			int node = GetSharedNode(railA, railB);
			if (node > 0) {
				bool found = false;
				for (int k = 0; k < count && !found; k++) {
					if (nodes[k] == node)
						found = true;
				}
				if (!found)
					nodes[count++] = node;
			}
		}
	}
	return count;
}


// 0x004AB3E0
int FindNodePath(unsigned short node, const unsigned short *ends, int numEnds, unsigned short *path, int maxNodes)
{
	path[0] = node;
	int numRails = RAILNETWORK->GetNode(node)->NumRails;
	bool found = false;
	unsigned short i = 0;
	unsigned short firstRail = RAILNETWORK->GetNode(node)->FirstRail;
	for (; i < numRails; i++) {
		unsigned short index = firstRail + i;
		aiRail *rail = RAILNETWORK->GetRail(index);
		unsigned short next = rail->StartNode == path[0] ? rail->EndNode : rail->StartNode;
		if (!(rail->Flags & aiRail::FLAG_SIDEWALK) && RAILNETWORK->GetNode(next)->Flags & aiRailNode::FLAG_MARKED) {
			for (unsigned short j = 0; j < numEnds && !found; j++) {
				if (ends[j] == next)
					found = true;
			}
			if (found) {
				path[1] = next;
				return 1;
			}
			if (maxNodes <= 1)
				return -1;
			int length = FindNodePath(next, ends, numEnds, path + 1, maxNodes - 1);
			if (length > 0)
				return length + 1;
		}
	}
	return -1;
}

// 0x004AB500
void RemoveNode(unsigned short *nodes, int count, int index)
{
	for (int i = index; i < count - 1; i++)
		nodes[i] = nodes[i + 1];
}

// 0x004AB5B0
aiSteerSegment::aiSteerSegment()
{
	Clear();
}

// 0x004AB5D0
void aiSteerSource::Reset()
{
	int i;
	for (i = 0; i < MaxSegments; i++)
		Segments[i].Clear();
	CurrentSegment = -1;
	LastSegment = -1;
	for (i = 0; i < MaxIntersections; i++)
		Intersections[i] = -1;
	NumIntersections = 0;
	for (i = 0; i < MaxSpheres; i++)
		Spheres[i].Clear();
	FirstSphere = 0;
	NumSpheres = 0;
}

// 0x004AB660
void aiSteerSource::AdvanceSegment()
{
	if (CurrentSegment < LastSegment) {
		CurrentSegment++;
		aiSteerSegment *segment = GetCurrentSegment();
		if (segment->Type == aiSteerSegment::TYPE_ROAD
			&& (!segment->GetRoad() || segment->GetRoad()->IsIntersection() || segment->GetRoad()->Type == aiRoad::TYPE_FREEWAY))
			RemoveFirstIntersection();
	} else {
		CurrentSegment = -1;
	}
}

// 0x004AB6B0
aiSteerSphere *aiSteerSource::GetCurSS()
{
	if (DebugSteerSource)
		Displayf("aiSteerSource:GetCurSS - %d", NumSpheres);
	aiSteerSegment *segment = GetCurrentSegment();
	if (segment) {
		int sphere = segment->GetCurrent();
		if (sphere >= 0)
			return &Spheres[sphere];
	}
	return 0;
}

// 0x004AB710
bool aiSteerSource::AdvanceSS()
{
	if (DebugSteerSource)
		Displayf("aiSteerSource:AdvanceSS - %d", NumSpheres);
	aiSteerSegment *segment;
	while ((segment = GetCurrentSegment()) != 0) {
		if (segment->Advance()) {
			FirstSphere++;
			NumSpheres--;
			return true;
		}
		AdvanceSegment();
	}
	return false;
}


// 0x004AB780
void aiSteerSource::AddSphere(int segment, const aiSteerSphere &sphere)
{
	int end = NumSpheres ? FirstSphere + NumSpheres : FirstSphere;
	if (NumSpheres > 0) {
		float distance = Spheres[end - 1].GetPlace().Center.Dist2(sphere.GetPlace().Center);
		if (distance < 8.0f * 8.0f)
			return;
		// One in the middle if it is too far.
		if (distance > 1000.0f * 1000.0f) {
			const aiSteerSphere &last = Spheres[end - 1];
			aiSteerSphere middle;
			Vector2 center;
			center.Average(last.GetPlace().Center, sphere.GetPlace().Center);
			float radius = Min(last.GetPlace().LeftRadius, sphere.GetPlace().LeftRadius);
			middle.Set(center, radius, last.GetSpeed(), false, sphere.Type);
			middle.Unknown1B = last.GetUnknown1B();
			Spheres[end].Copy(middle);
			NumSpheres++;
			end++;
			Segments[segment].AddSphere();
		}
	}
	Spheres[end].Copy(sphere);
	NumSpheres++;
	Segments[segment].AddSphere();
}

// 0x004AB9C0
void aiSteerSource::AddIntersectionSphere(int segment)
{
	aiSteerSegment &s = Segments[segment];
	aiSteerSphere sphere;
	sphere.Set(s.Place, s.GetSpeed(), s.Unknown00 != 0, 0);
	AddSphere(segment, sphere);
}

// 0x004ABA60
void aiSteerSource::AddShortcutSpheres(int segment)
{
	if (DebugSteerSource)
		Displayf("  - shortcut");
	aiShortcut *shortcut = Segments[segment].GetShortcut();
	for (int i = 1; i < shortcut->NumPoints; i++) {
		if (NumSpheres >= MaxSpheres)
			break;
		aiSteerSphere sphere;
		sphere.Set(shortcut->Points[i].Position, shortcut->Points[i].Radius, shortcut->Points[i].Speed, shortcut->Points[i].Unknown00, 2);
		AddSphere(segment, sphere);
	}
}


inline const char *GetName(const aiRoad *road) { return road->Name; }

// 0x004ABB50
void aiSteerSource::AddSpheresFromSrcNodesToDestNodes(int segment, bool skipFirst, bool singleRail, const aiRoad *road,
	const unsigned short *from, int numFrom, const unsigned short *to, int numTo, float speed)
{
	unsigned short paths[12][16];
	int lengths[12];
	int i, j;
	SetNodeFlags(road, aiRailNode::FLAG_MARKED, true);
	int numFound = 0;
	for (i = 0; i < numFrom; i++) {
		lengths[numFound] = FindNodePath(from[i], to, numTo, paths[numFound], 16);
		if (lengths[numFound] > 0)
			numFound++;
	}
	for (i = 0; i < numTo; i++) {
		unsigned short *path = paths[numFound];
		int length = FindNodePath(to[i], from, numFrom, path, 16);
		lengths[numFound] = length;
		if (length > 0) {
			for (int j = 0; j < (lengths[numFound] + 1) / 2; j++) {
				unsigned short node = path[j];
				path[j] = path[length - j];
				path[length - j] = node;
			}
			numFound++;
		}
	}
	SetNodeFlags(road, aiRailNode::FLAG_MARKED, false);

	bool allMultiRail = true;
	for (i = 0; i < numFound && allMultiRail; i++) {
		if (lengths[i] == 1)
			allMultiRail = false;
	}
	if (!allMultiRail && !singleRail)
		return;
	if (DebugSteerSource)
		Displayf("numFound %d, allMultiRail", numFound);

	int length = 0;
	for (i = 0; i < numFound; i++) {
		if (i == 0 || lengths[i] < length)
			length = lengths[i];
	}
	for (i = 0; i < length; i++) {
		bool same = false;
		float maxDist = 0.0f;
		Vector2 center;
		center.Zero();
		Vector2 positions[12];
		int count;
		for (j = 0, count = 0; j < numFound; j++) {
			if (lengths[j] != length)
				continue;
			unsigned short node = paths[j][i];
			positions[count].x = RAILNETWORK->GetNode(node)->Position.x;
			positions[count].y = RAILNETWORK->GetNode(node)->Position.z;
			center.Add(positions[count]);
			count++;
			for (int k = 0; k < numFound; k++) {
				if (j != k && lengths[k] == length) {
					unsigned short other = paths[k][i];
					maxDist = Max(maxDist, RAILNETWORK->GetNode(node)->Position.Dist(RAILNETWORK->GetNode(other)->Position));
					if (node == other)
						same = true;
				}
			}
		}
		float radius;
		if (count == 1)
			radius = 7.0f;
		else {
			radius = (1.0f / (count - 1) + 1.0f) * maxDist * 0.70710677f;
			if (maxDist < 0.01f && !same) {
				Errorf("aiSteerSource:AddSpheresFromSrcNodesToDestNodes");
				Errorf("  - maxDist very small (%f), road %d ('%s')", maxDist, RAILNETWORK->GetIndex(road), GetName(road));
			}
		}
		radius = radius * 0.92f - 1.1f;
		float numNodes = (float)count;
		radius = Max(radius, numNodes * 3.0f + 2.0f);
		if (count > 0 && (!skipFirst || i > 0)) {
			aiSteerSphere sphere;
			center.Scale(1.0f / numNodes);
			if (road->Type == aiRoad::TYPE_ROAD)
				sphere.Set(center, radius, speed, false, 1);
			else
				sphere.Set(center, radius, speed, false, 3);
			AddSphere(segment, sphere);
		}
	}
}


// 0x004AC030
void aiSteerSource::AddRoadSpheres(int segment, aiRoad *road, bool skipFirst, bool singleRail, bool sort, const Vector2 &position,
	int &numFrom, unsigned short *from, int &numTo, unsigned short *to, float speed)
{
	if (sort) {
		Vector3 position3;
		position3.x = position.x;
		position3.y = 0.0f;
		position3.z = position.y;
		int nearest = -1;
		int nearestList = -1;
		float nearestDistance = 0.0f;
		int i;
		for (i = 0; i < numFrom; i++) {
			float distance = FlatDist2(RAILNETWORK->GetNode(from[i])->Position, position3);
			if (nearest < 0 || nearestDistance > distance) {
				nearestDistance = distance;
				nearest = from[i];
				nearestList = 0;
			}
		}
		for (i = 0; i < numTo; i++) {
			float distance = FlatDist2(RAILNETWORK->GetNode(to[i])->Position, position3);
			if (nearest < 0 || nearestDistance > distance) {
				nearestDistance = distance;
				nearest = to[i];
				nearestList = 1;
			}
		}
		const Vector3 &direction = RAILNETWORK->GetNode(nearest)->Direction;
		if (nearestList == 0) {
			for (i = 0; i < numFrom; i++) {
				if (RAILNETWORK->GetNode(from[i])->Direction.Dot(direction) < 0.8f) {
					RemoveNode(from, numFrom, i);
					numFrom--;
					i--;
				}
			}
			AddSpheresFromSrcNodesToDestNodes(segment, skipFirst, false, road, from, numFrom, to, numTo, speed);
		} else {
			for (i = 0; i < numTo; i++) {
				if (RAILNETWORK->GetNode(to[i])->Direction.Dot(direction) < 0.8f) {
					RemoveNode(to, numTo, i);
					numTo--;
					i--;
				}
			}
			AddSpheresFromSrcNodesToDestNodes(segment, skipFirst, false, road, to, numTo, from, numFrom, speed);
		}
	} else
		AddSpheresFromSrcNodesToDestNodes(segment, skipFirst, singleRail, road, from, numFrom, to, numTo, speed);
}

// 0x004AC2D0
void aiSteerSource::AddSpheresBetween(int segment, bool skipFirst, bool sort, const Vector2 &position, aiRoad *previous, aiRoad *road,
	aiRoad *next, float speed)
{
	unsigned short from[12];
	unsigned short to[12];
	int numFrom = FindSharedNodes(previous, road, from, 12);
	int numTo = FindSharedNodes(road, next, to, 12);
	AddRoadSpheres(segment, road, skipFirst, false, sort, position, numFrom, from, numTo, to, speed);
}


// 0x004AC350
void aiSteerSource::AddFirstSpheres(int segment, aiRoad *road, aiRoad *next, float speed)
{
	unsigned short from[12];
	unsigned short to[12];
	int numTo = FindSharedNodes(road, next, to, 12);
	int numFrom = numTo;
	if (!FindNodesOnOtherEnd(road, numTo, to, from)) {
		for (int i = 0; i < numFrom; i++) {
			if (from[i] == 0xffff) {
				RemoveNode(from, numFrom, i);
				numFrom--;
				i--;
			}
		}
	}
	Vector2 position;
	position.Set(0.0f, 0.0f);
	AddRoadSpheres(segment, road, false, true, false, position, numFrom, from, numTo, to, speed);
}

// 0x004AC410
void aiSteerSource::AddFreewaySpheres(int segment, bool skipFirst, aiRoad *road, const aiSteerPlace &place)
{
	int i;
	int count;
	for (i = 0, count = 0; i < road->NumNeighbors && count < 2; i++) {
		if (RAILNETWORK->GetRoad(road->Neighbors[i])->Type == aiRoad::TYPE_FREEWAY)
			count++;
	}
	if (count > 2) {
		Errorf("unhandled freeway, too many neighbors");
		return;
	}
	if (count < 2) {
		Errorf("unhandled freeway, too few neighbors");
		return;
	}
	aiRoad *neighbors[2];
	int j;
	for (i = 0, j = 0; i < road->NumNeighbors && j < 2; i++) {
		neighbors[j] = RAILNETWORK->GetRoad(road->Neighbors[i]);
		if (neighbors[j]->Type == aiRoad::TYPE_FREEWAY)
			j++;
	}
	if (j == 2)
		AddSpheresBetween(segment, skipFirst, true, place.Center, neighbors[0], road, neighbors[1], -1.0f);
}

// 0x004AC510
aiSteerSource::aiSteerSource()
{
#line 200 "steersource.cpp"
	PathFind = NEW aiPathFind;
	PathFind->Init(Segments, FoundSegments, OtherSegments, MaxSegments);
	Reset();
}

// 0x004AC590
aiSteerSource::~aiSteerSource()
{
	delete PathFind;
}

// 0x004AC5C0
void aiSteerSource::Start()
{
	if (CurrentSegment < 0 && LastSegment >= 0) {
		CurrentSegment = 0;
		Segments[0].Advance();
		while (Segments[CurrentSegment].GetCurrent() < 0) {
			if (CurrentSegment >= LastSegment)
				break;
			AdvanceSegment();
			Segments[CurrentSegment].Advance();
		}
	}
}

// Goes on to the sphere that is nearest to the position.
// 0x004AC640
void aiSteerSource::FUN_004ac640(const Vector3 &position)
{
	float nearestDistance = FLT_MAX;
	int nearest = -1;
	for (int i = 0; i < NumSpheres - 1; i++) {
		aiSteerPlace place = Spheres[i].GetPlace();
		Vector3 start;
		start.Set(place.Center.x, 0.0f, place.Center.y);
		aiSteerPlace nextPlace = Spheres[i + 1].GetPlace();
		Vector3 dir;
		dir.x = nextPlace.Center.x - place.Center.x;
		dir.y = 0.0f;
		dir.z = nextPlace.Center.y - place.Center.y;
		float distance = FUN_00610790(start, dir, position);
		Vector3 offset;
		offset.Subtract(start, position);
		float radius = Spheres[i].GetPlace().LeftRadius + 0.5f;
		if (offset.Mag2() < radius * radius)
			distance = 0.0f;
		if (distance < nearestDistance) {
			nearestDistance = distance;
			nearest = i;
		}
	}
	for (; nearest > 0; nearest--)
		AdvanceSS();
	GetCurSS()->Unknown1B = true;
}

// 0x004AC7E0
void aiSteerSource::AddSpheresForSegment(int index, bool skipFirst, float speed)
{
	if (DebugSteerSource)
		Displayf("AddSpheresForSegment - seg %d, numSS %d", index, NumSpheres);
	Segments[index].Begin(FirstSphere + NumSpheres);
	if (Segments[index].Type == aiSteerSegment::TYPE_SHORTCUT) {
		AddShortcutSpheres(index);
		return;
	}
	aiRoad *road = Segments[index].GetRoad();
	if (!road) {
		if (DebugSteerSource)
			Displayf("aiStateDrive:AddSpheresForSegment - phantom intersection");
		return;
	}
	if (DebugSteerSource)
		Displayf("  - road %s", road->Name);
	if (road->Type == aiRoad::TYPE_INTERSECTION) {
		AddIntersectionSphere(index);
	} else if (road->Type == aiRoad::TYPE_ROAD) {
		aiRoad *next = Segments[index + 1].GetRoad();
		aiRoad *previous = index > 0 ? Segments[index - 1].GetRoad() : 0;
		if (previous) {
			Vector2 position;
			position.Set(0.0f, 0.0f);
			AddSpheresBetween(index, skipFirst, false, position, previous, road, next, speed);
		} else {
			AddFirstSpheres(index, road, next, speed);
		}
	} else if (road->Type == aiRoad::TYPE_FREEWAY) {
		AddFreewaySpheres(index, skipFirst, road, Spheres[NumSpheres - 1].GetPlace());
	} else {
		Quitf("aiStateDrive::AddSpheresForSegment - unknown road type");
	}
}

// 0x004AC980
void aiSteerSource::AddIntersection(aiRoad *road, aiShortcut *shortcut, float speed, bool unknown00)
{
	if (shortcut) {
		LastSegment++;
		Segments[LastSegment].SetShortcut(shortcut);
		LastSegment++;
		if (road)
			Segments[LastSegment].SetRoad(road, speed, unknown00);
		else
			Segments[LastSegment].SetUnknownRoad();
		Intersections[NumIntersections] = LastSegment;
	} else if (NumIntersections > 0) {
		aiRoad *from = Segments[Intersections[NumIntersections - 1]].GetRoad();
		Intersections[NumIntersections] = FindRoads(from, road, speed, unknown00, LastSegment);
		LastSegment = Intersections[NumIntersections];
	} else {
		if (road)
			Segments[0].SetRoad(road, speed, unknown00);
		else
			Segments[0].SetUnknownRoad();
		Intersections[0] = 0;
		CurrentSegment = 0;
		LastSegment = 0;
	}
	NumIntersections++;
	if (NumIntersections == 1) {
		AddSpheresForSegment(0, false, speed);
		Segments[0].Advance();
	} else {
		int first = Intersections[NumIntersections - 2] + 1;
		for (int i = first; i <= LastSegment; i++) {
			bool skipFirst = i == first && Segments[i - 1].GetRoad() && Segments[i - 1].GetRoad()->Type == aiRoad::TYPE_INTERSECTION;
			AddSpheresForSegment(i, skipFirst, speed);
		}
	}
	if (NumIntersections == 2 && (Segments[0].Type != aiSteerSegment::TYPE_ROAD || !Segments[0].Road)) {
		AdvanceSegment();
		if (!Segments[CurrentSegment].Advance()) {
			AdvanceSegment();
			Segments[CurrentSegment].Advance();
		}
	}
}

// 0x004ACB80
void aiSteerSource::AddSegment(const aiSteerSegment &segment)
{
	if (segment.Type == aiSteerSegment::TYPE_SHORTCUT)
		return;
	aiRoad *road = segment.GetRoad();
	aiRoad *last = LastSegment >= 0 ? Segments[LastSegment].GetRoad() : 0;
	aiRoad *beforeLast = LastSegment >= 1 ? Segments[LastSegment - 1].GetRoad() : 0;
	LastSegment++;
	if (LastSegment == 0 && !road->IsIntersection()) {
		Segments[0].SetUnknownRoad();
		Intersections[NumIntersections] = LastSegment;
		LastSegment = 1;
		NumIntersections++;
	} else if (road->IsIntersection()) {
		Intersections[NumIntersections] = LastSegment;
		NumIntersections++;
	}
	Segments[LastSegment].Copy(segment);
	if (last) {
		if (last->Type == aiRoad::TYPE_ROAD) {
			AddSpheresForSegment(LastSegment - 1, beforeLast ? beforeLast->IsIntersection() : false, 250.0f * MPH);
		} else if (last->Type == aiRoad::TYPE_FREEWAY) {
			AddSpheresForSegment(LastSegment - 1, beforeLast ? beforeLast->IsIntersection() : false, 250.0f * MPH);
			return;
		}
	}
	if (road->IsIntersection())
		AddSpheresForSegment(LastSegment, last && last->IsIntersection(), 250.0f * MPH);
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void aiSteerSegment::FUN_005c3560()
{
}

// 0x005C3560
void aiSteerSource::FUN_005c3560()
{
}
