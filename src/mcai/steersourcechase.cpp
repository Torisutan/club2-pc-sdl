// UpdateRoadPath and FindBoundingRoad are in the messages of the exe. The file name and the other names are ours.
#include "mcai/steersources.h"
#include "mcai/railnetwork.h"
#include "mcai/shortcut.h"
#include "mcai/pathfind.h"
#include "mcgame/racemgr.h"
#include "core/output.h"
#include <float.h>


// 0x004C2F10
aiSteerSourceChase::aiSteerSourceChase() : HasTarget(false)
{
	Position.Zero();
	Target.Zero();
	From = 0;
	To = 0;
	Unknown501 = false;
	Unknown50C = 0;
	LastShortcut = 0;
	NextShortcut = 0;
	Unknown500 = true;
}

// 0x004C2F80
aiSteerSourceChase::~aiSteerSourceChase()
{
}

// 0x004C2F90
void aiSteerSourceChase::Clear()
{
	Unknown50C = 0;
	LastShortcut = 0;
	NextShortcut = 0;
}

// 0x004C2FB0
void aiSteerSourceChase::SetTarget(const Vector3 &position, const Vector3 &direction, const Vector3 &target)
{
	Position.Set(position);
	Direction.Set(direction);
	Target.Set(target);
	From = 0;
	To = 0;
	HasTarget = true;
	if (Direction.Length2() > 0.01f)
		Direction.Normalize();
}

// 0x004C3060
void aiSteerSourceChase::SetTarget(const Vector3 &position, const Vector3 &direction, aiRoad *from, aiRoad *to)
{
	Position.Set(position);
	Direction.Set(direction);
	From = from;
	To = to;
	Target.x = from->Center.x;
	Target.y = 0.0f;
	Target.z = from->Center.y;
	HasTarget = true;
	if (Direction.Length2() > 0.01f)
		Direction.Normalize();
}

// If a shortcut brings the car nearer to the target by more than half of its length.
// 0x004C3110
bool aiSteerSourceChase::IsShortcutWorth(const Vector2 &target, const aiRoad *from, const aiRoad *to, float length) const
{
	float fromDistance = from->Center.Dist(target);
	float toDistance = to->Center.Dist(target);
	if ((fromDistance - toDistance) / length > 0.5f)
		return true;
	return false;
}


// 0x004C3180
aiRoad *FindBoundingRoad(const aiRoad *isect, const aiRoad *road)
{
	aiRoad *found = 0;
	for (int i = 0; i < isect->NumNeighbors; i++) {
		aiRoad *neighbor = RAILNETWORK->GetRoad(isect->Neighbors[i]);
		if (neighbor != road && neighbor->Type != aiRoad::TYPE_FREEWAY) {
			if (found)
				Errorf("FindBoundingRoad - found >=2 bounding roads (%d %d)", RAILNETWORK->GetIndex(found), RAILNETWORK->GetIndex(neighbor));
			found = neighbor;
		}
	}
	return found;
}

// 0x004C3270
void aiSteerSourceChase::AddTarget()
{
	if (!From) {
		FUN_005c3560();
		LastSegment++;
		Segments[LastSegment].SetUnknownRoad();
		Intersections[NumIntersections++] = LastSegment;
		Segments[LastSegment].Begin(FirstSphere + NumSpheres);
		Vector2 center;
		center.x = Target.x;
		center.y = Target.z;
		aiSteerSphere sphere;
		sphere.Set(center, 5.0f, -1.0f, true, 1);
		AddSphere(LastSegment, sphere);
		Segments[LastSegment].FUN_005c3560();
		FUN_005c3560();
	}
}


extern aiSteerSegment FoundSegments[aiSteerSource::MaxSegments];	// 0x00698718

extern aiSteerSegment OtherSegments[aiSteerSource::MaxSegments];	// 0x00698BC0

static bool DebugRoadPath;                               // 0x00699345

inline const char *GetName(const aiRoad *road) { return road->Name; }

inline void SetFlat(Vector2 &out, const Vector3 &v)
{
	out.x = v.x;
	out.y = v.z;
}

inline void SetPlace(aiSteerSegment &segment, float x, float y, float radius)
{
	aiSteerPlace place;
	place.Center.Set(x, y);
	place.Direction.Set(1.0f, 0.0f);
	place.LeftRadius = radius;
	place.RightRadius = radius;
	segment.Place = place;
}

