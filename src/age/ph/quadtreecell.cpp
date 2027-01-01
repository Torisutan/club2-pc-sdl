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


int phQuadtreeCell::DefaultMaxHeight = 8;                 // 0x006740A0
int phQuadtreeCell::DefaultMaxPerCell = 15;
float phQuadtreeCell::DefaultMaxDuplication = 3.0f;

int phQuadtreeCell::Level = -2;                           // 0x006740B0, none
int phQuadtreeCell::MaxPolys = -1;
int phQuadtreeCell::NumPolysFound = -1;
int phQuadtreeCell::NumEdges = -1;
int phQuadtreeCell::MaxEdges = -1;
int phQuadtreeCell::NumVerts = -1;
int phQuadtreeCell::MaxVerts = -1;
int phQuadtreeCell::NextIndex = -1;

phQuadtreeCell *phQuadtreeCell::CurrentCell;                 // 0x006C9094
float phQuadtreeCell::CurrentTime;                        // 0x006C9098
float phQuadtreeCell::SphereRadius2;
bool phQuadtreeCell::Allocated;
const phBoundGeometry *phQuadtreeCell::CurrentBound;      // 0x006C90AC
int phQuadtreeCell::CurrentBox;
unsigned short *phQuadtreeCell::Polys;
unsigned char *phQuadtreeCell::PolyBits;
unsigned short *phQuadtreeCell::Edges;
unsigned char *phQuadtreeCell::EdgeBits;
unsigned short *phQuadtreeCell::Verts;
unsigned char *phQuadtreeCell::VertBits;
unsigned short *phQuadtreeCell::PolyIndices;              // 0x006C90D4
int phQuadtreeCell::NumPolyIndices;
Vector3 phQuadtreeCell::BoxMin[2];                        // 0x006C910C
Vector3 phQuadtreeCell::BoxMax[2];
Vector3 phQuadtreeCell::SegmentStart;                     // 0x006C9350
Vector3 phQuadtreeCell::SegmentEnd;                       // 0x006C9230
Vector3 phQuadtreeCell::LevelMax[MaxLevels];              // 0x006C9140
Vector3 phQuadtreeCell::LevelMin[MaxLevels];
Vector3 phQuadtreeCell::SphereCenter;                     // 0x006C9330
Matrix34 phQuadtreeCell::Box;                             // 0x006C90DC

// Never used.
static phPolytreeArray<int> Unused;

// 0x0059C760
inline void phQuadtreeCell::GetChildBox(int child, Vector3 &childMin, Vector3 &childMax, const Vector3 &min, const Vector3 &max,
	const Vector3 &center) const
{
	if (child & 1) {
		childMin.x = center.x;
		childMax.x = max.x;
	} else {
		childMin.x = min.x;
		childMax.x = center.x;
	}
	childMax.y = max.y;
	childMin.y = min.y;
	if (child & 2) {
		childMin.z = center.z;
		childMax.z = max.z;
	} else {
		childMin.z = min.z;
		childMax.z = center.z;
	}
}

// 0x0059C880
void phQuadtreeCell::CreateBuffers(int maxPolys, int maxEdges, int maxVerts)
{
#line 285
	Polys = NEW unsigned short[maxPolys];
	PolyBits = NEW unsigned char[(maxPolys + 7) / 8];
	MaxPolys = maxPolys;
	NumPolysFound = 0;
#line 290
	Edges = NEW unsigned short[maxEdges];
	EdgeBits = NEW unsigned char[(maxEdges + 7) / 8];
	MaxEdges = maxEdges;
	NumEdges = 0;
#line 295
	Verts = NEW unsigned short[maxVerts];
	VertBits = NEW unsigned char[(maxVerts + 7) / 8];
	MaxVerts = maxVerts;
	NumVerts = 0;
	Allocated = true;
}

// 0x0059C980
void phQuadtreeCell::FreeBuffers()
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

// 0x0059C9F0
phQuadtreeCell::phQuadtreeCell()
{
	SetNumPolys(0);
	SetFirstPoly(0xffff);
}

// 0x0059CA10
phQuadtreeCell::~phQuadtreeCell()
{
	if (IsParent())
		delete[] Children;
}

// 0x0059CA30
void phQuadtreeCell::GetChildren(phQuadtreeCell **children) const
{
	children[0] = &Children[0];
	children[1] = &Children[1];
	children[2] = &Children[2];
	children[3] = &Children[3];
}

// 0x0059CA60
void phQuadtreeCell::SaveASCII(datBaseTokenizer &tokenizer) const
{
	if (IsParent()) {
		tokenizer.PutDelimiter("s ");
		for (int i = 0; i < 4; i++)
			Children[i].SaveASCII(tokenizer);
	} else {
		tokenizer.PutDelimiter("t ");
		tokenizer.Put(GetNumPolys());
		for (int i = 0; i < GetNumPolys(); i++)
			tokenizer.Put(PolyIndices[GetFirstPoly() + i]);
		tokenizer.Put("\n", 0);
	}
}

// 0x0059CB20
void phQuadtreeCell::Split()
{
#line 805
	Children = NEW phQuadtreeCell[4];
}

