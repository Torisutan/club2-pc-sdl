// The file name is from the exe. The tree itself is in ph/polytree.h, names: see boundoctree.h.
#include "ph/boundoctree.h"
#include "core/output.h"
#include "data/resource.h"
#include "data/tokenizer.h"
#include "ph/collisionprim.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/polygon.h"
#include "ph/phmath.h"
#include "ph/polytree.h"
#include "vector/vector4.h"
#include <malloc.h>


// 0x005BE030
phBoundQuadtree::phBoundQuadtree()
{
	Type = QUADTREE;
	Quadtree = 0;
}

// 0x005BE050
bool phBoundQuadtree::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	Quitf("phBoundQuadtree:Load_v110(binary) - not defined yet");
	return false;
}

// 0x005BE070
bool phBoundQuadtree::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	Quitf("phBoundQuadtree:Save_v110(binary) - not defined yet");
	return false;
}


bool phBoundQuadtree::TestImpactSphere(phImpact *impact)
{
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	const phBound *boundB = impact->BoundB;
	const Matrix34 &lastMatrixB = impact->LastMatrixB;
	Vector3 offset;
	offset.Subtract(matrixB.d, matrixA.d);
	if (boundB->IsOffset) {
		Vector3 worldOffset;
		matrixB.Transform3x3(boundB->Offset, worldOffset);
		offset.Add(worldOffset);
	}
	Vector3 center;
	matrixA.UnTransform3x3(offset, center);
	FindParts(matrixB, lastMatrixB, boundB, matrixA, center);
	if (!NumListPolygons)
		return false;
	return phBoundPolygonal::TestImpactSphere(impact);
}

struct phEdgeHit {
	unsigned short InPolygon;            // 0xffff if there is none
	unsigned short OutPolygon;
	float InDistance;
	float OutDistance;
	float InDepth;
	float OutDepth;
};

struct phCornerHit {
	unsigned short Polygon;
	float Distance;
	float Depth;
	Vector3 Start;
};

inline int HasOppositeSign(const float &a, const float &b) { return (*(const int *)&a ^ *(const int *)&b) & 0x80000000; }

void BackupDispByPenetration(Vector3 &start, const Vector3 &end, float penetration);

