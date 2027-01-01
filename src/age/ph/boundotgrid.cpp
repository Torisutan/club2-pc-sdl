// Names: see boundotgrid.h.
#include "ph/boundotgrid.h"
#include "core/new.h"
#include "data/resource.h"
#include "data/tokenizer.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "vector/mathutil.h"
#include <float.h>
#include <new.h>
#include <malloc.h>
#include <string.h>


// 0x005A42A0
int phBoundOTGrid::GetIndex(const Vector3 &position) const
{
	int z = (int)floor(position.z * InvCellDim) - MinZ;
	int x = (int)floor(position.x * InvCellDim) - MinX;
	return GetLocalIndex(x, z);
}

// 0x005A4310
phBoundOTGrid::phBoundOTGrid()
{
	Octrees = 0;
	CellDim = 0.0f;
	InvCellDim = 0.0f;
	MinX = 0;
	MaxX = 0;
	Width = 0;
	MinZ = 0;
	MaxZ = 0;
	Depth = 0;
	Type = GRID;
	Unknown70 = -1;
}

// 0x005A4350
phMaterial *phBoundOTGrid::GetMaterialByIndex(int index) const
{
	if (Octrees)
		return Octrees[0].GetMaterialByIndex(0);
	return 0;
}

// 0x005A4370
void phBoundOTGrid::Delete()
{
	if (Octrees) {
		delete [] Octrees;
		Octrees = 0;
	}
}

// 0x005A43B0
void phBoundOTGrid::CalculateExtents()
{
	Min.Set(MinX * CellDim, FLT_MAX, MinZ * CellDim);
	Max.Set((MaxX + 1) * CellDim, -FLT_MAX, (MaxZ + 1) * CellDim);
	for (int i = Width * Depth - 1; i >= 0; i--) {
		Min.y = ::Min(Min.y, Octrees[i].Min.y);
		Max.y = ::Max(Max.y, Octrees[i].Max.y);
	}
	CalculateSpheres();
}

// 0x005A4460
bool phBoundOTGrid::LoadASCIIGrid(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchToken("CellDim:");
	float cellDim = tokenizer.GetFloat();
	tokenizer.MatchToken("MinX:");
	int minX = tokenizer.GetInt();
	tokenizer.MatchToken("MaxX:");
	int maxX = tokenizer.GetInt();
	tokenizer.MatchToken("MinZ:");
	int minZ = tokenizer.GetInt();
	tokenizer.MatchToken("MaxZ:");
	int maxZ = tokenizer.GetInt();
	Create(cellDim, minX, maxX, minZ, maxZ);
	return true;
}

// 0x005A4500
bool phBoundOTGrid::LoadBinaryGrid(datBaseTokenizer &tokenizer)
{
	float cellDim = tokenizer.GetFloat();
	int minX = tokenizer.GetInt();
	int maxX = tokenizer.GetInt();
	int minZ = tokenizer.GetInt();
	int maxZ = tokenizer.GetInt();
	Create(cellDim, minX, maxX, minZ, maxZ);
	return true;
}

// 0x005A4560
bool phBoundOTGrid::SaveASCIIGrid(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("CellDim: ");
	tokenizer.Put(CellDim);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("MinX: ");
	tokenizer.Put(MinX);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("MaxX: ");
	tokenizer.Put(MaxX);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("MinZ: ");
	tokenizer.Put(MinZ);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("MaxZ: ");
	tokenizer.Put(MaxZ);
	tokenizer.PutDelimiter("\n");
	return true;
}

// 0x005A4660
bool phBoundOTGrid::SaveBinaryGrid(datBaseTokenizer &tokenizer)
{
	tokenizer.Put(CellDim);
	tokenizer.Put(MinX);
	tokenizer.Put(MaxX);
	tokenizer.Put(MinZ);
	tokenizer.Put(MaxZ);
	return true;
}

// 0x005A46C0
bool phBoundOTGrid::SaveASCIIOctree(datBaseTokenizer &tokenizer, int index)
{
	return Octrees[index].SaveASCII_v110(tokenizer);
}

// 0x005A46E0
bool phBoundOTGrid::SaveBinaryOctree(datBaseTokenizer &tokenizer, int index)
{
	return Octrees[index].SaveBinary_v110(tokenizer);
}

// 0x005A4700
phBound *phBoundOTGrid::GetBound(int x, int z) const
{
	if (Octrees)
		return &Octrees[GetCellIndex(x, z)];
	return 0;
}

// 0x005A4730
phBoundPolygonal *phBoundOTGrid::GetOctree(int index) const
{
	if (Octrees)
		return &Octrees[index];
	return 0;
}

