// The file name is from the exe, the names are ours: see octree.h.
#include "ph/octree.h"
#include "core/new.h"
#include "data/resource.h"
#include "data/tokenizer.h"
#include "ph/bound.h"
#include "ph/polygon.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include <new.h>
#include <string.h>


int phOctreeCell::DefaultMaxHeight = 8;                 // 0x00674110
int phOctreeCell::DefaultMaxPerCell = 15;
float phOctreeCell::DefaultMaxDuplication = 3.0f;

int phOctreeCell::Level = -2;                           // 0x00674120, none
int phOctreeCell::MaxPolys = -1;
int phOctreeCell::NumPolysFound = -1;
int phOctreeCell::NumEdges = -1;
int phOctreeCell::MaxEdges = -1;
int phOctreeCell::NumVerts = -1;
int phOctreeCell::MaxVerts = -1;
int phOctreeCell::NextIndex = -1;

phOctreeCell *phOctreeCell::CurrentCell;                 // 0x006C9374
float phOctreeCell::CurrentTime;                        // 0x006C936C
float phOctreeCell::SphereRadius2;
bool phOctreeCell::Allocated;
const phBoundGeometry *phOctreeCell::CurrentBound;      // 0x006C937C
int phOctreeCell::CurrentBox;
unsigned short *phOctreeCell::Polys;
unsigned char *phOctreeCell::PolyBits;
unsigned short *phOctreeCell::Edges;
unsigned char *phOctreeCell::EdgeBits;
unsigned short *phOctreeCell::Verts;
unsigned char *phOctreeCell::VertBits;
unsigned short *phOctreeCell::PolyIndices;              // 0x006C93A0
int phOctreeCell::NumPolyIndices;
Vector3 phOctreeCell::BoxMin[2];                        // 0x006C95C8
Vector3 phOctreeCell::BoxMax[2];
Vector3 phOctreeCell::SegmentStart;                     // 0x006C961C
Vector3 phOctreeCell::SegmentEnd;                       // 0x006C95E0
Vector3 phOctreeCell::LevelMax[MaxLevels];              // 0x006C93C0
Vector3 phOctreeCell::LevelMin[MaxLevels];
Vector3 phOctreeCell::SphereCenter;                     // 0x006C94C8
Matrix34 phOctreeCell::Box;                             // 0x006C95EC

// Never used.
static phPolytreeArray<int> Unused;

// 0x0059E5F0
inline void phOctreeCell::GetChildBox(int child, Vector3 &childMin, Vector3 &childMax, const Vector3 &min, const Vector3 &max,
	const Vector3 &center) const
{
	if (child & 1) {
		childMin.x = center.x;
		childMax.x = max.x;
	} else {
		childMin.x = min.x;
		childMax.x = center.x;
	}
	if (child & 4) {
		childMin.y = center.y;
		childMax.y = max.y;
	} else {
		childMin.y = min.y;
		childMax.y = center.y;
	}
	if (child & 2) {
		childMin.z = center.z;
		childMax.z = max.z;
	} else {
		childMin.z = min.z;
		childMax.z = center.z;
	}
}

// 0x0059E670
void phOctreeCell::CreateBuffers(int maxPolys, int maxEdges, int maxVerts)
{
#line 366
	Polys = NEW unsigned short[maxPolys];
	PolyBits = NEW unsigned char[(maxPolys + 7) / 8];
	MaxPolys = maxPolys;
	NumPolysFound = 0;
#line 371
	Edges = NEW unsigned short[maxEdges];
	EdgeBits = NEW unsigned char[(maxEdges + 7) / 8];
	MaxEdges = maxEdges;
	NumEdges = 0;
#line 376
	Verts = NEW unsigned short[maxVerts];
	VertBits = NEW unsigned char[(maxVerts + 7) / 8];
	MaxVerts = maxVerts;
	NumVerts = 0;
	Allocated = true;
}

// 0x0059E770
void phOctreeCell::FreeBuffers()
{
	delete[] VertBits;
	delete[] Verts;
	delete[] EdgeBits;
	delete[] Edges;
	delete[] PolyBits;
	delete[] Polys;
	VertBits = 0;
	Verts = 0;
	EdgeBits = 0;
	Edges = 0;
	PolyBits = 0;
	Polys = 0;
	Allocated = false;
}

// 0x0059E7E0
phOctreeCell::phOctreeCell()
{
	SetNumPolys(0);
	SetFirstPoly(0x7fff);
}

