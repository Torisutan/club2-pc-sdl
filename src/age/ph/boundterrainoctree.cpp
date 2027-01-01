// The file name is ours, after the class in the messages of the exe.
#include "ph/boundterrain.h"
#include "core/output.h"
#include "data/resource.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/polygon.h"
#include <new.h>
#include <string.h>


// Statistics that nothing reads. Our names.
static int NumHits;                      // 0x006CE1EC
static int NumPolyTests;                 // 0x006CE1F0
static int NumCellTests;                 // 0x006CE1F4
static int NumMisses;                    // 0x006CE1F8
static int NumSegmentTests;              // 0x006CE1FC

// 0x005C3490
phBoundTerrainOctree8::phBoundTerrainOctree8()
{
	Type = TERRAINOCTREE8;
}

// 0x005C34B0
phBoundTerrainOctree8::phBoundTerrainOctree8(datResource &resource) : phBoundTerrainOctree(resource)
{
}

// 0x005C34D0
bool phBoundTerrainOctree::TestImpactGeometry(phImpact *impact)
{
	return phBoundPolygonal::TestImpactGeometry(impact);
}

// 0x005C34E0
bool phBoundTerrainOctree::TestImpactHotdog(phImpact *impact)
{
	return phBoundPolygonal::TestImpactHotdog(impact);
}

// 0x005C3510
phBoundTerrainOctree::phBoundTerrainOctree()
{
	Unknown8C = 0;
	PolyBits = 0;
	Type = TERRAINOCTREE;
	BitState = 2;
}

// 0x005C3540
phBoundTerrainOctree::~phBoundTerrainOctree()
{
	delete[] PolyBits;
}

// 0x005C3570
bool phBoundTerrainOctree::TestImpactSphere(phImpact *impact)
{
	return phBoundPolygonal::TestImpactSphere(impact);
}

// 0x005C3ED0
void phBoundTerrainOctree::ClearPolyBits() const
{
	if (BitState) {
		memset(PolyBits, 0, (NumPolygons + 7) >> 3);
		BitState = 0;
	}
}

// 0x005C3F10
bool phBoundTerrainOctree::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	NumSegmentTests++;
	intersection->Distance = maxDistance;
	Vector3 delta;
	delta.Subtract(segment->EndPos, segment->StartPos);
	Vector3 start;
	start.Zero();
	Vector3 inverse;
	inverse.Set(1.0f / delta.x, 1.0f / delta.y, 1.0f / delta.z);
	phTerrainCell *cell;
	if (Root->IsInside(segment->StartPos)) {
		cell = Root->FindCell(segment->StartPos);
		start.Set(segment->StartPos);
	} else {
		Vector3 normal;
		if (!Root->FindEntry(*segment, start, normal)) {
			NumMisses++;
			return false;
		}
		Vector3 point;
		point.AddScaled(start, normal, phTerrainCell::MinSize * 0.5f);
		cell = Root->FindCell(point);
	}
	if (!cell) {
		Errorf("phBoundTerrainOctree::TestProbe()- Can't find start cell");
		return false;
	}
	ClearPolyBits();
	BitState = 1;
	phTerrainCell *last = 0;
	bool isHit = false;
	do {
		NumCellTests++;
		bool isCellHit = false;
		if (!cell->Children && cell->Polys) {
			int numPolys = cell->Polys->NumPolys;
			if (numPolys) {
				// Whether the segment is all on one side of the box of the polygons.
				Vector3 &min = cell->Polys->Min;
				Vector3 &max = cell->Polys->Max;
				bool isMissed = false;
				for (int axis = 0; axis < 3; axis++) {
					if ((&segment->StartPos.x)[axis] < min[axis] && (&segment->EndPos.x)[axis] < min[axis] ||
						(&segment->StartPos.x)[axis] > max[axis] && (&segment->EndPos.x)[axis] > max[axis]) {
						isMissed = true;
						break;
					}
				}
				if (!isMissed) {
					for (int i = 0; i < numPolys; i++) {
						NumPolyTests++;
						int poly = cell->Polys->Polys[i];
						if (!TestAndSetPolyBit(poly)) {
							if (Polygons[poly].TestSegmentDirected(Vertices, *segment, intersection, intersection->Distance)) {
								intersection->Index = poly;
								NumHits++;
								isCellHit = true;
							}
						} else if (intersection->Index == poly && intersection->Distance <= 1.0f) {
							isCellHit = true;
						}
					}
					if (isCellHit) {
						isHit = true;
						if (cell->IsInside(intersection->Position))
							return true;
					}
				}
			}
		}
		phTerrainCell *previous = last;
		last = cell;
		if (cell->IsInside(segment->EndPos))
			cell = 0;
		else
			cell = Root->FindNextCell(cell, delta, inverse, start);
		if (cell == last) {
			Errorf("phBoundTerrainOctree::TestProbe::Precision error (#2)");
			return false;
		}
		if (cell && cell == previous) {
			Errorf("phBoundTerrainOctree::TestProbe::Precision error (#3)");
			return false;
		}
	} while (cell);
	return isHit;
}

// 0x005C4890
bool phBoundTerrainOctree::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	bool isHit = false;
	Vector3 delta;
	delta.Subtract(center, Offset);
	float reach = radius + Radius;
	if (delta.Length2() <= reach * reach) {
		ClearPolyBits();
		BitState = 1;
		depth = 0.0f;
		if (Root->IsInside(center) || Root->IsTouched(center, radius))
			isHit = TestCellSphere(Root, center, radius, position, normal, depth);
	}
	return isHit;
}

// 0x005C5280
bool phBoundTerrainOctree::TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position,
	Vector3 &normal, float &depth, bool isSweep) const
{
	bool isHit = false;
	Vector3 end;
	end.Add(center, axis);
	ClearPolyBits();
	BitState = 1;
	depth = 0.0f;
	if (Root->IsInside(center) || Root->IsInside(end) || Root->IsTouched(center, end, radius)) {
		if (!isSweep) {
			phSegment segment;
			segment.Set(center, end);
			phIntersection intersection;
			if (TestSegment(&segment, &intersection, 1.0f)) {
				position = intersection.Position;
				normal = intersection.Normal;
				depth = intersection.Depth;
				return true;
			}
			position.Zero();
			normal.Zero();
			depth = 0.0f;
			int type = 3;
			isHit = TestCellHotdog(Root, center, end, axis, radius, length, position, normal, depth, &type);
		} else {
			position.Zero();
			normal.Zero();
			depth = 0.0f;
			int type = 3;
			isHit = TestCellSweep(Root, center, end, axis, radius, length, position, normal, depth, &type);
		}
	}
	return isHit;
}

// 0x005C5490
phBoundTerrainOctree::phBoundTerrainOctree(datResource &resource) : phBoundGeometry(resource)
{
	resource.Place(Root);
	resource.Place(PolyBits);
	resource.Place(Unknown98);
	new (Root) phTerrainCell(resource);
}
