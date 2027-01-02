// The file name is ours. It is between trafficcontrol.cpp and the functions of the feed.
#include "mcai/railneighbors.h"

#include <float.h>
#include <math.h>

#include "mcai/railnetwork.h"
#include "vector/vector4.h"


inline float GetPlaneDistance(const Vector4 &plane, const Vector3 &position)
{
	return plane.z * position.z + plane.y * position.y + plane.x * position.x - plane.w;
}

// 0x00502870
aiRailNeighbors::aiRailNeighbors()
{
	MaxDistance = 5.0f;
	Network = RAILNETWORK;
}

// 0x00502890
bool aiRailNeighbors::GetDistance(const aiRail *rail, const aiRail *other, float &distance) const
{
	distance = FLT_MAX;
	if (rail->StartNode == other->StartNode || rail->EndNode == other->EndNode)
		return false;
	float start = Network->GetNode(rail->StartNode)->Position.Dist(Network->GetNode(other->StartNode)->Position);
	float end = Network->GetNode(rail->EndNode)->Position.Dist(Network->GetNode(other->EndNode)->Position);
	if (start > MaxDistance || end > MaxDistance)
		return false;
	distance = start < end ? start : end;
	return true;
}

// 0x005029A0
void aiRailNeighbors::Find(const aiRoad *road, int index)
{
	aiRail *rail = Network->GetRail(index);
	if (rail->Flags & aiRail::FLAG_SIDEWALK)
		return;
	Vector3 start = Network->GetNode(rail->StartNode)->Position;
	Vector3 end = Network->GetNode(rail->EndNode)->Position;
	Vector3 direction;
	direction.Subtract(end, start);
	direction.Cross(Vector3(0.0f, 1.0f, 0.0f));
	Vector4 plane;
	plane.ComputePlane(start, direction);
	unsigned short left = 0xffff;
	unsigned short right = 0xffff;
	float leftDistance = FLT_MAX;
	float rightDistance = FLT_MAX;
	for (int i = 0, count = road->NumRails; i < count; i++) {
		unsigned short other = road->Rails[i];
		const aiRail *otherRail = Network->GetRail(other);
		if (other == index || otherRail->Flags & aiRail::FLAG_SIDEWALK)
			continue;
		float distance;
		if (!GetDistance(rail, otherRail, distance))
			continue;
		Vector3 otherStart = Network->GetNode(otherRail->StartNode)->Position;
		Vector3 otherEnd = Network->GetNode(otherRail->EndNode)->Position;
		float startSide = GetPlaneDistance(plane, otherStart);
		float endSide = GetPlaneDistance(plane, otherEnd);
		float endDistance = fabsf(endSide);
		float startDistance = fabsf(startSide);
		float side = startDistance < endDistance ? startDistance : endDistance;
		if (startSide < 0.0f && endSide < 0.0f && side < leftDistance) {
			leftDistance = side;
			left = other;
		}
		if (startSide > 0.0f && endSide > 0.0f && side < rightDistance) {
			rightDistance = side;
			right = other;
		}
	}
	rail->Left = left;
	rail->Right = right;
}

// 0x00502C30
void aiRailNeighbors::Find(const aiRoad *road)
{
	for (int i = 0, count = road->NumRails; i < count; i++)
		Find(road, road->Rails[i]);
}

// 0x00502C60
void aiRailNeighbors::Find()
{
	for (int i = 0; i < Network->NumRoads; i++)
		Find(Network->GetRoad(i));
}