// 0x0059CB70
phQuadtreeCell *phQuadtreeCell::FindCell(const Vector3 &point)
{
	phQuadtreeCell *cell = this;
	while (cell->IsParent()) {
		Vector3 center;
		center.x = (BoxMin[CurrentBox].x + BoxMax[CurrentBox].x) * 0.5f;
		float distance = center.x - point.x;
		int child = GetSignBit(distance);
		center.z = (BoxMin[CurrentBox].z + BoxMax[CurrentBox].z) * 0.5f;
		distance = center.z - point.z;
		child += GetSignBit(distance) * 2;
		int nextBox = 1 - CurrentBox;
		GetChildBox(child, BoxMin[nextBox], BoxMax[nextBox], BoxMin[CurrentBox], BoxMax[CurrentBox], center);
		CurrentBox = nextBox;
		cell = &cell->Children[child];
	}
	CurrentCell = cell;
	return cell;
}

// 0x0059CC90
int phQuadtreeCell::CountCells() const
{
	if (IsParent()) {
		int count = 1;
		for (int i = 0; i < 4; i++)
			count += Children[i].CountCells();
		return count;
	}
	return 1;
}

// 0x0059CCD0
void phQuadtreeCell::CollectPolys(bool useBox) const
{
	Level++;
	Vector3 center;
	const Vector3 &min = LevelMin[Level];
	const Vector3 &max = LevelMax[Level];
	center.Average(min, max);
	if (IsParent()) {
		float radius2 = SphereRadius2;
		float dx = SphereCenter.x - center.x;
		float dz = SphereCenter.z - center.z;
		int sideX = dx > 0.0f ? 1 : -1;
		int sideZ = dz > 0.0f ? 1 : -1;
		dx *= dx;
		dz *= dz;
		// How far the center is outside of the cell.
		float outX = sideX == 1 ? SphereCenter.x - LevelMax[Level].x : LevelMin[Level].x - SphereCenter.x;
		float outZ = sideZ == 1 ? SphereCenter.z - LevelMax[Level].z : LevelMin[Level].z - SphereCenter.z;
		float outX2 = outX > 0.0f ? outX * outX : 0.0f;
		float outZ2 = outZ > 0.0f ? outZ * outZ : 0.0f;
		int inAll = dx + dz < radius2;
		int inOtherX = dx + outZ2 < radius2;
		int inOtherZ = outX2 + dz < radius2;
		int inOwn = outX2 + outZ2 < radius2;

		if (inAll) {
			for (int i = 0; i < 4; i++) {
				GetChildBox(i, LevelMin[Level + 1], LevelMax[Level + 1], LevelMin[Level], LevelMax[Level], center);
				Children[i].CollectPolys(useBox);
			}
		} else {
			if (inOtherX) {
				int child = (1 - sideX) / 2 + sideZ + 1;
				GetChildBox(child, LevelMin[Level + 1], LevelMax[Level + 1], LevelMin[Level], LevelMax[Level], center);
				Children[child].CollectPolys(useBox);
			}
			if (inOtherZ) {
				int child = (sideX + 1) / 2 - sideZ + 1;
				GetChildBox(child, LevelMin[Level + 1], LevelMax[Level + 1], LevelMin[Level], LevelMax[Level], center);
				Children[child].CollectPolys(useBox);
			}
			if (inOwn) {
				int child = (sideX + 1) / 2 + sideZ + 1;
				GetChildBox(child, LevelMin[Level + 1], LevelMax[Level + 1], LevelMin[Level], LevelMax[Level], center);
				Children[child].CollectPolys(useBox);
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

// 0x0059D190
void phQuadtreeCell::CollectEdges(int numEdges) const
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

// 0x0059D260
void phQuadtreeCell::CollectEdgesAndVerts(int numEdges, int numVerts) const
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

// 0x0059D420
void phQuadtreeCell::GetChildren(phQuadtreeCell **children)
{
	const_cast<const phQuadtreeCell *>(this)->GetChildren(children);
}

// 0x0059D430
int phQuadtreeCell::LoadASCII(datBaseTokenizer &tokenizer, int numCells)
{
	if (tokenizer.CheckToken("s")) {
		numCells--;
		Split();
		for (int i = 0; i < 4; i++)
			numCells = Children[i].LoadASCII(tokenizer, numCells);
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


// 0x0059D520
phQuadtreeCell *phQuadtreeCell::FindNextCell(const Vector3 &start, const Vector3 &direction, const Vector3 &inverse, float cellSize,
	const Vector3 &min, const Vector3 &max)
{
	const Vector3 &boxMin = BoxMin[CurrentBox];
	const Vector3 &boxMax = BoxMax[CurrentBox];
	float tx = ((direction.x >= 0.0f ? boxMax.x : boxMin.x) - start.x) * inverse.x;
	float tz = ((direction.z >= 0.0f ? boxMax.z : boxMin.z) - start.z) * inverse.z;
	if (tx >= 1.0f && tz >= 1.0f) {
		CurrentCell = 0;
		return 0;
	}

	float t;
	Vector3 position;
	if (tx < tz) {
		t = tx > CurrentTime ? tx : tx + 0.0001f;
		position.AddScaled(start, direction, t);
		if (direction.x >= 0.0f)
			position.x += cellSize * 0.5f;
		else
			position.x -= cellSize * 0.5f;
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

// 0x0059D750
phQuadtreeCell::phQuadtreeCell(datResource &resource)
{
	if (IsParent()) {
		resource.Place(Children);
		phQuadtreeCell *children[4];
		GetChildren(children);
		for (int i = 0; i < 4; i++) {
			if (children[i])
				new (children[i]) phQuadtreeCell(resource);
		}
	}
}