// 0x0059E800
void phOctreeCell::GetChildren(phOctreeCell **children) const
{
	children[0] = &Children[0];
	children[1] = &Children[1];
	children[2] = &Children[2];
	children[3] = &Children[3];
	children[4] = &Children[4];
	children[5] = &Children[5];
	children[6] = &Children[6];
	children[7] = &Children[7];
}

// 0x0059E850
void phOctreeCell::SaveASCII(datBaseTokenizer &tokenizer) const
{
	if (IsParent()) {
		tokenizer.PutDelimiter("s ");
		phOctreeCell *children[8];
		GetChildren(children);
		for (int i = 0; i < 8; i++) {
			if (children[i]) {
				children[i]->SaveASCII(tokenizer);
			} else {
				tokenizer.PutDelimiter("t ");
				tokenizer.Put(0);
			}
		}
	} else {
		tokenizer.PutDelimiter("t ");
		tokenizer.Put(GetNumPolys());
		for (int i = 0; i < GetNumPolys(); i++)
			tokenizer.Put(PolyIndices[GetFirstPoly() + i]);
	}
	tokenizer.Put("\n", 0);
}

// 0x0059E930
void phOctreeCell::Split()
{
#line 1923
	Children = NEW phOctreeCell[8];
}

// 0x0059E980
Vector3 phOctreeCell::GetCenter(const Vector3 &min, const Vector3 &max) const
{
	Vector3 center;
	center.Average(min, max);
	return center;
}

// 0x0059E9C0
phOctreeCell *phOctreeCell::FindCell(const Vector3 &point)
{
	phOctreeCell *cell = this;
	while (cell->IsParent()) {
		Vector3 center;
		const Vector3 &min = BoxMin[CurrentBox];
		const Vector3 &max = BoxMax[CurrentBox];
		center.x = (max.x + min.x) * 0.5f;
		float distance = center.x - point.x;
		int child = GetSignBit(distance);
		center.y = (max.y + min.y) * 0.5f;
		distance = center.y - point.y;
		child += GetSignBit(distance) * 4;
		center.z = (max.z + min.z) * 0.5f;
		distance = center.z - point.z;
		child += GetSignBit(distance) * 2;
		cell = &cell->Children[child];
		int nextBox = 1 - CurrentBox;
		GetChildBox(child, BoxMin[nextBox], BoxMax[nextBox], min, max, center);
		CurrentBox = nextBox;
	}
	CurrentCell = cell;
	return cell;
}

// 0x0059EAD0
int phOctreeCell::CountCells() const
{
	if (IsParent()) {
		phOctreeCell *children[8];
		GetChildren(children);
		int i = 0;
		int count = 1;
		for (; i < 8; i++) {
			if (children[i])
				count += children[i]->CountCells();
			else
				count++;
		}
		return count;
	}
	return 1;
}