// 0x005A4750
bool phBoundOTGrid::TestImpactSphere(phImpact *impact)
{
	int numOldContacts = impact->NumOldContacts;
	const phBound *bound = impact->BoundB;
	Vector3 center;
	bound->GetWorldOffset(*impact->MatrixB, center);
	impact->MatrixA->UnTransform(center);
	float radius = bound->Radius;
	bool hit = false;
	int minX = ::Max(MinX, (int)floor((center.x - radius) * InvCellDim));
	int maxX = ::Min(MaxX, (int)floor((center.x + radius) * InvCellDim));
	int minZ = ::Max(MinZ, (int)floor((center.z - radius) * InvCellDim));
	int maxZ = ::Min(MaxZ, (int)floor((center.z + radius) * InvCellDim));
	for (int x = minX; x <= maxX; x++) {
		for (int z = minZ; z <= maxZ; z++) {
			int index = GetCellIndex(x, z);
			impact->SetBoundA(&Octrees[index]);
			if (Octrees[index].TestImpactSphere(impact)) {
				hit = true;
				for (int i = impact->NumOldContacts; i < impact->NumContacts; i++)
					impact->Contacts[i].PartA = index;
				impact->StartContacts();
				if (impact->IsFull()) {
					x = maxX;
					break;
				}
			}
		}
	}
	impact->SetBoundA(this);
	impact->NumOldContacts = numOldContacts;
	return hit;
}

// 0x005A4930
bool phBoundOTGrid::TestImpactHotdog(phImpact *impact)
{
	int numOldContacts = impact->NumOldContacts;
	const phBound *bound = impact->BoundB;
	Vector3 center;
	bound->GetWorldOffset(*impact->MatrixB, center);
	float radius = bound->Radius;
	impact->MatrixA->UnTransform(center);
	bool hit = false;
	int minX = ::Max(MinX, (int)floor((center.x - radius) * InvCellDim));
	int maxX = ::Min(MaxX, (int)floor((center.x + radius) * InvCellDim));
	int minZ = ::Max(MinZ, (int)floor((center.z - radius) * InvCellDim));
	int maxZ = ::Min(MaxZ, (int)floor((center.z + radius) * InvCellDim));
	for (int x = minX; x <= maxX; x++) {
		for (int z = minZ; z <= maxZ; z++) {
			int index = GetCellIndex(x, z);
			impact->SetBoundA(&Octrees[index]);
			if (Octrees[index].TestImpactHotdog(impact)) {
				hit = true;
				for (int i = impact->NumOldContacts; i < impact->NumContacts; i++)
					impact->Contacts[i].PartA = index;
				impact->StartContacts();
				if (impact->IsFull()) {
					x = maxX;
					break;
				}
			}
		}
	}
	impact->SetBoundA(this);
	impact->NumOldContacts = numOldContacts;
	return hit;
}

// 0x005A4B10
bool phBoundOTGrid::TestImpactGeometry(phImpact *impact)
{
	int numOldContacts = impact->NumOldContacts;
	const phBound *bound = impact->BoundB;
	Vector3 center;
	bound->GetWorldOffset(*impact->MatrixB, center);
	impact->MatrixA->UnTransform(center);
	float radius = bound->Radius;
	bool hit = false;
	int minX = ::Max(MinX, (int)floor((center.x - radius) * InvCellDim));
	int maxX = ::Min(MaxX, (int)floor((center.x + radius) * InvCellDim));
	int minZ = ::Max(MinZ, (int)floor((center.z - radius) * InvCellDim));
	int maxZ = ::Min(MaxZ, (int)floor((center.z + radius) * InvCellDim));
	for (int x = minX; x <= maxX; x++) {
		for (int z = minZ; z <= maxZ; z++) {
			int index = GetCellIndex(x, z);
			impact->SetBoundA(&Octrees[index]);
			if (Octrees[index].TestImpactGeometry(impact)) {
				hit = true;
				for (int i = impact->NumOldContacts; i < impact->NumContacts; i++)
					impact->Contacts[i].PartA = index;
				impact->StartContacts();
				if (impact->IsFull()) {
					x = maxX;
					break;
				}
			}
		}
	}
	impact->SetBoundA(this);
	impact->NumOldContacts = numOldContacts;
	return hit;
}

// 0x005A4CF0
int phBoundOTGrid::GetFirstIndex(const Vector3 &start, const Vector3 &direction) const
{
	return GetIndex(start);
}