// 0x005BE090
void phBoundQuadtree::TestSmallBound(const phBoundPolygonal *bound, const Matrix34 &matrix, const Matrix34 &lastMatrix, float margin,
	phEdgeIntersection *intersections, int *count, bool useLast) const
{
	int numVertices = bound->NumVertices;
	phEdgeHit *edgeHits = (phEdgeHit *)_alloca(bound->NumEdges * sizeof(phEdgeHit));
	int numPoints = (numVertices + 3) & ~3;
	float *dots = (float *)_alloca(numPoints * sizeof(float));
	Vector4 *points = (Vector4 *)_alloca(numPoints * sizeof(Vector4));
	int numCorners;
	phCornerHit *cornerHits;
	if (useLast) {
		numCorners = numVertices;
		cornerHits = (phCornerHit *)_alloca(numVertices * sizeof(phCornerHit));
	} else {
		numCorners = 0;
		cornerHits = 0;
	}
	int i;
	for (i = bound->NumEdges - 1; i >= 0; i--) {
		edgeHits[i].InPolygon = 0xffff;
		edgeHits[i].OutPolygon = 0xffff;
		edgeHits[i].InDistance = 2.0f;
		edgeHits[i].OutDistance = -1.0f;
	}
	matrix.Transform4(bound->Vertices, points, numPoints);
	for (i = numCorners - 1; i >= 0; i--) {
		cornerHits[i].Polygon = 0xffff;
		cornerHits[i].Distance = 2.0f;
		lastMatrix.Transform(bound->Vertices[i], cornerHits[i].Start);
	}

	int j;
	for (j = NumListPolygons - 1; j >= 0; j--) {
		int index = ListPolygons[j];
		const phPolygon &polygon = Polygons[index];
		Vector4 corner;
		corner.Set(Vertices[polygon.GetVertexIndex(0)], 0.0f);
		Vector4 normal;
		normal.Set(polygon.Normal, 0.0f);
		i = numVertices - 1;
		do {
			Vector3 offset;
			offset.Subtract((const Vector3 &)points[i], (const Vector3 &)corner);
			dots[i] = offset.Dot((const Vector3 &)normal);
			i--;
		} while (i >= 0);
		for (i = numCorners - 1; i >= 0; i--) {
			if (dots[i] < 0.0f) {
				phCornerHit &hit = cornerHits[i];
				Vector3 offset;
				offset.Subtract(hit.Start, (const Vector3 &)corner);
				float dot = offset.Dot((const Vector3 &)normal);
				if (!(dot > 0.0f)) {
					if (dot <= margin * -1.5f)
						continue;
					BackupDispByPenetration(hit.Start, (const Vector3 &)points[i], margin);
					offset.Subtract(hit.Start, (const Vector3 &)corner);
					dot = offset.Dot((const Vector3 &)normal);
				}
				if (dot > 0.0f) {
					float t = dot / (dot - dots[i]);
					if (t < hit.Distance && polygon.DetectSegmentDirected(Vertices, hit.Start, (const Vector3 &)points[i])) {
						hit.Distance = t;
						hit.Polygon = index;
						hit.Depth = -dots[i];
					}
				}
			}
		}
		for (i = bound->NumEdges - 1; i >= 0; i--) {
			int vertex1 = bound->Edges[i].Vertex1;
			int vertex2 = bound->Edges[i].Vertex2;
			if (HasOppositeSign(dots[vertex2], dots[vertex1])) {
				phEdgeHit &hit = edgeHits[i];
				float t = dots[vertex1] / (dots[vertex1] - dots[vertex2]);
				if ((t > hit.OutDistance || t < hit.InDistance)
					&& polygon.DetectSegmentUndirected(Vertices, (const Vector3 &)points[vertex1], (const Vector3 &)points[vertex2])) {
					if (t <= hit.InDistance && (dots[vertex1] > 0.0f || t < hit.InDistance)) {
						hit.InPolygon = index;
						hit.InDistance = t;
						if (dots[vertex1] >= 0.0f)
							hit.InDepth = -dots[vertex2];
						else
							hit.InDepth = dots[vertex1];
					}
					if (t >= hit.OutDistance && (dots[vertex1] < 0.0f || t > hit.OutDistance)) {
						hit.OutPolygon = index;
						hit.OutDistance = t;
						if (dots[vertex1] >= 0.0f)
							hit.OutDepth = -dots[vertex2];
						else
							hit.OutDepth = dots[vertex1];
					}
				}
			}
		}
	}

	int numHits = 0;
	for (i = 0; i < numCorners; i++) {
		if (cornerHits[i].Polygon != 0xffff) {
			numHits++;
			intersections->Distance = cornerHits[i].Distance;
			intersections->Depth = cornerHits[i].Depth;
			intersections->IsFront = true;
			intersections->StartPos.Set(cornerHits[i].Start);
			intersections->EndPos.Set((const Vector3 &)points[i]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = this;
			intersections->Index = cornerHits[i].Polygon;
			intersections->Polygon = &Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = i;
			intersections->EdgeBound = bound;
			intersections->IsVertex = true;
			intersections->IsInterior = false;
			intersections->Vertex1 = -1;
			intersections->Vertex2 = i;
			intersections++;
		}
	}
	for (i = 0; i < bound->NumEdges; i++) {
		const phEdgeHit &hit = edgeHits[i];
		if (hit.InPolygon != 0xffff) {
			numHits++;
			intersections->Distance = hit.InDistance;
			if (hit.InDepth <= 0.0f) {
				intersections->Depth = -hit.InDepth;
				intersections->IsFront = false;
			} else {
				intersections->Depth = hit.InDepth;
				intersections->IsFront = true;
			}
			const phPolyPair &pair = bound->Edges[i];
			intersections->StartPos.Set((const Vector3 &)points[pair.Vertex1]);
			intersections->EndPos.Set((const Vector3 &)points[pair.Vertex2]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = this;
			intersections->Index = hit.InPolygon;
			intersections->Polygon = &Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = i;
			intersections->EdgeBound = bound;
			intersections->IsVertex = false;
			intersections->IsInterior = false;
			intersections->Vertex1 = pair.Vertex1;
			intersections->Vertex2 = pair.Vertex2;
			intersections->EdgeNormal = bound->GetEdgeNormal(i);
			intersections->EdgeNormal.Dot3x3(matrix);
			intersections++;
		}
		if (hit.OutPolygon != 0xffff && hit.OutPolygon != hit.InPolygon) {
			numHits++;
			intersections->Distance = hit.OutDistance;
			if (hit.OutDepth <= 0.0f) {
				intersections->Depth = -hit.OutDepth;
				intersections->IsFront = false;
			} else {
				intersections->Depth = hit.OutDepth;
				intersections->IsFront = true;
			}
			const phPolyPair &pair = bound->Edges[i];
			intersections->StartPos.Set((const Vector3 &)points[pair.Vertex1]);
			intersections->EndPos.Set((const Vector3 &)points[pair.Vertex2]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = this;
			intersections->Index = hit.OutPolygon;
			intersections->Polygon = &Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = i;
			intersections->EdgeBound = bound;
			intersections->IsVertex = false;
			intersections->IsInterior = false;
			intersections->Vertex1 = pair.Vertex1;
			intersections->Vertex2 = pair.Vertex2;
			intersections->EdgeNormal = bound->GetEdgeNormal(i);
			intersections->EdgeNormal.Dot3x3(matrix);
			intersections++;
		}
	}
	*count = numHits;
}

// 0x005BF790
void phBoundQuadtree::LoadTree(datBaseTokenizer &tokenizer, int numCells, int numPolys, int maxHeight, int maxPerCell, float maxDuplication,
	const Vector3 &min, const Vector3 &max)
{
#line 55 "boundquadtree.cpp"
	Quadtree = NEW phPolytree<phQuadtreeCell>;
	Quadtree->Configure(numPolys, maxHeight, maxPerCell, maxDuplication);
	Quadtree->LoadASCII(tokenizer, this, numCells, min, max);
}

// 0x005BF800
bool phBoundQuadtree::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	bool isLoaded = phBoundGeometry::LoadASCII_v110(tokenizer);
	if (!tokenizer.CheckToken("otNumCells:"))
		tokenizer.MatchToken("qtNumCells:");
	int numCells = tokenizer.GetInt();
	if (!tokenizer.CheckToken("otNumPolys:"))
		tokenizer.MatchToken("qtNumPolys:");
	int numPolys = tokenizer.GetInt();
	Vector3 min;
	if (!tokenizer.CheckToken("otBoxMin:"))
		tokenizer.MatchToken("qtBoxMin:");
	tokenizer.GetVector(min);
	Vector3 max;
	if (!tokenizer.CheckToken("otBoxMax:"))
		tokenizer.MatchToken("qtBoxMax:");
	tokenizer.GetVector(max);
	if (!tokenizer.CheckToken("otMaxHeight:"))
		tokenizer.MatchToken("qtMaxHeight:");
	int maxHeight = tokenizer.GetInt();
	if (!tokenizer.CheckToken("otMaxPerCell:"))
		tokenizer.MatchToken("qtMaxPerCell:");
	int maxPerCell = tokenizer.GetInt();
	if (!tokenizer.CheckToken("otMaxDuplication:"))
		tokenizer.MatchToken("qtMaxDuplication:");
	float maxDuplication = tokenizer.GetFloat();
	LoadTree(tokenizer, numCells, numPolys, maxHeight, maxPerCell, maxDuplication, min, max);
	return isLoaded;
}

// 0x005BF970
bool phBoundQuadtree::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	bool isSaved = phBoundGeometry::SaveASCII_v110(tokenizer);
	tokenizer.PutDelimiter("qtNumCells: ");
	tokenizer.Put(Quadtree->CountCells());
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("qtNumPolys: ");
	tokenizer.Put(Quadtree->NumPolyIndices);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("qtBoxMin: ");
	tokenizer.Put(Quadtree->Min);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("qtBoxMax: ");
	tokenizer.Put(Quadtree->Max);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("qtMaxHeight: ");
	tokenizer.Put(Quadtree->MaxHeight);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("qtMaxPerCell: ");
	tokenizer.Put(Quadtree->MaxPerCell);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("qtMaxDuplication: ");
	tokenizer.Put(Quadtree->MaxDuplication);
	tokenizer.PutDelimiter("\n");
	Quadtree->SaveASCII(tokenizer);
	return isSaved;
}

// 0x005BFB00
void phBoundQuadtree::FindParts(const Matrix34 &matrix, const Matrix34 &lastMatrix, const phBound *bound, const Matrix34 &treeMatrix,
	const Vector3 &center)
{
	Matrix34 box(matrix);
	box.Dot3x3Transpose(treeMatrix);
	float radius = bound->Radius;
	box.d.Subtract(bound->Max, bound->Min);
	box.d.Scale(0.5f);
	bool useBox = true;
	Vector3 movement(matrix.d);
	movement.Subtract(lastMatrix.d);
	float length2 = movement.Mag2();
	if (length2 > 1e-6f) {
		if (fabsf(movement.Dot(matrix.a)) > box.d.x || fabsf(movement.Dot(matrix.b)) > box.d.y || fabsf(movement.Dot(matrix.c)) > box.d.z)
			useBox = false;
		radius += sqrtf(length2);
	}
	Quadtree->FindAll(center, radius, box, NumListPolygons, ListPolygons, NumListEdges, ListEdges, NumListVertices, ListVertices, useBox);
}


// 0x005BFCD0
void phBoundTree::TestListEdges(const phBoundPolygonal *bound, const Matrix34 &boundMatrix, const Vector3 &center, const Matrix34 &matrix,
	phEdgeIntersection *intersections, int *count) const
{
	int room = MaxIntersections;
	Matrix34 local;
	local.DotTranspose(matrix, boundMatrix);
	for (int i = 0; i < NumListEdges; i++) {
		int index = ListEdges[i];
		const phPolyPair &edge = Edges[index];
		const Vector3 &start = Vertices[edge.Vertex1];
		const Vector3 &end = Vertices[edge.Vertex2];
		phSegment segment;
		{
			segment.StartPos.x = ((start.y * local.b.x + start.z * local.c.x) + start.x * local.a.x) + local.d.x;
			segment.StartPos.y = ((start.x * local.a.y + start.y * local.b.y) + start.z * local.c.y) + local.d.y;
			segment.StartPos.z = ((start.x * local.a.z + start.y * local.b.z) + start.z * local.c.z) + local.d.z;
		}
		{
			segment.EndPos.x = ((end.y * local.b.x + end.z * local.c.x) + end.x * local.a.x) + local.d.x;
			segment.EndPos.y = ((end.y * local.b.y + end.z * local.c.y) + end.x * local.a.y) + local.d.y;
			segment.EndPos.z = ((end.y * local.b.z + end.z * local.c.z) + end.x * local.a.z) + local.d.z;
		}
		int numHits = bound->FindIntersections(&segment, intersections, room > 1 ? intersections + 1 : 0);
		room -= numHits;
		for (int j = numHits; j; j--, intersections++) {
			intersections->StartPos.Set(segment.StartPos);
			intersections->EndPos.Set(segment.EndPos);
			intersections->PolygonBound = bound;
			intersections->Polygon = &bound->Polygons[intersections->Index];
			intersections->Edge = index;
			intersections->EdgeBound = this;
			intersections->IsVertex = false;
			intersections->IsInterior = false;
			intersections->Vertex1 = edge.Vertex1;
			intersections->Vertex2 = edge.Vertex2;
			intersections->EdgeNormal = GetEdgeNormal(index, intersections->EdgeNormal);
		}
	}
	*count = MaxIntersections - room;
}

// 0x005BFF20
bool phBoundQuadtree::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	Quadtree->FindPolys(center, radius, NumListPolygons, ListPolygons);
	return phCollisionPrim::SphereToPolygonal(center, radius, this, position, normal, depth);
}