// 0x0059EB20
void phOctreeCell::CollectPolys(bool useBox) const
{
	Level++;
	Vector3 min = LevelMin[Level];
	Vector3 max = LevelMax[Level];
	Vector3 center;
	center = GetCenter(min, max);
	if (IsParent()) {
		phOctreeCell *children[8];
		GetChildren(children);
		float radius2 = SphereRadius2;
		float dx = SphereCenter.x - center.x;
		float dy = SphereCenter.y - center.y;
		float dz = SphereCenter.z - center.z;
		int sideX = dx > 0.0f ? 1 : -1;
		int sideY = dy > 0.0f ? 1 : -1;
		int sideZ = dz > 0.0f ? 1 : -1;
		dx *= dx;
		dy *= dy;
		dz *= dz;
		// How far the center is outside of the cell.
		float outX = sideX == 1 ? SphereCenter.x - max.x : min.x - SphereCenter.x;
		float outY = sideY == 1 ? SphereCenter.y - max.y : min.y - SphereCenter.y;
		float outZ = sideZ == 1 ? SphereCenter.z - max.z : min.z - SphereCenter.z;
		float outX2 = outX > 0.0f ? outX * outX : 0.0f;
		float outY2 = outY > 0.0f ? outY * outY : 0.0f;
		float outZ2 = outZ > 0.0f ? outZ * outZ : 0.0f;
		int inAll = dx + dy + dz < radius2;
		int inOtherXY = dx + dy + outZ2 < radius2;
		int inOtherXZ = dx + outY2 + dz < radius2;
		int inOtherYZ = outX2 + dy + dz < radius2;
		int inOtherX = dx + outY2 + outZ2 < radius2;
		int inOtherY = outX2 + dy + outZ2 < radius2;
		int inOtherZ = outX2 + outY2 + dz < radius2;
		int inOwn = outX2 + outY2 + outZ2 < radius2;

		if (inAll) {
			for (int i = 0; i < 8; i++) {
				if (children[i]) {
					GetChildBox(i, LevelMin[Level + 1], LevelMax[Level + 1], min, max, center);
					children[i]->CollectPolys(useBox);
				}
			}
		} else {
			if (inOtherXY) {
				int child = (1 - sideX) / 2 - sideY * 2 + sideZ + 3;
				if (children[child]) {
					GetChildBox(child, LevelMin[Level + 1], LevelMax[Level + 1], min, max, center);
					children[child]->CollectPolys(useBox);
				}
			}
			if (inOtherXZ) {
				int child = (1 - sideX) / 2 + sideY * 2 - sideZ + 3;
				if (children[child]) {
					GetChildBox(child, LevelMin[Level + 1], LevelMax[Level + 1], min, max, center);
					children[child]->CollectPolys(useBox);
				}
			}
			if (inOtherYZ) {
				int child = (sideX + 1) / 2 - sideY * 2 - sideZ + 3;
				if (children[child]) {
					GetChildBox(child, LevelMin[Level + 1], LevelMax[Level + 1], min, max, center);
					children[child]->CollectPolys(useBox);
				}
			}
			if (inOtherX) {
				int child = (1 - sideX) / 2 + sideY * 2 + sideZ + 3;
				if (children[child]) {
					GetChildBox(child, LevelMin[Level + 1], LevelMax[Level + 1], min, max, center);
					children[child]->CollectPolys(useBox);
				}
			}
			if (inOtherY) {
				int child = (sideX + 1) / 2 - sideY * 2 + sideZ + 3;
				if (children[child]) {
					GetChildBox(child, LevelMin[Level + 1], LevelMax[Level + 1], min, max, center);
					children[child]->CollectPolys(useBox);
				}
			}
			if (inOtherZ) {
				int child = (sideX + 1) / 2 + sideY * 2 - sideZ + 3;
				if (children[child]) {
					GetChildBox(child, LevelMin[Level + 1], LevelMax[Level + 1], min, max, center);
					children[child]->CollectPolys(useBox);
				}
			}
			if (inOwn) {
				int child = (sideX + 1) / 2 + sideY * 2 + sideZ + 3;
				if (children[child]) {
					GetChildBox(child, LevelMin[Level + 1], LevelMax[Level + 1], min, max, center);
					children[child]->CollectPolys(useBox);
				}
			}
		}
	} else {
		for (int i = 0; NumPolysFound < MaxPolys && i < GetNumPolys(); i++) {
			int index = PolyIndices[GetFirstPoly() + i];
			if (!TestAndSetBit(PolyBits, index)) {
				if (!useBox) {
					Polys[NumPolysFound++] = index;
				} else {
					const Vector3 *vertices = CurrentBound->Vertices;
					const phPolygon &polygon = CurrentBound->Polygons[index];
					if (FUN_0060f380(vertices[polygon.GetVertexIndex(0)], vertices[polygon.GetVertexIndex(1)], vertices[polygon.GetVertexIndex(2)],
						polygon.IsQuad() ? &vertices[polygon.Vertices[3]] : 0, polygon.Normal, SphereCenter, Box, Box.d))
						Polys[NumPolysFound++] = index;
				}
			}
		}
	}
	Level--;
}

// 0x0059F2A0
void ClearBits(unsigned char *bits, int numBits)
{
	memset(bits, 0, (numBits + 7) >> 3);
}

// 0x0059F2D0
void phOctreeCell::CollectEdges(int numEdges) const
{
	ClearBits(EdgeBits, numEdges);
	NumEdges = 0;
	const phPolygon *polygons = CurrentBound->Polygons;
	for (int i = 0; i < NumPolysFound; i++) {
		const phPolygon &polygon = polygons[Polys[i]];
		for (int j = polygon.GetNumVertices(); --j >= 0; ) {
			unsigned short edge = polygon.Edges[j];
			if (!TestAndSetBit(EdgeBits, edge))
				Edges[NumEdges++] = edge;
		}
	}
}

