// The file name, the class name and those of the other ai classes are from texts in the exe; the names of the methods are ours.
#include "mcai/railnetwork.h"

#include <float.h>
#include <math.h>
#include <string.h>

#include "core/new.h"
#include "core/output.h"
#include "mcai/feedroadmanager.h"
#include "mcai/trafficcontrol.h"
#include "mcai/trafficlight.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"


aiRailNetwork *RAILNETWORK;                              // 0x0069C7D0
bool Unknown0069C7D4;
static int TrafficDensity = 30;                          // 0x00662D80, percent

// 0x004F9CA0
static float GetSpeedLimit(float curvature, float curveLimit, float limit)
{
	if (curvature > 0.05f)
		return curveLimit;
	if (curvature < 0.001f)
		return limit;
	return (limit - curveLimit) * (0.05f - curvature) * (1.0f / (0.05f - 0.001f)) + curveLimit;
}

// 0x004F9CF0
void aiRailNetwork::SetSpeedLimits(const aiRoad *road, float curveLimit, float limit)
{
	for (int i = 0; i < road->NumRails; i++) {
		aiRail *rail = GetRail(road->Rails[i]);
		const aiRailNode *end = GetNode(rail->EndNode);
		const aiRailNode *start = GetNode(rail->StartNode);
		float curvature = (1.0f - start->Direction.Dot(end->Direction)) / (rail->Length * 0.2f);
		rail->SpeedLimit = (short)(GetSpeedLimit(curvature, curveLimit, limit) * 10.0f);
	}
}

// 0x004F9DB0
void aiRailNetwork::CreateObstacles()
{
	Vector2 min(0.0f, 0.0f);
	Vector2 max(1.0f, 1.0f);
	for (short i = 0; i < NumNodes; i++) {
		if (Nodes[i].Position.x < min.x)
			min.x = Nodes[i].Position.x;
		if (Nodes[i].Position.x > max.x)
			max.x = Nodes[i].Position.x;
		if (Nodes[i].Position.z < min.y)
			min.y = Nodes[i].Position.z;
		if (Nodes[i].Position.z > max.y)
			max.y = Nodes[i].Position.z;
	}
	if (!Obstacles)
		Obstacles = NEW aiObstacleGrid;
	Obstacles->Init(min, max);
}

// 0x004F9E80
aiRoad *aiRailNetwork::GetRoad(int index)
{
	return &Roads[index];
}

// 0x004F9E90
aiTrafficLight *aiRailNetwork::GetTrafficLight(int index)
{
	return &TrafficLights[index];
}

// 0x004F9EA0
aiTrafficControl *aiRailNetwork::GetTrafficControl(int index)
{
	return &TrafficControls[index];
}

// 0x004F9EB0
aiRail *aiRailNetwork::GetRails(int node, unsigned short &count)
{
	count = Nodes[node].NumRails;
	return &Rails[Nodes[node].FirstRail];
}

// 0x004F9EE0
int aiRailNetwork::FindRail(const Vector3 &position)
{
	int nearest = -1;
	unsigned short roads[8];
	int numRoads = Router->FindRoads(position, roads, 8);
	float nearestDistance2 = FLT_MAX;
	for (int i = 0; i < numRoads; i++) {
		const aiRoad *road = &Roads[roads[i]];
		for (int j = 0; j < road->NumRails; j++) {
			int index = road->Rails[j];
			const aiRail *rail = &Rails[index];
			const Vector3 &start = Nodes[rail->StartNode].Position;
			const Vector3 &end = Nodes[rail->EndNode].Position;
			Vector3 direction(end);
			direction.Subtract(start);
			Vector3 fromStart;
			fromStart.Subtract(position, start);
			float distance2;
			if (fromStart.FlatDot(direction) < 0.0f) {
				distance2 = position.Dist2(start);
			} else {
				Vector3 fromEnd;
				fromEnd.Subtract(position, end);
				if (fromEnd.FlatDot(direction) > 0.0f) {
					distance2 = position.Dist2(end);
				} else {
					direction.InvScale(rail->Length * 0.1f);
					Vector3 way;
					way.Subtract(position, start);
					float side = direction.CrossY(way);
					distance2 = side * side;
				}
			}
			if (distance2 < nearestDistance2) {
				nearestDistance2 = distance2;
				nearest = index;
			}
		}
	}
	return nearest;
}