// 0x004C3380
bool aiSteerSourceChase::UpdateRoadPath()
{
	enum { MaxRoads = 5, NO_ROAD = 0xffff };

	mcRaceBase *race = RACEMGR->Race;
	aiSteerSource::Reset();
	if (DebugRoadPath) {
		Displayf("UpdateRoadPath -------------------------");
		Displayf("UpdateRoadPath - start point (%f,%f)", Position.x, Position.z);
		if (From)
			Displayf("UpdateRoadPath - dest isect %d, '%s'", RAILNETWORK->GetIndex(From), GetName(From));
		else
			Displayf("UpdateRoadPath - dest point (%f,%f)", Target.x, Target.z);
	}
	if (!HasTarget)
		return false;

	int i;
	aiSteerSegment shortcutSegment;
	unsigned short last;
	Vector2 target;
	if (From) {
		last = (unsigned short)RAILNETWORK->GetIndex(From);
		target.x = From->Center.x;
		target.y = From->Center.y;
	} else {
		last = RAILNETWORK->GetRouter()->FindRoad(Target, false, false, FLT_MAX);
		SetFlat(target, Target);
	}
	if (last == NO_ROAD)
		return false;

	unsigned short first, second, third;
	bool found;
	if (Unknown500)
		found = RAILNETWORK->GetRouter()->FindFirstRoads(Position, last, first, second, third);
	else
		found = RAILNETWORK->GetRouter()->FindFirstRoads(Position, Direction, last, first, second, third);

	aiShortcut *shortcut = 0;
	if (LastShortcut) {
		int destination = LastShortcut->DestinationIntersection;
		Vector2 position;
		SetFlat(position, Position);
		float distance = RAILNETWORK->GetRoad(destination)->Center.Dist(position);
		if (destination == first || distance < RAILNETWORK->GetRoad(destination)->GetRadius() * 1.2f + 1.0f)
			LastShortcut = 0;
		shortcut = LastShortcut;
	} else if (NextShortcut && NextShortcut->SourceIntersection == first) {
		shortcut = NextShortcut;
	}
	LastShortcut = shortcut;
	if (shortcut) {
		first = (unsigned short)shortcut->DestinationIntersection;
		found = RAILNETWORK->GetRouter()->FindNextRoads(first, last, second, third);
	}

	bool sameRoad = false;
	bool isThere = false;
	if (!found) {
		if (first == NO_ROAD)
			return false;
		aiRoad *road = RAILNETWORK->GetRoad(first);
		if (!road || road->Type == aiRoad::TYPE_INTERSECTION || From || shortcut)
			return false;
		Vector3 end(target.x, 0.0f, target.y);
		aiRoad *from = RAILNETWORK->FindNearestNeighbor(road, Position, false);
		aiRoad *to = RAILNETWORK->FindNearestNeighbor(road, end, false);
		if (from && from != to) {
			second = first;
			first = (unsigned short)RAILNETWORK->GetIndex(from);
			third = (unsigned short)RAILNETWORK->GetIndex(to);
			sameRoad = true;
		} else {
			isThere = true;
		}
	}

	if (!isThere) {
		bool isComplete = false;
		aiRoad *roads[MaxRoads];
		roads[0] = first != NO_ROAD ? RAILNETWORK->GetRoad(first) : 0;
		roads[1] = second != NO_ROAD ? RAILNETWORK->GetRoad(second) : 0;
		roads[2] = third != NO_ROAD ? RAILNETWORK->GetRoad(third) : 0;
		if (!roads[0]) {
			Errorf("routerReturn==true, but roadList[0]==NULL");
			return false;
		}
		if (!roads[1])
			roads[1] = 0;
		second = third;
		for (i = 3; i < MaxRoads; i++) {
			first = second;
			if (second != NO_ROAD && !sameRoad)
				second = RAILNETWORK->GetRouter()->FindNextRoad(second, last);
			else
				second = NO_ROAD;
			roads[i] = second != NO_ROAD ? RAILNETWORK->GetRoad(second) : 0;
			if (!roads[i])
				isComplete = true;
		}
		if (DebugRoadPath) {
			for (i = 0; i < MaxRoads; i++) {
				if (!roads[i])
					break;
				Displayf("pre-PF UpdateRoadPath - path %d, road %d (%s)", i, RAILNETWORK->GetIndex(roads[i]), GetName(roads[i]));
			}
		}
		for (i = 0; i < MaxRoads; i++) {
			if (!roads[i])
				break;
			if (roads[i]->Type == aiRoad::TYPE_FREEWAY)
				roads[i] = 0;
		}

		bool hasTo = false;
		if (To) {
			for (i = 0; i < MaxRoads; i++) {
				if (!roads[i])
					break;
				if (roads[i] == To && i < MaxRoads - 1) {
					roads[i + 1] = 0;
					hasTo = true;
				}
			}
			if (!hasTo) {
				aiSteerSegment segments[MaxSegments];
				aiPathFind pathFind;
				pathFind.Init(segments, FoundSegments, OtherSegments, MaxSegments);
				segments[0].SetRoad(From, -1.0f, false);
				int count = pathFind.CalcRoadList(From, To, -1.0f, false, 0, false, false);
				for (i = 0; i < MaxRoads; i++) {
					if (!roads[i])
						break;
					for (int j = 0; j < count; j++) {
						if (segments[j].GetRoad() == roads[i] && i < MaxRoads - 1)
							roads[i + 1] = 0;
					}
				}
			}
		}

		shortcutSegment.Clear();
		if (Unknown501 && !To) {
			for (i = 0; i < MaxRoads; i++) {
				if (!roads[i])
					break;
				if (roads[i]->Type == aiRoad::TYPE_INTERSECTION) {
					int index = RAILNETWORK->GetIndex(roads[i]);
					aiShortcut *shortcuts[5];
					int count = race->FindShortcuts(index, 5, shortcuts);
					for (int j = 0; j < count; j++) {
						if (shortcutSegment.GetShortcut())
							break;
						aiShortcut *candidate = shortcuts[j];
						if (IsShortcutWorth(target, roads[i], RAILNETWORK->GetRoad(candidate->DestinationIntersection), candidate->Length)) {
							if (shortcut && shortcut->DestinationIntersection == index) {
								Displayf("reject becuase of doubleback");
							} else {
								for (int k = i + 1; k < MaxRoads; k++)
									roads[k] = 0;
								shortcutSegment.SetShortcut(candidate);
							}
						}
					}
				}
			}
		}

		aiRoad *bounding = 0;
		if (roads[0] && roads[0]->Type == aiRoad::TYPE_ROAD && roads[1])
			bounding = FindBoundingRoad(roads[0], roads[1]);
		aiSteerSegment segment;
		if (bounding) {
			if (bounding->Type == aiRoad::TYPE_INTERSECTION)
				segment.SetRoad(bounding, -1.0f, false);
			else if (bounding->Type == aiRoad::TYPE_ROAD)
				segment.SetRoad(bounding);
			AddSegment(segment);
		}
		for (i = 0; i < MaxRoads; i++) {
			aiRoad *road = roads[i];
			if (!road || !HasRoom())
				break;
			if (i == 0 && shortcut) {
				aiRoad *source = RAILNETWORK->GetRoad(shortcut->SourceIntersection);
				AddIntersection(source, 0, -1.0f, false);
				AddIntersection(roads[0], shortcut, -1.0f, false);
			} else {
				if (road->Type == aiRoad::TYPE_INTERSECTION) {
					segment.SetRoad(road, -1.0f, false);
					if (!From && (i == MaxRoads - 1 || !roads[i + 1]) && last == RAILNETWORK->GetIndex(road)) {
						SetPlace(segment, Target.x, Target.z, 5.0f);
					}
				} else if (road->IsNode()) {
					segment.SetRoad(road);
				} else if (road->Type == aiRoad::TYPE_ROAD || road->Type == aiRoad::TYPE_RAILROAD) {
					segment.SetRoad(road);
				}
				if (DebugRoadPath)
					Displayf("AddSegment - '%s' %d", GetName(segment.GetRoad()), RAILNETWORK->GetIndex(segment.GetRoad()));
				AddSegment(segment);
			}
		}
		if (To) {
			if (isComplete && HasRoom() && !hasTo) {
				segment.SetRoad(To, -1.0f, false);
				AddSegment(segment);
			}
		} else if (shortcutSegment.GetShortcut()) {
			NextShortcut = shortcutSegment.GetShortcut();
			if (HasRoom()) {
				aiRoad *destination = RAILNETWORK->GetRoad(shortcutSegment.GetShortcut()->DestinationIntersection);
				AddIntersection(destination, shortcutSegment.GetShortcut(), -1.0f, false);
			}
		} else {
			NextShortcut = 0;
		}
	}

	if (NumSpheres == 0)
		aiSteerSource::Reset();
	if (HasRoom())
		AddTarget();
	bool isFound = false;
	if (NumSpheres > 0) {
		Start();
		FUN_004ac640(Position);
		isFound = true;
	}
	FUN_005c3560();
	return isFound;
}

// 0x004C3E80
void aiSteerSourceChase::Reset()
{
	aiSteerSource::Reset();
	UpdateRoadPath();
}
