// The file name is ours.
#include "ph/boundterrain.h"
#include "data/resource.h"
#include "ph/intersection.h"
#include "ph/octree.h"
#include "vector/geometry.h"
#include <new.h>
#include "ph/polygon.h"
#include "vector/vector4.h"
#include <malloc.h>


float phTerrainCell::MinSize = 0.01f;                    // 0x00674384

const Vector3 phTerrainCell::SideNormals[6] = {          // 0x00674390
	Vector3(1.0f, 0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f),
	Vector3(0.0f, -1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f)
};

// 0x005CD240
bool phTerrainCell::IsInside(const Vector3 &point) const
{
	if (point.x < Min.x || point.x > Max.x || point.y < Min.y || point.y > Max.y || point.z < Min.z || point.z > Max.z)
		return false;
	return true;
}

// 0x005CD2A0
bool phTerrainCell::FindEntry(const phSegment &segment, Vector3 &position, Vector3 &normal) const
{
	int side = -1;
	float first = -1.0f;
	float last = 2.0f;
	float inverse, t;
	Vector3 delta;
	delta.Subtract(segment.EndPos, segment.StartPos);
	if (delta.x == 0.0f) {
		if (segment.StartPos.x < Min.x || segment.StartPos.x > Max.x)
			return false;
	} else {
		inverse = 1.0f / delta.x;
		if (segment.StartPos.x < segment.EndPos.x) {
			t = (Max.x - segment.StartPos.x) * inverse;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f)
				last = t;
			t = (Min.x - segment.StartPos.x) * inverse;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f) {
				side = 1;
				first = t;
			}
		} else {
			t = (Max.x - segment.StartPos.x) * inverse;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f) {
				side = 0;
				first = t;
			}
			t = (Min.x - segment.StartPos.x) * inverse;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f)
				last = t;
		}
		if (first > last)
			return false;
	}
	if (delta.y == 0.0f) {
		if (segment.StartPos.y < Min.y || segment.StartPos.y > Max.y)
			return false;
	} else {
		inverse = 1.0f / delta.y;
		if (segment.StartPos.y < segment.EndPos.y) {
			t = (Max.y - segment.StartPos.y) * inverse;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f && t < last)
				last = t;
			t = (Min.y - segment.StartPos.y) * inverse;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f && t > first) {
				side = 3;
				first = t;
			}
		} else {
			t = (Max.y - segment.StartPos.y) * inverse;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f && t > first) {
				side = 2;
				first = t;
			}
			t = (Min.y - segment.StartPos.y) * inverse;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f && t < last)
				last = t;
		}
	}
	if (first > last)
		return false;
	if (delta.z == 0.0f) {
		if (segment.StartPos.z < Min.z || segment.StartPos.z > Max.z)
			return false;
	} else {
		inverse = 1.0f / delta.z;
		if (segment.StartPos.z < segment.EndPos.z) {
			t = (Max.z - segment.StartPos.z) * inverse;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f && t < last)
				last = t;
			t = (Min.z - segment.StartPos.z) * inverse;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f && t > first) {
				side = 5;
				first = t;
			}
		} else {
			t = (Max.z - segment.StartPos.z) * inverse;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f && t > first) {
				side = 4;
				first = t;
			}
			t = (Min.z - segment.StartPos.z) * inverse;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f && t < last)
				last = t;
		}
	}
	if (first > last)
		return false;
	if (side >= 0) {
		normal.Set(SideNormals[side]);
		position.Lerp(first, segment.StartPos, segment.EndPos);
		return true;
	}
	return false;
}

// 0x005CD770
bool phTerrainCell::IsTouched(const Vector3 &center, float radius) const
{
	return FUN_0060f100(center, radius, Min, Max, M34_IDENTITY, 0);
}

// 0x005CD7A0
bool phTerrainCell::IsTouched(const Vector3 &start, const Vector3 &end, float radius) const
{
	return FUN_00611360(start, end, radius, Min, Max);
}

// 0x005CD7C0
phTerrainCell *phTerrainCell::FindCell(const Vector3 &point)
{
	phTerrainCell *cell = this;
	while (cell->Children) {
		float x = (cell->Max.x + cell->Min.x) * 0.5f - point.x;
		float y = (cell->Max.y + cell->Min.y) * 0.5f - point.y;
		float z = (cell->Max.z + cell->Min.z) * 0.5f - point.z;
		cell = &cell->Children[GetSignBit(x) + GetSignBit(y) * 2 + GetSignBit(z) * 4];
	}
	return cell;
}


// 0x005CD840
phTerrainCell *phTerrainCell::FindNextCell(const phTerrainCell *cell, const Vector3 &direction, const Vector3 &inverse, const Vector3 &start)
{
	float half = MinSize * 0.5f;
	float tz, ty, tx;
	if (direction.x == 0.0f)
		tx = 2.0f;
	else if (direction.x > 0.0f)
		tx = (cell->Max.x - start.x) * inverse.x;
	else
		tx = (cell->Min.x - start.x) * inverse.x;
	if (direction.y == 0.0f)
		ty = 2.0f;
	else if (direction.y > 0.0f)
		ty = (cell->Max.y - start.y) * inverse.y;
	else
		ty = (cell->Min.y - start.y) * inverse.y;
	if (direction.z == 0.0f)
		tz = 2.0f;
	else if (direction.z > 0.0f)
		tz = (cell->Max.z - start.z) * inverse.z;
	else
		tz = (cell->Min.z - start.z) * inverse.z;

	Vector3 point;	// not set if the times are not numbers
	if (tx < ty) {
		if (tx < tz) {
			point.AddScaled(start, direction, tx);
			if (direction.x >= 0.0f)
				point.x += half;
			else
				point.x -= half;
		} else if (tz < ty) {
			point.AddScaled(start, direction, tz);
			if (direction.z >= 0.0f)
				point.z += half;
			else
				point.z -= half;
		}
	} else if (tz < ty) {
		point.AddScaled(start, direction, tz);
		if (direction.z >= 0.0f)
			point.z += half;
		else
			point.z -= half;
	} else {
		point.AddScaled(start, direction, ty);
		if (direction.y >= 0.0f)
			point.y += half;
		else
			point.y -= half;
	}
	if (!IsInside(point))
		return 0;
	return FindCell(point);
}

// 0x005CDA40
phTerrainCell::phTerrainCell(datResource &resource)
{
	resource.Place(Children);
	if (Children) {
		for (int i = 0; i < 8; i++)
			new (&Children[i]) phTerrainCell(resource);
	}
	resource.Place(Polys);
}