// 0x005A4D00
int phBoundOTGrid::GetNextIndex(int index, const Vector3 &start, const Vector3 &direction) const
{
	int x = index % Width + MinX;
	int z = index / Width + MinZ;
	float timeX;
	if (direction.x > 0.0f)
		timeX = ((x + 1) * CellDim - start.x) / direction.x;
	else if (direction.x < 0.0f)
		timeX = (x * CellDim - start.x) / direction.x;
	else
		timeX = 2.0f;
	float timeZ;
	if (direction.z > 0.0f)
		timeZ = ((z + 1) * CellDim - start.z) / direction.z;
	else if (direction.z < 0.0f)
		timeZ = (z * CellDim - start.z) / direction.z;
	else
		timeZ = 2.0f;
	if (timeX >= 1.0f && timeZ >= 1.0f)
		return -1;
	if (timeX < timeZ) {
		if (direction.x > 0.0f) {
			if (x < MaxX)
				x++;
			else
				return -1;
		} else {
			if (x > MinX)
				x--;
			else
				return -1;
		}
	} else {
		if (direction.z > 0.0f) {
			if (z < MaxZ)
				z++;
			else
				return -1;
		} else {
			if (z > MinZ)
				z--;
			else
				return -1;
		}
	}
	return GetCellIndex(x, z);
}

// 0x005A4EB0
bool phBoundOTGrid::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	bool hit = false;
	Vector3 direction;
	direction.Subtract(segment->EndPos, segment->StartPos);
	int index = GetFirstIndex(segment->StartPos, direction);
	while (index != -1) {
		const phBoundOctree &octree = Octrees[index];
		if (octree.TestSegment(segment, intersection, maxDistance)) {
			intersection->Part = index;
			hit = true;
			const Vector3 &position = intersection->Position;
			// Otherwise a cell further on can have a hit that is nearer.
			if (position.x >= octree.Min.x && position.x <= octree.Max.x && position.y >= octree.Min.y &&
				position.y <= octree.Max.y && position.z >= octree.Min.z && position.z <= octree.Max.z)
				break;
		}
		index = GetNextIndex(index, segment->StartPos, direction);
	}
	return hit;
}


// 0x005A4FB0
bool phBoundOTGrid::TestSegments(phSegmentGroup &group) const
{
	int size = (group.Count + 7) >> 3;
	unsigned char *hits = (unsigned char *)alloca(size);
	memset(hits, 0, size);
	int minX = ::Max(MinX, (int)floor((group.Center.x - group.Radius) * InvCellDim));
	int maxX = ::Min(MaxX, (int)floor((group.Center.x + group.Radius) * InvCellDim));
	int minZ = ::Max(MinZ, (int)floor((group.Center.z - group.Radius) * InvCellDim));
	int maxZ = ::Min(MaxZ, (int)floor((group.Center.z + group.Radius) * InvCellDim));
	Vector3 boundCenter;
	boundCenter = group.BoundCenter;
	bool isHit = false;
	for (int x = minX; x <= maxX; x++) {
		for (int z = minZ; z <= maxZ; z++) {
			int index = GetCellIndex(x, z);
			phBoundOctree &octree = Octrees[index];
			octree.GetWorldOffset(*group.BoundMatrix, group.BoundCenter);
			if (octree.TestSegments(group)) {
				isHit = true;
				for (int i = 0; i < group.NumHits; i++) {
					int hit = group.Hits[i];
					hits[hit >> 3] |= 1 << (hit & 7);
					group.Intersections[hit]->Part = index;
				}
			}
		}
	}
	// Each octree has written its own hits.
	if (isHit && (minX != maxX || minZ != maxZ)) {
		group.NumHits = 0;
		for (int i = 0; i < group.Count; i++) {
			unsigned char bit = 1 << (i & 7);
			if (hits[i >> 3] & bit)
				group.Hits[group.NumHits++] = i;
		}
	}
	group.BoundCenter = boundCenter;
	return isHit;
}

// 0x005A51F0
bool phBoundOTGrid::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	bool hit = false;
	float left = radius;
	int minX = ::Max(MinX, (int)floor((center.x - radius) * InvCellDim));
	int maxX = ::Min(MaxX, (int)floor((center.x + radius) * InvCellDim));
	int minZ = ::Max(MinZ, (int)floor((center.z - radius) * InvCellDim));
	int maxZ = ::Min(MaxZ, (int)floor((center.z + radius) * InvCellDim));
	for (int x = minX; x <= maxX; x++) {
		for (int z = minZ; z <= maxZ; z++) {
			if (Octrees[GetCellIndex(x, z)].TestSphere(center, left, position, normal, depth)) {
				hit = true;
				left -= depth;
			}
		}
	}
	if (hit)
		depth = radius - left;
	return hit;
}