// 0x004FA0F0
float aiRailNetwork::GetDistance(int index, const Vector3 &position)
{
	const aiRail *rail = &Rails[index];
	const Vector3 &start = Nodes[rail->StartNode].Position;
	const Vector3 &end = Nodes[rail->EndNode].Position;
	Vector3 direction(end);
	direction.Subtract(start);
	Vector3 fromStart;
	fromStart.Subtract(position, start);
	if (fromStart.FlatDot(direction) < 0.0f)
		return position.Dist2(start);
	Vector3 fromEnd;
	fromEnd.Subtract(position, end);
	if (fromEnd.FlatDot(direction) > 0.0f)
		return position.Dist(end);
	direction.InvScale(rail->Length * 0.1f);
	return direction.CrossY(position - start);
}

// 0x004FA230
void aiRailNetwork::SetWait(int node, bool wait)
{
	if (wait)
		Nodes[node].Flags |= aiRailNode::FLAG_WAIT;
	else
		Nodes[node].Flags &= ~aiRailNode::FLAG_WAIT;
}

// 0x004FA270
void aiRailNetwork::Reset()
{
	int i;
	for (i = 0; i < NumTrafficControls; i++)
		TrafficControls[i].Init();
	for (i = 0; i < NumWaitNodes; i++)
		WaitNodes[i].Reset();
	for (i = 0; i < NumRails; i++)
		Rails[i].Occupied.Value = 0;
	for (i = 0; i < NumRoads; i++)
		Roads[i].Reset();
	Unknown64 = 0;
	FeedRoads->Reset();
}

// 0x004FA310
bool aiRailNetwork::IsNeighbor(const aiRoad *road, const aiRoad *other)
{
	int index = other - Roads;
	int count = road->NumNeighbors;
	for (int i = 0; i < count; i++) {
		if (index == road->Neighbors[i])
			return true;
	}
	return false;
}

// 0x004FA360
bool aiRailNetwork::FindConnection(const aiRoad *from, const aiRoad *to, int *index)
{
	for (int i = 0, count = from->NumRails; i < count; i++) {
		const aiRail *rail = &Rails[from->Rails[i]];
		if (rail->Flags & aiRail::FLAG_SIDEWALK)
			continue;
		for (int j = 0, otherCount = to->NumRails; j < otherCount; j++) {
			const aiRail *other = &Rails[to->Rails[j]];
			if (rail->EndNode == other->StartNode) {
				*index = i;
				return true;
			}
			if (rail->StartNode == other->EndNode) {
				*index = i;
				return true;
			}
		}
	}
	return false;
}

// 0x004FA440
float aiRailNetwork::GetDistance(const aiRoad *road, const Vector3 &position, bool sidewalks)
{
	float nearest = FLT_MAX;
	int count = road->NumRails;
	for (int i = 0; i < count; i++) {
		unsigned short index = road->Rails[i];
		const aiRail *rail = RAILNETWORK->GetRail(index);
		if (rail->Flags & aiRail::FLAG_SIDEWALK && !sidewalks)
			continue;
		float distance = GetDistance(index, position);
		if (distance < nearest)
			nearest = distance;
	}
	return nearest;
}

// 0x004FA4C0
aiRoad *aiRailNetwork::FindNearestNeighbor(const aiRoad *road, const Vector3 &position, bool sidewalks)
{
	float nearestDistance = FLT_MAX;
	aiRoad *nearest = 0;
	int count = road->NumNeighbors;
	for (int i = 0; i < count; i++) {
		aiRoad *neighbor = GetRoad(road->Neighbors[i]);
		float distance = GetDistance(neighbor, position, sidewalks);
		if (distance < nearestDistance) {
			nearestDistance = distance;
			nearest = neighbor;
		}
	}
	return nearest;
}

// 0x004FA550
float FindLineDistance(const Vector3 &start, const Vector3 &end, const Vector3 &position, bool beforeStart, bool afterEnd)
{
	Vector3 direction = end;
	direction.Subtract(start);
	float part = FUN_00610830(start, direction, position);
	if (part < 0.0f) {
		if (!beforeStart || !(fabsf(position.y - start.y) < 3.0f))
			return FLT_MAX;
		return start.FlatDist(position);
	}
	if (part > 1.0f) {
		if (!afterEnd || !(fabsf(position.y - end.y) < 3.0f))
			return FLT_MAX;
		return end.FlatDist(position);
	}
	if (fabsf(position.y - Lerp(part, start.y, end.y)) > 3.0f)
		return FLT_MAX;
	direction.Normalize();
	Vector3 fromStart;
	fromStart.Subtract(position, start);
	return fabsf(direction.CrossY(fromStart));
}