// 0x005BFF70
bool phBoundQuadtree::TestHotdog(const Vector3 &start, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
	float &depth, bool isSweep) const
{
	float boundRadius = length * 0.5f + radius;
	Vector3 end;
	end.Add(start, axis);
	Matrix34 box;
	Vector3 center;
	float boxLength;
	FUN_005ce950(start, end, box, center, &boxLength);
	center.Set(box.d);
	box.d.Set(radius, boundRadius, radius);
	if (!isSweep)
		Quadtree->FindPolysAndEdges(center, boundRadius, box, NumListPolygons, ListPolygons, NumListEdges, ListEdges);
	else
		Quadtree->FindAll(center, boundRadius, box, NumListPolygons, ListPolygons, NumListEdges, ListEdges, NumListVertices, ListVertices,
			true);
	return phCollisionPrim::HotdogToPolygonal(start, axis, radius, length, this, position, normal, depth, isSweep);
}

// 0x005C06B0
phBoundQuadtree::phBoundQuadtree(datResource &resource) : phBoundTree(resource)
{
	resource.Place(Quadtree);
	new (Quadtree) phPolytree<phQuadtreeCell>(resource);
	Quadtree->Bound = this;
}


// 0x005C0810
bool phBoundQuadtree::TestImpactHotdog(phImpact *impact)
{
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	const phBound *boundB = impact->BoundB;
	const Matrix34 &lastMatrixB = impact->LastMatrixB;
	Vector3 offset;
	offset.Subtract(matrixB.d, matrixA.d);
	if (boundB->IsOffset) {
		Vector3 worldOffset;
		matrixB.Transform3x3(boundB->Offset, worldOffset);
		offset.Add(worldOffset);
	}
	Vector3 center;
	matrixA.UnTransform3x3(offset, center);
	float radius = boundB->Radius;
	FindParts(matrixB, lastMatrixB, boundB, matrixA, center);
	if (!NumListPolygons)
		return false;
	return phBoundPolygonal::TestImpactHotdog(impact);
}