// 0x0059F3A0
void phOctreeCell::CollectEdgesAndVerts(int numEdges, int numVerts) const
{
	ClearBits(EdgeBits, numEdges);
	ClearBits(VertBits, numVerts);
	NumEdges = 0;
	NumVerts = 0;
	const phPolygon *polygons = CurrentBound->Polygons;
	for (int i = 0; i < NumPolysFound; i++) {
		const phPolygon &polygon = polygons[Polys[i]];
		for (int j = polygon.GetNumVertices(); --j >= 0; ) {
			unsigned short edge = polygon.Edges[j];
			if (!TestAndSetBit(EdgeBits, edge))
				Edges[NumEdges++] = edge;
			unsigned short vertex = polygon.Vertices[j];
			if (!TestAndSetBit(VertBits, vertex))
				Verts[NumVerts++] = vertex;
		}
	}
}

// 0x0059F4F0
void phOctreeCell::GetChildren(phOctreeCell **children)
{
	const_cast<const phOctreeCell *>(this)->GetChildren(children);
}


// 0x0059F500
phOctreeCell *phOctreeCell::FindNextCell(const Vector3 &start, const Vector3 &direction, const Vector3 &inverse, float cellSize,
	const Vector3 &min, const Vector3 &max)
{
	const Vector3 &boxMin = BoxMin[CurrentBox];
	const Vector3 &boxMax = BoxMax[CurrentBox];
	float tx, ty, tz;
	if (direction.x == 0.0f)
		tx = 2.0f;
	else
		tx = ((direction.x > 0.0f ? boxMax.x : boxMin.x) - start.x) * inverse.x;
	if (direction.y == 0.0f)
		ty = 2.0f;
	else
		ty = ((direction.y > 0.0f ? boxMax.y : boxMin.y) - start.y) * inverse.y;
	if (direction.z == 0.0f)
		tz = 2.0f;
	else
		tz = ((direction.z > 0.0f ? boxMax.z : boxMin.z) - start.z) * inverse.z;
	if ((tx >= 1.0f && ty >= 1.0f && tz >= 1.0f) || (tx <= 0.0f && ty <= 0.0f && tz <= 0.0f)) {
		CurrentCell = 0;
		return 0;
	}

	float t;
	Vector3 position;
	if (tx < ty && tx < tz) {
		t = tx > CurrentTime ? tx : tx + 0.0001f;
		position.AddScaled(start, direction, t);
		if (direction.x >= 0.0f)
			position.x += cellSize * 0.5f;
		else
			position.x -= cellSize * 0.5f;
	} else if (ty < tz) {
		t = ty > CurrentTime ? ty : ty + 0.0001f;
		position.AddScaled(start, direction, t);
		if (direction.y >= 0.0f)
			position.y += cellSize * 0.5f;
		else
			position.y -= cellSize * 0.5f;
	} else {
		t = tz > CurrentTime ? tz : tz + 0.0001f;
		position.AddScaled(start, direction, t);
		if (direction.z >= 0.0f)
			position.z += cellSize * 0.5f;
		else
			position.z -= cellSize * 0.5f;
	}
	if (t < 0.0f || t > 1.0f || !IsPointInBox(position, min, max)) {
		CurrentCell = 0;
		return 0;
	}

	CurrentBox = 0;
	BoxMin[0] = min;
	BoxMax[0] = max;
	CurrentTime = t;
	return FindCell(position);
}

// 0x0059F880
phOctreeCell::phOctreeCell(datResource &resource)
{
	if (IsParent()) {
		resource.Place(Children);
		phOctreeCell *children[8];
		GetChildren(children);
		for (int i = 0; i < 8; i++) {
			if (children[i])
				new (children[i]) phOctreeCell(resource);
		}
	}
}

// 0x0059F8E0
phOctreeCell::~phOctreeCell()
{
	if (IsParent())
		delete[] Children;
}

// 0x0059F920
int phOctreeCell::LoadASCII(datBaseTokenizer &tokenizer, int numCells)
{
	if (tokenizer.CheckToken("s")) {
		numCells--;
		Split();
		phOctreeCell *children[8];
		GetChildren(children);
		for (int i = 0; i < 8; i++) {
			if (children[i]) {
				numCells = children[i]->LoadASCII(tokenizer, numCells);
			} else {
				phOctreeCell cell;
				numCells = cell.LoadASCII(tokenizer, numCells);
			}
		}
		return numCells;
	}
	tokenizer.CheckToken("t");
	numCells--;
	SetNumPolys(tokenizer.GetInt());
	SetFirstPoly(NextIndex);
	NextIndex += GetNumPolys();
	for (int i = 0; i < GetNumPolys(); i++)
		PolyIndices[GetFirstPoly() + i] = tokenizer.GetInt();
	return numCells;
}