// 0x005A5360
bool phBoundOTGrid::TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
	float &depth, bool isSweep) const
{
	bool hit = false;
	Vector3 end(center);
	end.Add(axis);
	int minX = ::Max(MinX, (int)floor((::Min(center.x, end.x) - radius) * InvCellDim));
	int maxX = ::Min(MaxX, (int)floor((::Max(center.x, end.x) + radius) * InvCellDim));
	int minZ = ::Max(MinZ, (int)floor((::Min(center.z, end.z) - radius) * InvCellDim));
	int maxZ = ::Min(MaxZ, (int)floor((::Max(center.z, end.z) + radius) * InvCellDim));
	Vector3 cellPosition, cellNormal;
	depth = 0.0f;
	float cellDepth = 0.0f;
	for (int x = minX; x <= maxX; x++) {
		for (int z = minZ; z <= maxZ; z++) {
			if (Octrees[GetCellIndex(x, z)].TestHotdog(center, axis, radius, length, cellPosition, cellNormal, cellDepth, isSweep) &&
				cellDepth > depth) {
				position.Set(cellPosition);
				normal.Set(cellNormal);
				depth = cellDepth;
				hit = true;
			}
		}
	}
	return hit;
}

// 0x005A5580
phMaterial *phBoundOTGrid::GetMaterial(int index, int part) const
{
	return Octrees[part].GetMaterial(index, part);
}

// 0x005A55A0
int phBoundOTGrid::GetMaterialIndex(int index, int part) const
{
	return Octrees[part].GetMaterialIndex(index, part);
}

// 0x005A55C0
phMaterial *phBoundOTGrid::GetPartMaterial(int part) const
{
	return Octrees[part].GetPartMaterial(0);
}

// 0x005A55E0
bool phBoundOTGrid::IsPolygonal(int part) const
{
	return part >= 0 ? true : false;
}

// 0x005A56D0
phBoundOTGrid::~phBoundOTGrid()
{
	Delete();
}

// 0x005A56F0
void phBoundOTGrid::Create(float cellDim, int minX, int maxX, int minZ, int maxZ)
{
	CellDim = cellDim;
	InvCellDim = 1.0f / cellDim;
	MinX = minX;
	MaxX = maxX;
	Width = maxX - minX + 1;
	MinZ = minZ;
	MaxZ = maxZ;
	Depth = maxZ - minZ + 1;
#line 81
	Octrees = NEW phBoundOctree[Width * Depth];
}

// 0x005A5800
bool phBoundOTGrid::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	if (!LoadASCIIGrid(tokenizer))
		return false;
	bool isDebugOn0 = phConfig::IsDebugOn(0);
	phConfig::SetDebug(0, false);
	bool isDebugOn2 = phConfig::IsDebugOn(2);
	phConfig::SetDebug(2, false);
	for (int z = MinZ; z <= MaxZ; z++) {
		for (int x = MinX; x <= MaxX; x++) {
			if (!Octrees[GetCellIndex(x, z)].LoadASCII_v110(tokenizer)) {
				phConfig::SetDebug(0, isDebugOn0);
				phConfig::SetDebug(2, isDebugOn2);
				return false;
			}
		}
	}
	CalculateExtents();
	phConfig::SetDebug(0, isDebugOn0);
	phConfig::SetDebug(2, isDebugOn2);
	return true;
}

// 0x005A5940
bool phBoundOTGrid::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	if (!LoadBinaryGrid(tokenizer))
		return false;
	bool isDebugOn0 = phConfig::IsDebugOn(0);
	phConfig::SetDebug(0, false);
	bool isDebugOn2 = phConfig::IsDebugOn(2);
	phConfig::SetDebug(2, false);
	for (int z = MinZ; z <= MaxZ; z++) {
		for (int x = MinX; x <= MaxX; x++) {
			if (!Octrees[GetCellIndex(x, z)].LoadBinary_v110(tokenizer)) {
				phConfig::SetDebug(0, isDebugOn0);
				phConfig::SetDebug(2, isDebugOn2);
				return false;
			}
		}
	}
	CalculateExtents();
	phConfig::SetDebug(0, isDebugOn0);
	phConfig::SetDebug(2, isDebugOn2);
	return true;
}

// 0x005A5A80
bool phBoundOTGrid::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	if (!SaveASCIIGrid(tokenizer))
		return false;
	tokenizer.Put("\n", 0);
	for (int z = MinZ; z <= MaxZ; z++) {
		for (int x = MinX; x <= MaxX; x++) {
			if (!SaveASCIIOctree(tokenizer, GetCellIndex(x, z)))
				return false;
			tokenizer.Put("\n", 0);
		}
	}
	return true;
}

// 0x005A5B20
bool phBoundOTGrid::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	if (!SaveBinaryGrid(tokenizer))
		return false;
	for (int z = MinZ; z <= MaxZ; z++) {
		for (int x = MinX; x <= MaxX; x++) {
			if (!SaveBinaryOctree(tokenizer, GetCellIndex(x, z)))
				return false;
		}
	}
	return true;
}

// 0x005A5BA0
phBoundOTGrid::phBoundOTGrid(datResource &resource) : phBound(resource)
{
	resource.Place(Octrees);
	for (int i = 0; i < Width * Depth; i++)
		new (&Octrees[i]) phBoundOctree(resource);
}