// 0x005C0920
bool phBoundQuadtree::TestBoundQuadtreePoly(phImpact *impact, phEdgeIntersection *intersectionsA, int *countA,
	phEdgeIntersection *intersectionsB, int *countB)
{
	const Matrix34 &matrixB = *impact->MatrixB;
	const Matrix34 &matrixA = *impact->MatrixA;
	const phBoundPolygonal *boundB = (const phBoundPolygonal *)impact->BoundB;
	bool unknown08 = impact->Unknown08;
	const Matrix34 &lastMatrixB = impact->LastMatrixB;
	Vector3 worldOffset;
	boundB->GetWorldOffset(matrixB, worldOffset);
	Vector3 offset;
	offset.Subtract(worldOffset, matrixA.d);
	Vector3 center;
	matrixA.UnTransform3x3(offset, center);
	FindParts(matrixB, lastMatrixB, boundB, matrixA, center);
	if (!NumListPolygons)
		return false;
	TestListEdges(boundB, matrixB, center, matrixA, intersectionsA, countA);
	if (boundB->NumVertices <= 30) {
		Matrix34 localB(matrixB);
		localB.DotTranspose(matrixA);
		Matrix34 lastLocalB(lastMatrixB);
		lastLocalB.DotTranspose(matrixA);
		TestSmallBound(boundB, localB, lastLocalB, impact->Tolerance, intersectionsB, countB, unknown08);
	} else {
		Warningf("phBoundQuadtree::TestBoundQuadtreePoly - colliding bound is > 30 polygons");
	}
	return *countA + *countB > 0;
}

// 0x005C0AB0
bool phBoundQuadtree::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	return Quadtree->TestSegment(segment, intersection, maxDistance) ? true : false;
}

// 0x005C0AE0
bool phBoundQuadtree::TestSegments(phSegmentGroup &group) const
{
	return Quadtree->TestSegments(group) ? true : false;
}

// 0x005C0B00
phBoundQuadtree::~phBoundQuadtree()
{
	delete Quadtree;
}

// 0x005C0B30
bool phBoundQuadtree::TestImpactGeometry(phImpact *impact)
{
	bool isHit = false;
	int countA = 0;
	int countB = 0;
	if (TestBoundQuadtreePoly(impact, IntersectionsA, &countA, IntersectionsB, &countB)) {
		Vector3 offset(impact->MatrixB->d);
		offset.Subtract(impact->MatrixA->d);
		isHit = FindImpactsPolyToPoly(impact, offset, countA, countB);
	}
	return isHit;
}