// 0x004FA680
void aiRailNetwork::GetCurve(const aiRail *rail, Vector3 &a, Vector3 &b)
{
	const aiRailNode *start = RAILNETWORK->GetNode(rail->StartNode);
	const aiRailNode *end = RAILNETWORK->GetNode(rail->EndNode);
	float length = rail->Length * 0.1f;
	Vector3 startDirection;
	startDirection.Scale(start->Direction, length);
	Vector3 endDirection;
	endDirection.Scale(end->Direction, length);
	a.x = ((start->Position.x * 2.0f - end->Position.x * 2.0f) + endDirection.x) + startDirection.x;
	a.y = ((start->Position.y * 2.0f - end->Position.y * 2.0f) + endDirection.y) + startDirection.y;
	a.z = ((start->Position.z * 2.0f - end->Position.z * 2.0f) + endDirection.z) + startDirection.z;
	b.x = end->Position.x * 3.0f - start->Position.x * 3.0f - startDirection.x * 2.0f - endDirection.x;
	b.y = ((end->Position.y * 3.0f - start->Position.y * 3.0f) - startDirection.y * 2.0f) - endDirection.y;
	b.z = end->Position.z * 3.0f - start->Position.z * 3.0f - startDirection.z * 2.0f - endDirection.z;
}

// 0x004FA7A0
void aiRailNetwork::LimitTrafficDensity()
{
	float density = TrafficDensity * 0.01f;
	int count = NumRoads;
	for (int i = 0; i < count; i++)
		RAILNETWORK->GetRoad(i)->LimitTrafficDensity(density);
}

// 0x004FA7E0
void aiRailNetwork::SetTrafficDensity(int percent)
{
	TrafficDensity = percent;
	LimitTrafficDensity();
}


static float FreewayCurveLimit = 20.1168f;               // 0x00662D84, 45 mph

static float FreewayLimit = 33.528f;                     // 0x00662D88, 75 mph

static float RoadCurveLimit = 8.9408f;                   // 0x00662D8C, 20 mph

static float RoadLimit = 20.1168f;                       // 0x00662D90, 45 mph

float GetSpeedLimit(float curvature, float curveLimit, float limit);	// 0x004F9CA0, static in src/

// 0x004FA800
void aiRailNetwork::InitRails()
{
	for (int i = 0; i < NumRails; i++) {
		const aiRailNode *start = GetNode(Rails[i].StartNode);
		const aiRailNode *end = GetNode(Rails[i].EndNode);
		Rails[i].Length = (short)(start->Position.Dist(end->Position) * 10.0f);
		if (Rails[i].Length > 0) {
			float curvature = (1.0f - start->Direction.Dot(end->Direction)) / (Rails[i].Length * 0.2f);
			if (GetRoad(Rails[i].Road)->Type == aiRoad::TYPE_FREEWAY)
				Rails[i].SpeedLimit = (short)(GetSpeedLimit(curvature, FreewayCurveLimit, FreewayLimit) * 10.0f);
			else
				Rails[i].SpeedLimit = (short)(GetSpeedLimit(curvature, RoadCurveLimit, RoadLimit) * 10.0f);
		} else {
			Warningf("Length of Rail %d is Very Small, Fix it ", i);
			Rails[i].SpeedLimit = 0;
		}
		if (fabsf(start->Direction.y) < 0.1f && fabsf(end->Direction.y) < 0.1f && fabsf(start->Position.y - end->Position.y) < 0.1f)
			Rails[i].Flags |= aiRail::FLAG_FLAT;
	}
	for (int i = 0; i < NumRoads; i++) {
		float limit = RoadLimit;
		float curveLimit = RoadCurveLimit;
		const aiRoad *road = RAILNETWORK->GetRoad(i);
		if (road->Type == aiRoad::TYPE_FREEWAY) {
			curveLimit = FreewayCurveLimit;
			limit = FreewayLimit;
		} else {
			bool nearFreeway = false;
			int count = road->NumNeighbors;
			for (int j = 0; j < count; j++) {
				if (GetRoad(road->Neighbors[j])->Type == aiRoad::TYPE_FREEWAY)
					nearFreeway = true;
			}
			if (nearFreeway) {
				curveLimit = (RoadCurveLimit + FreewayCurveLimit) * 0.5f;
				limit = (RoadLimit + FreewayLimit) * 0.5f;
			}
		}
		SetSpeedLimits(road, curveLimit, limit);
	}
}

// 0x004FAA80
void aiRailNetwork::GetPosition(const aiRail *rail, float part, Vector3 &position)
{
	Vector3 a, b;
	GetCurve(rail, a, b);
	const aiRailNode *start = GetNode(rail->StartNode);
	position.x = ((a.x * part + b.x) * part + rail->Length * start->Direction.x * 0.1f) * part + start->Position.x;
	position.y = ((a.y * part + b.y) * part + rail->Length * start->Direction.y * 0.1f) * part + start->Position.y;
	position.z = ((a.z * part + b.z) * part + rail->Length * start->Direction.z * 0.1f) * part + start->Position.z;
}

// 0x004FAB50
void aiRailNetwork::GetFlatPosition(const aiRail *rail, float part, Vector3 &position)
{
	Vector3 a, b;
	GetCurve(rail, a, b);
	const aiRailNode *start = GetNode(rail->StartNode);
	position.x = ((a.x * part + b.x) * part + rail->Length * start->Direction.x * 0.1f) * part + start->Position.x;
	position.z = ((a.z * part + b.z) * part + rail->Length * start->Direction.z * 0.1f) * part + start->Position.z;
	position.y = 0.0f;
}

// 0x004FABF0
void aiRailNetwork::GetDirection(const aiRail *rail, float part, Vector3 &direction)
{
	Vector3 a, b;
	GetCurve(rail, a, b);
	const aiRailNode *start = GetNode(rail->StartNode);
	direction.x = (a.x * part + b.x * (2.0f / 3.0f)) * part * 3.0f + rail->Length * start->Direction.x * 0.1f;
	direction.y = 0.0f;
	direction.z = (a.z * part + b.z * (2.0f / 3.0f)) * part * 3.0f + rail->Length * start->Direction.z * 0.1f;
}

// 0x004FACA0
float aiRailNetwork::FindPart(int index, const Vector3 &position)
{
	const aiRail *rail = &Rails[index];
	Vector3 a, b;
	GetCurve(rail, a, b);
	const aiRailNode *start = GetNode(rail->StartNode);
	float length = rail->Length;
	float step = 10.0f / (length * 0.1f);
	float first = 0.0f;
	float last = 1.0f;
	float nearest = 0.0f;
	for (int i = 0; i < 4; i++) {
		float nearestDistance2 = FLT_MAX;
		for (float part = first; part <= last; part += step) {
			Vector3 place;
			place.x = ((a.x * part + b.x) * part + length * start->Direction.x * 0.1f) * part + start->Position.x;
			place.y = ((a.y * part + b.y) * part + length * start->Direction.y * 0.1f) * part + start->Position.y;
			place.z = ((a.z * part + b.z) * part + length * start->Direction.z * 0.1f) * part + start->Position.z;
			float dx = place.x - position.x;
			float dy = place.y - position.y;
			float dz = place.z - position.z;
			float distance2 = dz * dz + dy * dy + dx * dx;
			if (distance2 < nearestDistance2) {
				nearestDistance2 = distance2;
				nearest = part;
			}
		}
		step *= 0.4f;
		float range = step * 2.0f;
		first = nearest - range;
		if (first < 0.0f)
			first = 0.0f;
		last = range + nearest;
		if (last > 1.0f)
			last = 1.0f;
	}
	return nearest;
}

// 0x004FAE60
float FindRailDistance(const aiRail *rail, const Vector3 &position, bool beforeStart, bool afterEnd)
{
	const aiRailNode *start = RAILNETWORK->GetNode(rail->StartNode);
	const aiRailNode *end = RAILNETWORK->GetNode(rail->EndNode);
	return FindLineDistance(start->Position, end->Position, position, beforeStart, afterEnd);
}

// 0x004FAEA0
aiRailNetwork::aiRailNetwork()
{
	RAILNETWORK = this;
	memset(Unknown04, 0, sizeof(Unknown04));
	Flags = FLAG_LEFT_LANES;
	NumRoads = 0;
	Roads = 0;
	NumNodes = 0;
	Nodes = 0;
	NumRails = 0;
	Rails = 0;
	NumTrafficLights = 0;
	TrafficLights = 0;
	NumTrafficControls = 0;
	TrafficControls = 0;
	NumWaitNodes = 0;
	WaitNodes = 0;
	Obstacles = 0;
	Router = 0;
	Router = NEW aiRouter;

	FeedRoads = NEW FeedRoadManager(FeedRoadManager::TRAFFIC);
}

// 0x004FAF60
aiRailNetwork::~aiRailNetwork()
{
	delete Router;
	delete Obstacles;
	delete[] WaitNodes;
	delete[] TrafficControls;
	delete[] TrafficLights;
	delete[] Rails;
	delete[] Nodes;
	delete[] Roads;
	RAILNETWORK = 0;
	delete FeedRoads;
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void aiRailNetwork::Draw()
{
}
