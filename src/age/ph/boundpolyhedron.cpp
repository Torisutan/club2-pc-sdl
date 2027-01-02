// The file name is a guess: a message of the exe calls the class phBoundPolyhedron. Names: see bound.h.
#include "ph/bound.h"
#include "core/output.h"
#include "ph/collisionprim.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/mathinertia.h"
#include "ph/octree.h"
#include "ph/polygon.h"
#include "ph/swap.h"
#include "ph/tolerance.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include "vector/vector4.h"
#include "vector/sumorder.h"
#include <float.h>
#include <SDL3/SDL_stdinc.h>
#include "data/timemgr.h"


phEdgeIntersection IntersectionsB[MaxIntersections];
phEdgeIntersection IntersectionsA[MaxIntersections];

// The names from here to HasSameSign are ours.
inline float Square(float x)
{
	return x * x;
}

void BackupAbyPenetration(phSegment &segment, float penetration);
bool IsSimilar(const float &a, const float &b);

inline bool IsLess(float a, float b)
{
	if (a < b)
		return true;
	return false;
}

inline bool HasSameSign(float a, float b) { return (~GetSignBit(a) ^ GetSignBit(b)) & 1; }

// 0x005B3D10
phBoundPolygonal::phBoundPolygonal()
{
	Vertices = 0;
	Polygons = 0;
	Edges = 0;
	Unknown58 = 0;
	NumListPolygons = -1;
	ListPolygons = 0;
	NumListEdges = -1;
	ListEdges = 0;
	NumListVertices = -1;
	ListVertices = 0;
}

// 0x005B3D50
void BackupDispByPenetration(Vector3 &start, const Vector3 &end, float penetration)
{
	float dx = start.x - end.x;
	float dy = start.y - end.y;
	float dz = start.z - end.z;
	float dist2 = dz * dz + dy * dy + dx * dx;
	if (penetration * penetration < dist2) {
		start.Subtract(end);
		start.Scale(penetration * 1.5f / sqrtf(dist2) + 1.0f);
		start.Add(end);
	} else {
		start.Subtract(end);
		start.Scale(2.0f);
		start.Add(end);
	}
}

// 0x005B3E30
float phBoundPolygonal::MaxDot(const Vector3 &direction, const Matrix34 &matrix, Vector3 &local) const
{
	local.x = direction.Dot(matrix.a);
	local.y = direction.Dot(matrix.b);
	local.z = direction.Dot(matrix.c);
	float max = -FLT_MAX;
	for (int i = NumVertices - 1; i >= 0; i--) {
		float dot = local.z * Vertices[i].z + local.y * Vertices[i].y + local.x * Vertices[i].x;
		if (dot > max)
			max = dot;
	}
	return max + direction.Dot(matrix.d);
}

// 0x005B3EF0
float phBoundPolygonal::MinDot(const Vector3 &direction, const Matrix34 &matrix, Vector3 &local) const
{
	Vector3 opposite;
	opposite.Negate(direction);
	return -MaxDot(opposite, matrix, local);
}

// 0x005B3F30
float phBoundPolygonal::GetExtent(const Vector3 &direction) const
{
	Vector3 normal;
	normal.Scale(direction, direction.InvLength());
	float max = 0.0f;
	for (int i = 0; i < NumVertices; i++) {
		float dot = normal.Dot(Vertices[i]);
		if (i == 0 || dot > max)
			max = dot;
	}
	return normal.Dot(Offset) + max;
}

// Whether the edge of a polygon, seen along an axis, passes a box around the origin at more than a distance.
// 0x005B3FC0
bool FUN_005b3fc0(float x1, float y1, float x2, float y2, float distance, float halfX, float halfY)
{
	float normalX = y2 - y1;
	float normalY = x1 - x2;
	if (normalX * x2 + normalY * y2 > 0.0f) {
		normalX = -normalX;
		normalY = -normalY;
	}
	if (normalX > 0.0f)
		halfX = -halfX;
	if (normalY > 0.0f)
		halfY = -halfY;
	float dot = (halfX - x2) * normalX + (halfY - y2) * normalY;
	if (dot < 0.0f)
		return false;
	return dot * dot > (normalX * normalX + normalY * normalY) * distance * distance;
}


// 0x005B4080
bool FUN_005b4080(const Vector3 &dir, const Vector3 &start, const Vector3 &halfSize, float distance)
{
	float t;
	Vector3 closest;
	FindClosestPointSegToOrigin(start, dir, &closest, &t);
	Vector3 corner(halfSize);
	if (closest.x < 0.0f)
		corner.x = -corner.x;
	if (closest.y < 0.0f)
		corner.y = -corner.y;
	if (closest.z < 0.0f)
		corner.z = -corner.z;
	Vector3 offset;
	FindClosestPointSegToPoint(start, dir, corner, &offset, &t);
	offset.Subtract(corner);
	if (offset.Mag2() > distance * distance && HasSameSign(offset.x, closest.x) && HasSameSign(offset.y, closest.y)
		&& HasSameSign(offset.z, closest.z))
		return true;
	return false;
}

// 0x005B41E0
bool phBoundPolygonal::FindEdgeIntersections(phImpact *impact, const Vector3 &offset, int &countA, int &countB) const
{
	const phBoundPolygonal *other = (const phBoundPolygonal *)impact->BoundB;
	const Matrix34 *matrixA = impact->MatrixA;
	const Matrix34 *matrixB = impact->MatrixB;
	Vector3 axisA;
	Vector3 axisB;
	float max = MaxDot(offset, *matrixA, axisA);
	float min = other->MinDot(offset, *matrixB, axisB);
	if (max < min)
		return false;
	float distanceB = matrixB->d.z * offset.z + matrixB->d.y * offset.y + matrixB->d.x * offset.x - max;
	float distanceA = min - (matrixA->d.z * offset.z + matrixA->d.y * offset.y + matrixA->d.x * offset.x);
	const Matrix34 *lastA = &impact->LastMatrixA;
	const Matrix34 *lastB = &impact->LastMatrixB;
	bool useLast = impact->Unknown08;
	TestBoundPolyPolyUseDotSmall(other, matrixA, lastA, matrixB, lastB, impact->Tolerance, IntersectionsA,
		&countA, distanceA, &axisA, useLast);
	other->TestBoundPolyPolyUseDotSmall(this, matrixB, lastB, matrixA, lastA, impact->Tolerance,
		IntersectionsB, &countB, distanceB, &axisB, useLast);
	return countA + countB > 0;
}

// 0x005B4330
void phBoundPolygonal::RewindSegments(bool useLast, const Matrix34 *matrix, const Matrix34 *lastMatrix, const Matrix34 *otherMatrix,
	const Matrix34 *lastOtherMatrix, Matrix34 *start, Matrix34 *end, int &vertex, int &edge) const
{
	Matrix34 inverse;
	if (useLast) {
		vertex = 0;
		inverse.FastInverse(*lastOtherMatrix);
		start->Dot(*lastMatrix, inverse);
	} else {
		vertex = NumVertices;
	}
	inverse.FastInverse(*otherMatrix);
	end->Dot(*matrix, inverse);
	edge = 0;
}

// 0x005B43B0
void phBoundPolygonal::RewindSegments(bool useLast, const Matrix34 *matrix, const Matrix34 *lastMatrix, Matrix34 *start, Matrix34 *end,
	int &vertex, int &edge) const
{
	if (useLast) {
		vertex = 0;
		start->Set(*lastMatrix);
	} else {
		vertex = NumVertices;
	}
	end->Set(*matrix);
	edge = 0;
}

// 0x005B4480
int phBoundPolygonal::GetNextSegment(phSegment &segment, int *index, const Matrix34 *start, const Matrix34 *end, float margin,
	float minDot, const Vector3 *axis, unsigned char *states, Vector3 *vertices, int &vertex, int &edge) const
{
	for (;;) {
		if (vertex < NumVertices) {
			if (states[vertex]) {
				vertex++;
				continue;
			}
			const Vector3 &position = Vertices[vertex];
			TransformInOrder<231, 123, 123>(segment.StartPos, position, *start);
			segment.EndPos.Set(vertices[vertex]);
			BackupAbyPenetration(segment, margin);
			segment.Flag = 0;
			*index = vertex;
			vertex++;
			return -1;
		}
		if (edge < NumEdges) {
			int vertex1 = Edges[edge].Vertex1;
			int vertex2 = Edges[edge].Vertex2;
			int state1 = states[vertex1];
			int state2 = states[vertex2];
			Vector3 &position1 = vertices[vertex1];
			Vector3 &position2 = vertices[vertex2];
			if (state1 && state2) {
				edge++;
				continue;
			}
			if (state1 == 1) {
				const Vector3 &position = Vertices[vertex1];
				position1.Dot(position, *end);
				states[vertex1] = 2;
			}
			if (state2 == 1) {
				const Vector3 &position = Vertices[vertex2];
				position2.Dot(position, *end);
				states[vertex2] = 2;
			}
			segment.StartPos.Set(position1);
			segment.EndPos.Set(position2);
			segment.Flag = 1;
			*index = edge++;
			return 1;
		}
		return 0;
	}
}

// 0x005B46F0
void phBoundPolygonal::CheckSaveEdgeEdge(phEdgeIntersection *intersection, int index, bool isFirst, bool isSaved,
	const Vector3 &unknown74, const Vector3 &position, const Vector3 &point, const Vector3 &unknown80, float unknown8c, float distance2,
	bool unknown90_2, float unknown68, float maxUnknown68)
{
	if (intersection->IsInterior || intersection->Unknown90_7)
		return;
	float dot;
	if (isFirst) {
		Vector3 offset(point);
		offset.Subtract(intersection->Position);
		dot = offset.Dot(intersection->Normal);
		if (intersection->Unknown6C >= 0 && dot <= intersection->Unknown70 && intersection->Unknown68 <= maxUnknown68
			&& intersection->Unknown90_2)
			return;
	} else {
		if (isSaved)
			return;
		if (intersection->Depth * 1.2f < unknown8c)
			return;
		if (intersection->Unknown68 <= maxUnknown68)
			return;
		Vector3 offset(point);
		offset.Subtract(intersection->Position);
		dot = offset.Dot(intersection->Normal);
		if (intersection->Unknown6C >= 0) {
			if (dot * dot + distance2 * 4.0f
				>= Square(intersection->Unknown70) + Square(intersection->Unknown8C) * 4.0f)
				return;
		} else {
			if (dot * dot + distance2 >= intersection->Depth * intersection->Depth)
				return;
		}
	}
	intersection->Unknown68 = unknown68;
	intersection->Unknown80 = unknown80;
	intersection->Unknown90_2 = unknown90_2;
	intersection->Unknown8C = unknown8c;
	intersection->Unknown74 = unknown74;
	intersection->Unknown70 = dot;
	intersection->Unknown6C = index;
	intersection->Position.Set(position);
}


bool FUN_005b3fc0(float x1, float y1, float x2, float y2, float distance, float halfX, float halfY);

void BackupDispByPenetration(Vector3 &start, const Vector3 &end, float penetration);

void MakeBsInside(phEdgeIntersection *intersections, int count);

void FUN_005bdd50(const Matrix34 &last, const Matrix34 &matrix, const Vector3 &point, Vector3 &moved);

void FUN_005bd9d0(const Vector3 &startA, const Vector3 &endA, const Vector3 &directionA, const Vector3 &startB, const Vector3 &endB,
	const Vector3 &directionB, Vector3 &normal, Vector3 &positionA, Vector3 &positionB, float *distance, bool *isHit);

static const float CosineFactor = 0.04f;

// 0x005B48B0
bool FindSlideEdge(const phEdgeIntersection *intersection, const Vector3 &movement, float radius, const Matrix34 &polygonMatrix,
	const Matrix34 &matrix, const Vector3 &direction, Vector3 &normal, Vector3 &position, float *depth, int *edge, bool *isOnWay)
{
	const phPolygon *polygon = intersection->Polygon;
	Vector3 localNormal;
	UnTransform3x3InOrder<123, 132, 132>(localNormal, intersection->EdgeNormal, matrix);
	if (localNormal.Dot(polygon->Normal) > 0.0f)
		return false;
	Vector3 point(intersection->Position);
	Vector3 localMovement(movement);
	{
		Vector3 before(localMovement);
		localMovement.x = (before.x * matrix.a.x + before.z * matrix.c.x) + before.y * matrix.b.x;
		localMovement.y = (before.x * matrix.a.y + before.z * matrix.c.y) + before.y * matrix.b.y;
		localMovement.z = (before.x * matrix.a.z + before.z * matrix.c.z) + before.y * matrix.b.z;
	}
	TransformInOrder<231, 132, 132>(point, point, matrix);
	Vector3 localDirection(direction);
	{
		Vector3 before(localDirection);
		localDirection.x = (before.x * matrix.a.x + before.z * matrix.c.x) + before.y * matrix.b.x;
		localDirection.y = (before.x * matrix.a.y + before.y * matrix.b.y) + before.z * matrix.c.y;
		localDirection.z = (before.x * matrix.a.z + before.z * matrix.c.z) + before.y * matrix.b.z;
	}
	Vector3 slide;
	slide.Scale(localDirection, -(localDirection.x * localMovement.x + localDirection.y * localMovement.y + localDirection.z * localMovement.z));
	slide.Add(localMovement);
	Vector3 cross;
	cross.Cross(localDirection, polygon->Normal);
	float mag2 = (cross.x * cross.x + cross.y * cross.y + cross.z * cross.z);
	float cosine = fabsf((polygon->Normal.z * localDirection.z + polygon->Normal.y * localDirection.y + polygon->Normal.x * localDirection.x));
	if (cosine != 0.0f) {
		if (!(mag2 < 1e-6f)) {
			Vector3 side;
			side.Scale(cross, -(((slide.x * cross.x + slide.y * cross.y) + slide.z * cross.z) / mag2));
			side.Add(slide);
			cosine = 1.0f / cosine - 1.0f;
			slide.AddScaled(side, cosine);
		}
	} else {
		slide.Zero();
	}
	const phBoundPolygonal *bound = (const phBoundPolygonal *)intersection->PolygonBound;
	int isQuad = polygon->IsQuad();
	Vector3 previous(bound->Vertices[polygon->GetVertexIndex(isQuad + 2)]);
	int numVertices = isQuad + 3;
	float minTime = FLT_MAX;
	float minDistance = FLT_MAX;
	int firstSide = -1;
	int nearestSide = -1;
	for (int i = 0; i < numVertices; i++) {
		const Vector3 &vertex = bound->Vertices[polygon->GetVertexIndex(i)];
		previous.Subtract(vertex);
		previous.Normalize();
		Vector3 sideNormal;
		sideNormal.Cross(previous, polygon->Normal);
		Vector3 offset;
		offset.Subtract(point, vertex);
		float distance = Dot132(offset, sideNormal);
		float left = distance - radius;
		if (left < 0.0f)
			left = 0.0f;
		float speed = slide.Dot(sideNormal);
		if (speed > 0.0f && speed * minTime > left) {
			firstSide = i;
			minTime = left / speed;
		}
		if (distance < minDistance) {
			minDistance = distance;
			nearestSide = i;
		}
		previous.Set(vertex);
	}
	int corner;
	if (minTime < datTimeManager::GetSeconds() * 1.5f) {
		corner = firstSide;
		*isOnWay = true;
	} else {
		*isOnWay = false;
		if (nearestSide < 0)
			return false;
		corner = nearestSide;
	}
	int side = corner > 0 ? corner - 1 : numVertices - 1;
	Vector3 start(bound->Vertices[intersection->Polygon->GetVertexIndex(side)]);
	{
		Vector3 before(start);
		start.x = ((before.x * polygonMatrix.a.x + before.y * polygonMatrix.b.x) + before.z * polygonMatrix.c.x) + polygonMatrix.d.x;
		start.y = ((before.x * polygonMatrix.a.y + before.y * polygonMatrix.b.y) + before.z * polygonMatrix.c.y) + polygonMatrix.d.y;
		start.z = ((before.x * polygonMatrix.a.z + before.y * polygonMatrix.b.z) + before.z * polygonMatrix.c.z) + polygonMatrix.d.z;
	}
	Vector3 end(bound->Vertices[intersection->Polygon->GetVertexIndex(corner)]);
	{
		Vector3 before(end);
		end.x = ((before.y * polygonMatrix.b.x + before.z * polygonMatrix.c.x) + before.x * polygonMatrix.a.x) + polygonMatrix.d.x;
		end.y = ((before.y * polygonMatrix.b.y + before.z * polygonMatrix.c.y) + before.x * polygonMatrix.a.y) + polygonMatrix.d.y;
		end.z = ((before.y * polygonMatrix.b.z + before.z * polygonMatrix.c.z) + before.x * polygonMatrix.a.z) + polygonMatrix.d.z;
	}
	Vector3 sideDirection;
	sideDirection.Subtract(end, start);
	Vector3 edgeDirection(intersection->EndPos);
	edgeDirection.Subtract(intersection->StartPos);
	Vector3 positionA, positionB;
	bool isHit;
	FUN_005bd9d0(start, end, sideDirection, intersection->StartPos, intersection->EndPos, edgeDirection, normal, positionA, positionB,
		depth, &isHit);
	if (isHit) {
		const phBoundPolygonal *edgeBound = (const phBoundPolygonal *)intersection->EdgeBound;
		float edgeCosine = edgeBound->GetEdgeCosine(intersection->Edge);
		if (normal.Dot(intersection->EdgeNormal) < CosineFactor + 0.001f - edgeCosine) {
			int sideEdge = polygon->Edges[side];
			Vector3 middle;
			middle.Add(positionA, positionB);
			position.Scale(middle, 0.5f);
			*edge = sideEdge;
			return true;
		}
	}
	return false;
}

// Adds an intersection for each edge between two polygons that were hit, if the other bound has not hit it. Returns how many.
// 0x005B5020
int phBoundPolygonal::AddInteriorEdges(phEdgeIntersection *intersections, int count, const phEdgeIntersection *hits, int numHits) const
{
	int i;
	int numAdded = 0;
	for (i = 0; i < numHits; i++) {
		int index = hits[i].Index;
		int j;
		bool isKnown = false;
		for (j = 0; j < i; j++) {
			if (hits[j].Index == index) {
				isKnown = true;
				break;
			}
		}
		if (isKnown)
			continue;
		const phPolygon *polygon = hits[i].Polygon;
		int numVertices = polygon->GetNumVertices();
		bool isInside[4];
		for (j = 0; j < numVertices; j++) {
			int vertex = polygon->GetVertexIndex(j);
			isInside[j] = false;
			for (int k = 0; k < count; k++) {
				if (intersections[k].Vertex1 == vertex) {
					if (intersections[k].IsFront) {
						isInside[j] = false;
						break;
					}
					isInside[j] = true;
				} else if (intersections[k].Vertex2 == vertex) {
					if (!intersections[k].IsFront) {
						isInside[j] = false;
						break;
					}
					isInside[j] = true;
				}
			}
		}
		int corner1;
		int corner2;
		if (isInside[0]) {
			if (isInside[1]) {
				corner1 = 0;
				corner2 = 1;
			} else {
				if (!isInside[numVertices - 1])
					continue;
				corner1 = numVertices - 1;
				corner2 = 0;
			}
		} else if (isInside[1]) {
			if (!isInside[2] || (numVertices == 4 && isInside[3]))
				continue;
			corner1 = 1;
			corner2 = 2;
		} else {
			if (numVertices != 4 || !isInside[2] || !isInside[3])
				continue;
			corner1 = 2;
			corner2 = 3;
		}
		if (count + numAdded >= MaxIntersections)
			break;
		phEdgeIntersection &added = intersections[count + numAdded];
		added.Position.Zero();
		added.Normal.Set(1.0f, 0.0f, 0.0f);
		added.IsVertex = false;
		added.IsInterior = true;
		added.Edge = polygon->Edges[corner1];
		added.Distance = 0.0f;
		added.Vertex1 = polygon->GetVertexIndex(corner1);
		added.Vertex2 = polygon->GetVertexIndex(corner2);
		added.StartPos = Vertices[added.Vertex1];
		added.EndPos = Vertices[added.Vertex2];
		added.EdgeNormal = GetEdgeNormal(added.Edge);
		added.EdgeBound = this;
		added.Index = 0;
		added.Polygon = 0;
		numAdded++;
	}
	return numAdded;
}

// 0x005B52B0
void phBoundPolygonal::GetNextEdgeIsect(int &index, phEdgeIntersection *&intersection, bool isPair)
{
	if (isPair) {
		index += 2;
		intersection += 2;
	} else {
		index++;
		intersection++;
	}
}

// 0x005B52E0
void phBoundPolygonal::AddVertexContact(const phEdgeIntersection *intersection, phImpactContact *&contact, int &room, bool isA)
{
	// The original takes the length of the start minus itself, so that the last test is always false.
	if (room > 0 && (intersection->Unknown90_6 || intersection->Distance > 0.75f
		|| Square(intersection->Depth) < intersection->StartPos.Dist2(intersection->StartPos) * 0.04f)) {
		if (isA) {
			contact->Type = phImpactContact::POINT_FACE;
			contact->Normal = intersection->Normal;
			contact->IndexA = intersection->Vertex2;
			contact->IndexB = intersection->Index;
			contact->PositionA.Set(intersection->EndPos);
			contact->PositionB.Set(intersection->Position);
		} else {
			contact->Type = phImpactContact::FACE_POINT;
			contact->Normal.Negate(intersection->Normal);
			contact->IndexA = intersection->Index;
			contact->IndexB = intersection->Vertex2;
			contact->PositionA.Set(intersection->Position);
			contact->PositionB.Set(intersection->EndPos);
		}
		contact->PartA = -1;
		contact->PartB = -1;
		contact->Depth = intersection->Depth;
		room--;
		contact++;
	}
}

// Turns the vector with one of four orders of the sums. Our name.
static void Transform3x3InTurn(int turn, Vector3 &v, const Matrix34 &matrix)
{
	switch (turn & 3) {
	case 0:
		Transform3x3InOrder<231, 132, 123>(v, v, matrix);
		break;
	case 1:
		Transform3x3InOrder<123, 123, 123>(v, v, matrix);
		break;
	case 2:
		Transform3x3InOrder<123, 132, 231>(v, v, matrix);
		break;
	case 3:
		Transform3x3InOrder<123, 231, 123>(v, v, matrix);
		break;
	}
}

// Takes intersections from the space of one bound to another. Our name.
// The original compiler unrolled the loop by four and took the four orders in turn, except for the first vector of two steps.
// 0x005B5440
static void TransformIntersections(const Matrix34 &matrix, phEdgeIntersection *intersections, int count)
{
	int unrolled = count & ~3;
	for (int i = 0; i < count; i++) {
		phEdgeIntersection &intersection = intersections[i];
		int turn = i < unrolled ? i % 4 * 5 : 15;
		if (i >= unrolled)
			Transform3x3InOrder<132, 231, 231>(intersection.StartPos, intersection.StartPos, matrix);
		else if (i % 4 == 1)
			Transform3x3InOrder<132, 132, 231>(intersection.StartPos, intersection.StartPos, matrix);
		else
			Transform3x3InTurn(turn, intersection.StartPos, matrix);
		intersection.StartPos.Add(matrix.d);
		Transform3x3InTurn(turn + 1, intersection.EndPos, matrix);
		intersection.EndPos.Add(matrix.d);
		if (!intersection.IsInterior) {
			Transform3x3InTurn(turn + 2, intersection.Position, matrix);
			intersection.Position.Add(matrix.d);
			Transform3x3InTurn(turn + 3, intersection.Normal, matrix);
		} else {
			Transform3x3InTurn(turn + 4, intersection.EdgeNormal, matrix);
		}
	}
}

// 0x005B5E80
void phBoundPolygonal::ResetVertNeedsH(phEdgeIntersection *a, phEdgeIntersection *b, bool isPairA, bool isPairB)
{
	a->NeedsH = false;
	if (isPairA)
		a[1].NeedsH = false;
	if (b) {
		b->NeedsH = false;
		if (isPairB)
			b[1].NeedsH = false;
	}
}

// 0x005B5EC0
void phBoundPolygonal::ResetVertNeedsH(phEdgeIntersection *a, phEdgeIntersection *b, bool isPairA, bool isPairB, float depth)
{
	depth *= 0.5f;
	if (a->Depth > depth)
		a->NeedsH = false;
	if (isPairA && a[1].Depth > depth)
		a[1].NeedsH = false;
	if (b) {
		if (b->Depth > depth)
			b->NeedsH = false;
		if (isPairB && b[1].Depth > depth)
			b[1].NeedsH = false;
	}
}


// 0x005B5F50
int phBoundPolygonal::RemoveVertexContacts(phImpact *impact, int count, int edgeA, int edgeB) const
{
	const phBoundPolygonal *other = (const phBoundPolygonal *)impact->BoundB;
	int vertexA1 = Edges[edgeA].Vertex1;
	int vertexA2 = Edges[edgeA].Vertex2;
	int vertexB1 = other->Edges[edgeB].Vertex1;
	int vertexB2 = other->Edges[edgeB].Vertex2;
	int numRemoved = 0;
	for (int i = impact->NumOldContacts; i < count; i++) {
		const phImpactContact &contact = impact->Contacts[i];
		Vector3 direction;
		Vector3 worldDirection;
		Vector3 worldNormal;
		if (contact.Type == phImpactContact::POINT_FACE) {
			if (contact.IndexA == vertexA1)
				direction.Subtract(Vertices[vertexA1], Vertices[vertexA2]);
			else if (contact.IndexA == vertexA2)
				direction.Subtract(Vertices[vertexA2], Vertices[vertexA1]);
			else
				continue;
			impact->MatrixA->Transform3x3(direction, worldDirection);
			direction.Set(GetEdgeNormal(edgeA, direction));
			Transform3x3InOrder<231, 231, 231>(worldNormal, direction, *impact->MatrixA);
			direction.Set(contact.Normal);
			float dot = worldDirection.Dot(direction);
			if (fabsf(dot) > 1e-6f && !HasSameSign(worldNormal.Dot(direction), dot)) {
				impact->RemoveContact(i);
				numRemoved++;
				count--;
			}
		} else {
			if (contact.IndexB == vertexB1)
				direction.Subtract(other->Vertices[vertexB1], other->Vertices[vertexB2]);
			else if (contact.IndexB == vertexB2)
				direction.Subtract(other->Vertices[vertexB2], other->Vertices[vertexB1]);
			else
				continue;
			impact->MatrixB->Transform3x3(direction, worldDirection);
			// The original asks this bound, not the other one.
			direction.Set(GetEdgeNormal(edgeB, direction));
			Transform3x3InOrder<231, 231, 231>(worldNormal, direction, *impact->MatrixB);
			direction.Negate(contact.Normal);
			float dot = worldDirection.Dot(direction);
			if (fabsf(dot) > 1e-6f && !HasSameSign(worldNormal.Dot(direction), dot)) {
				impact->RemoveContact(i);
				numRemoved++;
				count--;
			}
		}
	}
	return numRemoved;
}

// 0x005B6380
float phBoundPolygonal::GetVolume() const
{
	float volume = 0.0f;
	for (int i = 0; i < NumPolygons; i++) {
		const phPolygon &polygon = Polygons[i];
		float height = polygon.Normal.Dot(Vertices[polygon.GetVertexIndex(0)]);
		volume += height * polygon.Area;
	}
	return volume * (1.0f / 3.0f);
}

// 0x005B63D0
Vector3 phBoundPolygonal::ComputeAngInertia(float mass) const
{
	Vector3 angInertia;
	ComputePolyhedronAngInertia(mass, Vertices, Polygons, NumPolygons, Centroid, angInertia, 0, 0);
	return angInertia;
}

// 0x005B6420
bool phBoundPolygonal::DetectSegment(const phSegment *segment, float maxDistance) const
{
	for (int i = NumPolygons - 1; i >= 0; i--) {
		phIntersection intersection;
		if (Polygons[i].TestSegmentDirected(Vertices, *segment, &intersection, maxDistance))
			return true;
	}
	return false;
}

// 0x005B6480
bool phBoundPolygonal::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	if (!intersection || segment->Flag == 2)
		return DetectSegment(segment, maxDistance);
	bool isHit = false;
	for (int i = NumPolygons - 1; i >= 0; i--) {
		if (Polygons[i].TestSegmentDirected(Vertices, *segment, intersection, maxDistance)) {
			isHit = true;
			intersection->Index = i;
			maxDistance = intersection->Distance;
		}
	}
	return isHit;
}

// 0x005B6510
bool phBoundPolygonal::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	return phCollisionPrim::SphereToPolygonal(center, radius, this, position, normal, depth);
}

// 0x005B6540
bool phBoundPolygonal::TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position,
	Vector3 &normal, float &depth, bool isSweep) const
{
	return phCollisionPrim::HotdogToPolygonal(center, axis, radius, length, this, position, normal, depth, isSweep);
}

// 0x005B6580
void phBoundPolygonal::GetAllSegments(float radius2, DispSegment *dispSegment, Segment *segment, const Matrix34 &matrix, float minDot,
	const Vector3 &axis, unsigned char *states, const Vector4 *points, int &numDispSegments, int &numSegments) const
{
	int i;
	for (i = NumVertices - 1; i >= 0; i--)
		states[i] = IsLess(Vertices[i].Dot(axis), minDot);
	numDispSegments = 0;
	if (dispSegment) {
		for (i = NumVertices - 1; i >= 0; i--) {
			if (!states[i]) {
				const Vector3 &vertex = Vertices[i];
				TransformInOrder<231, 123, 123>(dispSegment->Start, vertex, matrix);
				if (phCollisionPrim::SegmentSphereTest(radius2, dispSegment->Start, (const Vector3 &)points[i])) {
					dispSegment->Vertex = (unsigned short)i;
					dispSegment->Polygon = 0xffff;
					dispSegment->Distance = 2.0f;
					dispSegment++;
					numDispSegments++;
				}
			}
		}
	}
	numSegments = 0;
	for (i = NumEdges - 1; i >= 0; i--) {
		int vertex1 = Edges[i].Vertex1;
		int vertex2 = Edges[i].Vertex2;
		if (!states[vertex1] || !states[vertex2]) {
			if (phCollisionPrim::SegmentSphereTest(radius2, (const Vector3 &)points[vertex1], (const Vector3 &)points[vertex2])) {
				states[vertex1] <<= states[vertex1] & 1;
				states[vertex2] <<= states[vertex2] & 1;
				segment->Edge = i;
				segment->InPolygon = 0xffff;
				segment->OutPolygon = 0xffff;
				segment->InDistance = 2.0f;
				segment->OutDistance = -1.0f;
				segment++;
				numSegments++;
			}
		}
	}
}


inline int HasOppositeSign(const float &a, const float &b) { return (*(const int *)&a ^ *(const int *)&b) & 0x80000000; }

// 0x005B6790
void phBoundPolygonal::TestBoundPolyPolyUseDotSmall(const phBoundPolygonal *other, const Matrix34 *matrix, const Matrix34 *lastMatrix,
	const Matrix34 *otherMatrix, const Matrix34 *lastOtherMatrix, float margin, phEdgeIntersection *intersections, int *count,
	float minDot, const Vector3 *axis, bool useLast) const
{
	unsigned char *states = (unsigned char *)alloca(NumVertices);
	int numPoints = (NumVertices + 3) & ~3;
	Vector4 *points = (Vector4 *)alloca(numPoints * sizeof(Vector4));
	float *dots = (float *)alloca(numPoints * sizeof(float));
	Segment *segments = (Segment *)alloca(NumEdges * sizeof(Segment));
	DispSegment *dispSegments;
	Matrix34 inverse;
	Matrix34 toOther;
	Matrix34 lastToOther;
	inverse.FastInverse(*otherMatrix);
	toOther.Dot(*matrix, inverse);
	if (useLast) {
		dispSegments = (DispSegment *)alloca(NumVertices * sizeof(DispSegment));
		inverse.FastInverse(*lastOtherMatrix);
		lastToOther.Dot(*lastMatrix, inverse);
	} else {
		dispSegments = 0;
	}
	toOther.Transform4(Vertices, points, (NumVertices + 3) & ~3);
	int numDispSegments;
	int numSegments;
	float radius = other->GetOverhang();
	GetAllSegments(radius * radius, dispSegments, segments, lastToOther, minDot, *axis, states, points, numDispSegments, numSegments);

	const Vector3 *vertices = other->Vertices;
	const phPolygon *polygons = other->Polygons;
	int i;
	for (i = other->NumPolygons - 1; i >= 0; i--) {
		const phPolygon &polygon = polygons[i];
		Vector4 corner;
		corner.Set(vertices[polygon.GetVertexIndex(0)], 1.0f);
		Vector4 normal;
		normal.Set(polygon.Normal, 1.0f);
		int j;
		for (j = NumVertices - 1; j >= 0; j--) {
			if (states[j] != 1) {
				Vector3 offset;
				offset.Set(points[j].x - corner.x, points[j].y - corner.y, points[j].z - corner.z);
				dots[j] = Dot132(offset, (const Vector3 &)normal);
			}
		}
		for (j = numDispSegments - 1; j >= 0; j--) {
			DispSegment &segment = dispSegments[j];
			int vertex = segment.Vertex;
			if (dots[vertex] < 0.0f) {
				Vector3 offset;
				offset.Set(segment.Start.x - corner.x, segment.Start.y - corner.y, segment.Start.z - corner.z);
				float dot = Dot132(offset, (const Vector3 &)normal);
				if (!(dot > 0.0f)) {
					if (dot <= margin * -1.5f)
						continue;
					BackupDispByPenetration(segment.Start, (const Vector3 &)points[vertex], margin);
					offset.Set(segment.Start.x - corner.x, segment.Start.y - corner.y, segment.Start.z - corner.z);
					dot = Dot132(offset, (const Vector3 &)normal);
				}
				if (dot > 0.0f) {
					float change = dot - dots[vertex];
					if (change != 0.0f) {
						float t = dot / change;
						if (t < segment.Distance && polygon.DetectSegmentDirected(vertices, segment.Start, (const Vector3 &)points[vertex])) {
							segment.Distance = t;
							segment.Polygon = (unsigned short)i;
							segment.Depth = -dots[vertex];
						}
					}
				}
			}
		}
		for (j = numSegments - 1; j >= 0; j--) {
			Segment &segment = segments[j];
			int vertex1 = Edges[segment.Edge].Vertex1;
			int vertex2 = Edges[segment.Edge].Vertex2;
			if (HasOppositeSign(dots[vertex1], dots[vertex2])) {
				float change = dots[vertex1] - dots[vertex2];
				if (change != 0.0f) {
					float t = dots[vertex1] / change;
					if ((t > segment.OutDistance || t < segment.InDistance)
						&& polygon.DetectSegmentUndirected(vertices, (const Vector3 &)points[vertex1], (const Vector3 &)points[vertex2])) {
						if (t <= segment.InDistance && (dots[vertex1] > 0.0f || t < segment.InDistance)) {
							segment.InPolygon = (unsigned short)i;
							segment.InDistance = t;
							if (dots[vertex1] >= 0.0f)
								segment.InDepth = -dots[vertex2];
							else
								segment.InDepth = dots[vertex1];
						}
						if (t >= segment.OutDistance && (dots[vertex1] < 0.0f || t > segment.OutDistance)) {
							segment.OutPolygon = (unsigned short)i;
							segment.OutDistance = t;
							if (dots[vertex1] >= 0.0f)
								segment.OutDepth = -dots[vertex2];
							else
								segment.OutDepth = dots[vertex1];
						}
					}
				}
			}
		}
	}

	int numHits = 0;
	for (i = 0; i < numDispSegments; i++) {
		const DispSegment &segment = dispSegments[i];
		if (segment.Polygon != 0xffff) {
			numHits++;
			int vertex = segment.Vertex;
			intersections->Distance = segment.Distance;
			intersections->Depth = segment.Depth;
			intersections->IsFront = true;
			intersections->StartPos.Set(segment.Start);
			intersections->EndPos.Set((const Vector3 &)points[vertex]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = other;
			intersections->Index = segment.Polygon;
			intersections->Polygon = &other->Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->EdgeBound = this;
			intersections->Edge = vertex;
			intersections->IsVertex = true;
			intersections->IsInterior = false;
			intersections->Vertex1 = -1;
			intersections->Vertex2 = vertex;
			intersections++;
		}
	}
	for (i = 0; i < numSegments; i++) {
		const Segment &segment = segments[i];
		if (segment.InPolygon != 0xffff) {
			numHits++;
			intersections->Distance = segment.InDistance;
			if (segment.InDepth <= 0.0f) {
				intersections->Depth = -segment.InDepth;
				intersections->IsFront = false;
			} else {
				intersections->Depth = segment.InDepth;
				intersections->IsFront = true;
			}
			int edge = segment.Edge;
			const phPolyPair &pair = Edges[edge];
			intersections->StartPos.Set((const Vector3 &)points[pair.Vertex1]);
			intersections->EndPos.Set((const Vector3 &)points[pair.Vertex2]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = other;
			intersections->Index = segment.InPolygon;
			intersections->Polygon = &other->Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = edge;
			intersections->EdgeBound = this;
			intersections->IsVertex = false;
			intersections->IsInterior = false;
			intersections->Vertex1 = pair.Vertex1;
			intersections->Vertex2 = pair.Vertex2;
			intersections->EdgeNormal = GetEdgeNormal(edge);
			matrix->Transform3x3(intersections->EdgeNormal);
			intersections++;
		}
		if (segment.OutPolygon != 0xffff && segment.OutPolygon != segment.InPolygon) {
			numHits++;
			intersections->Distance = segment.OutDistance;
			if (segment.OutDepth <= 0.0f) {
				intersections->Depth = -segment.OutDepth;
				intersections->IsFront = false;
			} else {
				intersections->Depth = segment.OutDepth;
				intersections->IsFront = true;
			}
			int edge = segment.Edge;
			const phPolyPair &pair = Edges[edge];
			intersections->StartPos.Set((const Vector3 &)points[pair.Vertex1]);
			intersections->EndPos.Set((const Vector3 &)points[pair.Vertex2]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = other;
			intersections->Index = segment.OutPolygon;
			intersections->Polygon = &other->Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = edge;
			intersections->EdgeBound = this;
			intersections->IsVertex = false;
			intersections->IsInterior = false;
			intersections->Vertex1 = pair.Vertex1;
			intersections->Vertex2 = pair.Vertex2;
			intersections->EdgeNormal = GetEdgeNormal(edge);
			matrix->Transform3x3(intersections->EdgeNormal);
			intersections++;
		}
	}
	*count = numHits;
}

// 0x005B7230
float phBoundPolygonal::ComputeDistance(const Vector3 &point, int index, Vector3 &normal) const
{
	Vector3 edge;
	const phPolygon &polygon = Polygons[index];
	normal.Set(polygon.Normal);
	Vector3 offset(point);
	int last = polygon.GetVertexIndex(0);
	offset.Subtract(Vertices[last]);
	float distance = offset.Dot(normal);
	for (int i = polygon.GetNumVertices() - 1; i >= 0; i--) {
		int vertex = polygon.GetVertexIndex(i);
		edge.Subtract(Vertices[vertex], Vertices[last]);
		offset.Subtract(point, Vertices[vertex]);
		edge.Cross(offset);
		if (!HasSameSign(edge.Dot(normal), distance)) {
			int previous = polygon.GetVertexIndex(0);
			float t = 0.0f;
			float min = FLT_MAX;
			for (i = polygon.GetNumVertices() - 1; i >= 0; i--) {
				vertex = polygon.GetVertexIndex(i);
				edge.Subtract(Vertices[vertex], Vertices[previous]);
				t = FindTValueSegToPoint(Vertices[vertex], edge, point);
				if (t <= 0.0f) {
					offset.Subtract(point, Vertices[vertex]);
				} else if (t >= 1.0f) {
					offset.Subtract(point, Vertices[previous]);
				} else {
					edge.Scale(t);
					edge.Add(Vertices[vertex]);
					offset.Subtract(point, edge);
				}
				t = offset.Mag2();
				if (t < min) {
					min = t;
					normal.Set(offset);
				}
				previous = vertex;
			}
			// The original takes the last one, not the smallest.
			float length = sqrtf(t);
			normal.Scale(1.0f / length);
			return length;
		}
		last = vertex;
	}
	return fabsf(distance);
}

// 0x005B7620
bool phBoundPolygonal::TestImpactSphere(phImpact *impact)
{
	Vector3 center, worldOffset, localOffset, worldMovement, movement, positionA, positionB, normal, start, difference, offset, polygonNormal;
	const Matrix34 &matrixB = *impact->MatrixB;
	const Matrix34 &matrixA = *impact->MatrixA;
	const phBound *boundB = impact->BoundB;
	offset.Set(matrixB.d);
	offset.Subtract(matrixA.d);
	center.Dot3x3Transpose(offset, matrixA);
	if (boundB->IsOffset) {
		{
			worldOffset.x = (boundB->Offset.y * matrixB.b.x + boundB->Offset.z * matrixB.c.x) + boundB->Offset.x * matrixB.a.x;
			worldOffset.y = (boundB->Offset.y * matrixB.b.y + boundB->Offset.z * matrixB.c.y) + boundB->Offset.x * matrixB.a.y;
			worldOffset.z = (boundB->Offset.y * matrixB.b.z + boundB->Offset.z * matrixB.c.z) + boundB->Offset.x * matrixB.a.z;
		}
		matrixA.UnTransform3x3(worldOffset, localOffset);
		center.Add(localOffset);
	}
	ComputeRelativeMovement(matrixA, impact->LastMatrixA, impact->LastMatrixB, offset, worldMovement);
	UnTransform3x3InOrder<123, 231, 231>(movement, worldMovement, matrixA);
	bool isHit = false;
	int numPolygons = !Unknown58 ? NumPolygons : NumListPolygons;
	for (int i = 0; i < numPolygons; i++) {
		int index = Unknown58 ? ListPolygons[i] : i;
		int numVertices = Polygons[index].GetNumVertices();
		Vector3 vertices[4];
		for (int j = 0; j < numVertices; j++)
			vertices[j].Set(Vertices[Polygons[index].GetVertexIndex(j)]);
		polygonNormal.Set(Polygons[index].Normal);
		float radius = boundB->Radius;
		int part;
		float depth;
		int type;
		int result = FindImpactPolygonToSphere(center, radius, vertices, numVertices, polygonNormal, positionB, positionA, &part, normal, &depth);
		if (result == 0) {
			normal.Negate();
			part = Polygons[index].GetVertexIndex(part);
			type = phImpactContact::POINT_FACE;
		} else if (result == 1) {
			normal.Negate();
			part = Polygons[index].Edges[part];
			type = phImpactContact::EDGE_EDGE;
		} else if (result == 2) {
			normal.Negate();
			part = index;
			type = phImpactContact::FACE_POINT;
		} else if ((polygonNormal.z * movement.z + polygonNormal.y * movement.y + polygonNormal.x * movement.x) < 0.0f) {
			start.Subtract(center, movement);
			phSegment segment;
			segment.Set(start, center);
			phIntersection intersection;
			if (!Polygons[index].TestSegmentDirected(Vertices, segment, &intersection, 2.0f))
				continue;
			positionB.Set(center);
			positionB.SubtractScaled(polygonNormal, boundB->Radius);
			difference.Subtract(vertices[0], positionB);
			depth = difference.Dot(polygonNormal);
			positionA.AddScaled(positionB, polygonNormal, depth);
			normal.Negate(polygonNormal);
			part = index;
			type = phImpactContact::FACE_POINT;
		} else {
			continue;
		}
		isHit = true;
		if (impact->AddContact(0, 1, positionA, positionB, normal, depth, type, part, 0, true, ORIGIN, ORIGIN))
			break;
	}
	impact->RemoveOpposite(worldMovement);
	return isHit;
}

// 0x005B7CB0
void phBoundPolygonal::TestBoundPolyPolyUseDot(const phBoundPolygonal *other, const Matrix34 *matrix, const Matrix34 *lastMatrix,
	const Matrix34 *otherMatrix, const Matrix34 *lastOtherMatrix, float margin, phEdgeIntersection *intersections, int *count,
	float minDot, const Vector3 *axis, bool useLast) const
{
	phEdgeIntersection *intersection = intersections;
	int room = MaxIntersections;
	unsigned char *states = (unsigned char *)alloca(NumVertices);
	Vector3 *vertices = (Vector3 *)alloca(NumVertices * sizeof(Vector3));
	int vertex;
	int edge;
	Matrix34 start;
	Matrix34 end;
	if (otherMatrix)
		RewindSegments(useLast, matrix, lastMatrix, otherMatrix, lastOtherMatrix, &start, &end, vertex, edge);
	else
		RewindSegments(useLast, matrix, lastMatrix, &start, &end, vertex, edge);
	for (int i = NumVertices - 1; i >= 0; i--) {
		const Vector3 &corner = Vertices[i];
		states[i] = IsLess(axis->Dot(corner), minDot);
		if (!states[i]) {
			const Vector3 &position = Vertices[i];
			TransformInOrder<231, 231, 123>(vertices[i], position, end);
		}
	}
	while (room >= 2) {
		phSegment segment;
		int index;
		int type = GetNextSegment(segment, &index, &start, &end, margin, minDot, axis, states, vertices, vertex, edge);
		if (type == 0)
			break;
		int numHits;
		switch (segment.Flag) {
		case 0:
			numHits = other->TestSegment(&segment, intersection, 2.0f);
			break;
		case 1:
			numHits = other->FindIntersections(&segment, intersection, room > 1 ? intersection + 1 : 0);
			break;
		default:
			Quitf("phBoundPolyhedron:TestBoundPolyPolyUseDot - bad segment type");
			numHits = 0;
		}
		room -= numHits;
		for (; numHits; numHits--, intersection++) {
			intersection->StartPos = segment.StartPos;
			intersection->EndPos = segment.EndPos;
			intersection->Polygon = &other->Polygons[intersection->Index];
			intersection->Edge = index;
			intersection->EdgeBound = this;
			intersection->IsInterior = false;
			if (type > 0) {
				intersection->IsVertex = false;
				const phPolyPair &hitEdge = Edges[index];
				intersection->Vertex1 = hitEdge.Vertex1;
				intersection->Vertex2 = hitEdge.Vertex2;
				intersection->EdgeNormal = GetEdgeNormal(index);
				matrix->Transform3x3(intersection->EdgeNormal);
			} else {
				intersection->IsVertex = true;
				intersection->Vertex1 = -1;
				intersection->Vertex2 = index;
			}
		}
	}
	*count = MaxIntersections - room;
}


// 0x005B8000
void DoEndPtSearch(int vertex, phEdgeIntersection *intersections, int count, phImpact *impact, phImpactContact *&nextContact, int &room,
	bool isA)
{
	float maxTime = datTimeManager::GetSeconds() * 1.5f;
	float invSeconds = datTimeManager::GetInvSeconds();
	Vector3 velocityA;
	FUN_005bdd50(*impact->MatrixA, impact->LastMatrixA, intersections->EndPos, velocityA);
	velocityA.Scale(invSeconds);
	Vector3 velocity;
	FUN_005bdd50(*impact->MatrixB, impact->LastMatrixB, intersections->EndPos, velocity);
	velocity.Scale(invSeconds);
	velocity.Subtract(velocityA);
	if (!isA)
		velocity.Negate();
	phImpactContact *contact = nextContact;
	int best = -1;
	int second = -1;
	float bestTime = FLT_MAX;
	float bestDepth = FLT_MAX;
	float secondTime = FLT_MAX;
	float secondDepth = FLT_MAX;
	int bestEdge = 0;
	bool isFound = false;
	bool isInside = true;
	bool isOpen = false;
	phEdgeIntersection *next = intersections;
	float time;
	for (int i = 0; i < count; i++) {
		if (next->Vertex1 == vertex && !next->Unknown91_0 && !next->IsInterior)
			isOpen = true;
		if (next->Vertex2 == vertex && !next->IsInterior) {
			if (next->Unknown90_5)
				isOpen = true;
			next->Unknown90_3 = true;
			float depth = next->Depth - impact->Tolerance;
			if (next->IsVertex) {
				next->Unknown90_6 = true;
				time = (1.0f - next->Distance) * datTimeManager::GetSeconds() * 0.9f;
			} else if (depth < 0.0f) {
				time = 0.0f;
				next->Unknown90_6 = true;
			} else {
				float speed = Dot132(velocity, next->Normal);
				if (speed <= 0.0f) {
					time = FLT_MAX;
					next->Unknown90_6 = false;
				} else {
					time = depth / speed;
					next->Unknown90_6 = time < maxTime;
				}
			}
			int isHit = next->IsVertex || (next->Unknown90_6 && time < bestTime)
				|| (bestTime > maxTime && next->Depth < bestDepth && next->Distance > 0.001f && !isOpen);
			if (isHit) {
				Vector3 end(next->EndPos);
				Vector3 position(next->Position);
				if (!next->IsVertex) {
					Vector3 offset(next->EndPos);
					offset.Subtract(next->Position);
					Vector3 side;
					side.SubtractScaled(offset, next->Normal, offset.Dot(next->Normal));
					position.Add(side);
					const phBoundPolygonal *bound;
					const Matrix34 *matrix;
					if (isA) {
						bound = (const phBoundPolygonal *)impact->BoundB;
						matrix = impact->MatrixB;
					} else {
						bound = (const phBoundPolygonal *)impact->BoundA;
						matrix = impact->MatrixA;
					}
					phSegment segment;
					segment.StartPos.Subtract(position, end);
					segment.StartPos.Scale(2.0f);
					segment.StartPos.Add(end);
					matrix->UnTransform(segment.StartPos);
					matrix->UnTransform(end, segment.EndPos);
					segment.Flag = 0;
					phIntersection hit;
					isHit = bound->Polygons[next->Index].TestSegmentDirected(bound->Vertices, segment, &hit, 2.0f);
				}
				if (isHit) {
					secondTime = bestTime;
					bestTime = time;
					secondDepth = bestDepth;
					isFound = true;
					second = best;
					bestDepth = next->Depth;
					best = i;
					bestEdge = next->IsVertex ? -1 : next->Edge;
					contact->IndexA = vertex;
					contact->Type = phImpactContact::POINT_FACE;
					contact->IndexB = next->Index;
					contact->Normal = next->Normal;
					contact->Depth = next->Depth;
					contact->PartA = -1;
					contact->PartB = -1;
					contact->PositionA.Set(end);
					contact->PositionB.Set(position);
					if (next->IsVertex) {
						isInside = false;
					} else {
						isInside = true;
						if (time > 1e-5f) {
							if (next->Unknown90_6)
								isInside = next->Unknown91_0;
							else if (!next->Unknown91_0)
								isInside = false;
						}
					}
				}
			} else if (((next->Unknown90_6 && time < secondTime)
				|| (secondTime > maxTime && next->Depth < secondDepth && next->Distance > 0.001f && !isOpen))
				&& isFound && next->Index != contact->IndexB) {
				secondTime = time;
				secondDepth = next->Depth;
				second = i;
			}
			next->Unknown68 = time;
		}
		next++;
	}
	if (isFound) {
		if (isOpen) {
			if (!isInside) {
				next = &intersections[best];
				next->NeedsH = true;
			}
		} else {
			bool isBetween = false;
			next = intersections;
			for (int j = 0; j < count; j++, next++) {
				if (next->IsInterior)
					continue;
				Vector3 edge;
				if (next->Vertex2 == vertex) {
					if (next->Index == contact->IndexB) {
						next->Unknown90_7 = true;
						continue;
					}
					if (j == best || (!next->IsVertex && next->Edge == bestEdge))
						continue;
					edge.Subtract(next->EndPos, next->StartPos);
				} else if (next->Vertex1 == vertex && intersections[best].IsVertex) {
					if (next->Index == contact->IndexB) {
						next->Unknown90_7 = true;
						continue;
					}
					if (j == best)
						continue;
					edge.Subtract(next->StartPos, next->EndPos);
				} else {
					continue;
				}
				time = edge.Dot(contact->Normal);
				if (Square(time) > (edge.x * edge.x + edge.y * edge.y + edge.z * edge.z) * CosineFactor) {
					if (time < 0.0f)
						next->Unknown90_7 = true;
					else if (time > 0.0f)
						isBetween = true;
				}
			}
			if (isBetween && second != -1) {
				next = &intersections[second];
				next->NeedsH = true;
			}
			if (!isA) {
				contact->Type = phImpactContact::FACE_POINT;
				Swap(contact->IndexA, contact->IndexB);
				Swap(contact->PartA, contact->PartB);
				Swap(contact->PositionA, contact->PositionB);
				contact->Normal.Negate();
			}
			room--;
			nextContact++;
		}
	}
}


// 0x005B8800
bool phBoundPolygonal::FindImpacts(const phBoundPolygonal *boundB, const Vector3 &offset, const Matrix34 *matrixA,
	const Matrix34 *lastMatrixA, const Matrix34 *matrixB, const Matrix34 *lastMatrixB, int countA, int countB, phImpact *impact) const
{
	float maxTime = datTimeManager::GetSeconds() * 1.5f;
	int maxRoom = phImpact::MaxContacts - impact->NumOldContacts;
	int room = maxRoom;
	phImpactContact *contact = &impact->Contacts[impact->NumOldContacts];
	float invSeconds = datTimeManager::GetInvSeconds();
	MakeBsInside(IntersectionsA, countA);
	MakeBsInside(IntersectionsB, countB);
	int numEdgesA = 0;
	int numEdgesB = 0;
	int i;
	// FindSlideEdge does not set it where it finds nothing early. In the original it then has the value from the edge before or, as the two share
	// their place on the stack, from the last two edges; before the first it was never 0 where we looked.
	bool isHit = true;
	bool &isOnWay = isHit;
	for (i = 0; i < countA; i++) {
		if (!IntersectionsA[i].IsVertex && !IntersectionsA[i].IsInterior)
			numEdgesA++;
		if (!IntersectionsA[i].Unknown90_3 && room > 0)
			DoEndPtSearch(IntersectionsA[i].Vertex2, IntersectionsA, countA, impact, contact, room, true);
	}
	for (i = 0; i < countB; i++) {
		if (!IntersectionsB[i].IsVertex)
			numEdgesB++;
		if (!IntersectionsB[i].Unknown90_3 && !IntersectionsB[i].Unknown90_5 && room > 0)
			DoEndPtSearch(IntersectionsB[i].Vertex2, IntersectionsB, countB, impact, contact, room, false);
	}

	// Two intersections of one edge share these.
	phEdgeIntersection *intersection = IntersectionsA;
	phEdgeIntersection *next;
	for (i = 0; i < countA - 1; i++) {
		next = intersection + 1;
		if (intersection->Edge == next->Edge) {
			if (intersection->Unknown90_7)
				next->Unknown90_7 = true;
			else if (next->Unknown90_7)
				intersection->Unknown90_7 = true;
			next->Unknown68 = intersection->Unknown68 = ::Min(intersection->Unknown68, next->Unknown68);
			next++;
			i++;
		}
		intersection = next;
	}
	intersection = IntersectionsB;
	for (i = 0; i < countB - 1; i++) {
		next = intersection + 1;
		if (intersection->Edge == next->Edge) {
			if (intersection->Unknown90_7)
				next->Unknown90_7 = true;
			else if (next->Unknown90_7)
				intersection->Unknown90_7 = true;
			next->Unknown68 = intersection->Unknown68 = ::Min(intersection->Unknown68, next->Unknown68);
			next++;
			i++;
		}
		intersection = next;
	}

	Vector3 positionA;
	Vector3 positionB;
	Vector3 normal;
	Vector3 middle;
	float distance;
	float time;
	int indexA;
	int indexB;
	if (numEdgesA && numEdgesB) {
		Vector3 movement;
		ComputeRelativeMovement(*matrixA, *lastMatrixA, *lastMatrixB, offset, movement);
		phEdgeIntersection *b = IntersectionsB;
		phEdgeIntersection *a;
		bool isPairB;
		for (indexB = 0; indexB < countB; GetNextEdgeIsect(indexB, b, isPairB)) {
			if (b->IsVertex) {
				isPairB = false;
				continue;
			}
			isPairB = indexB < countB - 1 && b->Edge == b[1].Edge;
			a = IntersectionsA;
			Vector3 directionB;
			directionB.Subtract(b->EndPos, b->StartPos);
			float lengthB2 = directionB.Mag2();
			bool isPairA;
			for (indexA = 0; indexA < countA; GetNextEdgeIsect(indexA, a, isPairA)) {
				if (a->IsVertex) {
					isPairA = false;
					continue;
				}
				isPairA = indexA < countA - 1 && a->Edge == a[1].Edge;
				if ((b->IsInterior || b->Unknown90_7) && (a->IsInterior || a->Unknown90_7))
					continue;
				Vector3 directionA;
				directionA.Subtract(a->EndPos, a->StartPos);
				FUN_005bd9d0(a->StartPos, a->EndPos, directionA, b->StartPos, b->EndPos, directionB, normal, positionA, positionB, &distance,
					&isHit);
				if (!isHit && !FindImpactMovingEdgeToEdge(a->StartPos, a->EndPos, directionA, b->StartPos, b->EndPos, directionB, movement, &positionA,
					&positionB, &distance))
					continue;
				float limit = CosineFactor + 0.001f;
				bool isOutside;
				if (distance != 0.0f) {
					float cosine = ((const phBoundPolygonal *)b->EdgeBound)->GetEdgeCosine(b->Edge);
					if (normal.Dot(b->EdgeNormal) > limit - cosine) {
						isOutside = false;
					} else {
						cosine = ((const phBoundPolygonal *)a->EdgeBound)->GetEdgeCosine(a->Edge);
						if (!(normal.Dot(a->EdgeNormal) < cosine - limit))
							isOutside = true;
						else
							isOutside = false;
					}
				} else {
					float dotB = normal.Dot(b->EdgeNormal);
					float dotA = normal.Dot(a->EdgeNormal);
					float cosineB = ((const phBoundPolygonal *)b->EdgeBound)->GetEdgeCosine(b->Edge) - limit;
					float cosineA = ((const phBoundPolygonal *)a->EdgeBound)->GetEdgeCosine(a->Edge) - limit;
					if (-cosineB > dotB && dotA > cosineA) {
						isOutside = true;
					} else if (dotB > cosineB && -cosineA > dotA) {
						normal.Negate();
						isOutside = true;
					} else {
						isOutside = false;
					}
				}
				float distance2 = distance * distance;
				Vector3 cross;
				cross.Cross(directionB, directionA);
				float cross2 = cross.Mag2();
				bool isParallel = distance2 * lengthB2 > cross2 || directionA.Mag2() * distance2 > cross2;
				if (distance != 0.0f) {
					Vector3 velocity;
					FUN_005bdd50(*matrixA, *lastMatrixA, positionA, velocity);
					Vector3 velocityB;
					FUN_005bdd50(*matrixB, *lastMatrixB, positionB, velocityB);
					velocity.Subtract(velocityB);
					velocity.Scale(invSeconds);
					float speed = velocity.Dot(normal);
					if (speed <= 0.0f) {
						time = FLT_MAX;
					} else {
						time = distance - impact->Tolerance;
						if (time < 0.0f)
							time = 0.0f;
						else
							time /= speed;
					}
				} else {
					time = 0.0f;
				}
				middle.Average(positionA, positionB);
				bool isSoon;
				if (time < maxTime) {
					isSoon = true;
					ResetVertNeedsH(a, b, isPairA, isPairB);
				} else {
					isSoon = false;
					ResetVertNeedsH(a, b, isPairA, isPairB, distance);
				}
				CheckSaveEdgeEdge(a, indexB, isSoon, isParallel, middle, positionA, positionB, normal, distance, distance2, isOutside, time,
					maxTime);
				if (isPairA)
					CheckSaveEdgeEdge(a + 1, indexB, isSoon, isParallel, middle, positionA, positionB, normal, distance, distance2, isOutside,
						time, maxTime);
				CheckSaveEdgeEdge(b, indexA, isSoon, isParallel, middle, positionB, positionA, normal, distance, distance2, isOutside, time,
					maxTime);
				if (isPairB)
					CheckSaveEdgeEdge(b + 1, indexA, isSoon, isParallel, middle, positionB, positionA, normal, distance, distance2, isOutside,
						time, maxTime);
			}
		}

		int numContacts = phImpact::MaxContacts - room;
		impact->NumContacts = numContacts;
		a = IntersectionsA;
		for (indexA = 0; indexA < countA; a++, indexA++) {
			indexB = a->Unknown6C;
			if (indexB >= 0 && a->Unknown90_2
				&& !(indexA > 0 && a[-1].Edge == a->Edge && a[-1].Unknown6C == indexB)) {
				const phEdgeIntersection &otherB = IntersectionsB[indexB];
				if (!otherB.Unknown90_7) {
					a->Unknown91_0 = true;
					if (room > 0) {
						contact->Type = phImpactContact::EDGE_EDGE;
						contact->PartA = -1;
						contact->PartB = -1;
						contact->IndexA = a->Edge;
						contact->IndexB = otherB.Edge;
						contact->PositionA.Set(a->Position);
						contact->PositionB.Subtract(a->Unknown74, a->Position);
						contact->PositionB.Scale(2.0f);
						contact->PositionB.Add(a->Position);
						contact->Normal.Negate(a->Unknown80);
						contact->Depth = a->Unknown8C;
						impact->ContactAdded();
						int numRemoved = RemoveVertexContacts(impact, numContacts, a->Edge, otherB.Edge);
						room += numRemoved - 1;
						contact += 1 - numRemoved;
						numContacts -= numRemoved;
					}
				}
			}
		}
		b = IntersectionsB;
		for (indexB = 0; indexB < countB; b++, indexB++) {
			indexA = b->Unknown6C;
			bool isSecond = indexB > 0 && b[-1].Edge == b->Edge;
			if (indexA >= 0 && b->Unknown90_2 && !(isSecond && b[-1].Unknown6C == indexA)) {
				const phEdgeIntersection *otherA = &IntersectionsA[indexA];
				if (!otherA->Unknown90_7) {
					b->Unknown91_0 = true;
					int first = isSecond ? indexB - 1 : indexB;
					if (otherA->Unknown6C != first && !(indexA < countA - 1 && otherA[1].Edge == otherA->Edge && otherA[1].Unknown6C == first) && room > 0) {
						contact->Type = phImpactContact::EDGE_EDGE;
						contact->PartA = -1;
						contact->PartB = -1;
						contact->IndexA = otherA->Edge;
						contact->IndexB = b->Edge;
						contact->PositionA.Subtract(b->Unknown74, b->Position);
						contact->PositionA.Add(b->Unknown74);
						contact->PositionB.Set(b->Position);
						contact->Normal.Negate(b->Unknown80);
						contact->Depth = b->Unknown8C;
						impact->ContactAdded();
						int numRemoved = RemoveVertexContacts(impact, numContacts, otherA->Edge, b->Edge);
						room += numRemoved - 1;
						contact += 1 - numRemoved;
						numContacts -= numRemoved;
					}
				}
			}
		}
	}

	// The edges of one of the bounds that slide over an edge of the other.
	const Matrix34 *matrix = 0;
	const Matrix34 *lastMatrix = 0;
	const Matrix34 *otherMatrix = 0;
	const Matrix34 *lastOtherMatrix = 0;
	bool isA = false;
	int count;
	phEdgeIntersection *intersections;
	if (numEdgesA == 0) {
		if (numEdgesB == 0) {
			count = 0;
			intersections = IntersectionsB;
		} else {
			count = countB;
			lastOtherMatrix = lastMatrixA;
			otherMatrix = matrixA;
			matrix = matrixB;
			lastMatrix = lastMatrixB;
			isA = false;
			intersections = IntersectionsB;
		}
	} else if (numEdgesB == 0) {
		count = countA;
		lastOtherMatrix = lastMatrixB;
		matrix = matrixA;
		lastMatrix = lastMatrixA;
		otherMatrix = matrixB;
		intersections = IntersectionsA;
		isA = true;
	} else if (room != maxRoom) {
		count = 0;
		intersections = IntersectionsA;
	} else if (numEdgesA <= numEdgesB) {
		count = countB;
		lastOtherMatrix = lastMatrixA;
		otherMatrix = matrixA;
		matrix = matrixB;
		lastMatrix = lastMatrixB;
		isA = false;
		intersections = IntersectionsB;
	} else {
		count = countA;
		lastOtherMatrix = lastMatrixB;
		matrix = matrixA;
		lastMatrix = lastMatrixA;
		otherMatrix = matrixB;
		intersections = IntersectionsA;
		isA = true;
	}
	if (count) {
		Matrix34 inverse;
		inverse.FastInverse(*otherMatrix);
		bool isPair;
		intersection = intersections;
		for (int index = 0; index < count; GetNextEdgeIsect(index, intersection, isPair)) {
			if (intersection->IsVertex || intersection->IsInterior) {
				isPair = false;
				continue;
			}
			isPair = index < count - 1 && intersection->Edge == intersection[1].Edge;
			if (intersection->Unknown90_7)
				continue;
			Vector3 direction;
			direction.Subtract(intersection->EndPos, intersection->StartPos);
			direction.Normalize();
			Vector3 velocity;
			FUN_005bdd50(*matrix, *lastMatrix, intersection->Position, velocity);
			Vector3 otherVelocity;
			FUN_005bdd50(*otherMatrix, *lastOtherMatrix, intersection->Position, otherVelocity);
			velocity.Subtract(otherVelocity);
			velocity.Scale(invSeconds);
			int edge = -1;
			if (FindSlideEdge(intersection, velocity, impact->Tolerance, *otherMatrix, inverse, direction, normal, middle, &distance, &edge,
				&isOnWay)) {
				intersection->Unknown91_0 = true;
				if (room > 0) {
					contact->Type = phImpactContact::EDGE_EDGE;
					if (isA) {
						contact->IndexA = intersection->Edge;
						contact->IndexB = edge;
						contact->Normal = normal;
					} else {
						contact->IndexA = edge;
						contact->IndexB = intersection->Edge;
						contact->Normal.Negate(normal);
					}
					contact->PartA = -1;
					contact->PartB = -1;
					contact->PositionB.Scale(normal, distance * 0.5f);
					contact->PositionA.Subtract(middle, contact->PositionB);
					contact->PositionB.Add(middle);
					contact->Depth = distance;
					contact++;
					room--;
				}
			}
			if (isOnWay)
				ResetVertNeedsH(intersection, 0, isPair, false);
			else
				ResetVertNeedsH(intersection, 0, isPair, false, distance);
			if (isPair) {
				FUN_005bdd50(*matrix, *lastMatrix, intersection[1].Position, velocity);
				FUN_005bdd50(*otherMatrix, *lastOtherMatrix, intersection[1].Position, otherVelocity);
				velocity.Subtract(otherVelocity);
				velocity.Scale(invSeconds);
				int nextEdge;
				if (FindSlideEdge(intersection + 1, velocity, impact->Tolerance, *otherMatrix, inverse, direction, normal, middle, &distance,
					&nextEdge, &isOnWay)) {
					intersection->Unknown91_0 = true;
					if (nextEdge != edge && room > 0) {
						contact->Type = phImpactContact::EDGE_EDGE;
						if (isA) {
							contact->IndexA = intersection->Edge;
							contact->IndexB = nextEdge;
							contact->Normal = normal;
						} else {
							contact->IndexA = nextEdge;
							contact->IndexB = intersection->Edge;
							contact->Normal.Negate(normal);
						}
						contact->PartA = -1;
						contact->PartB = -1;
						contact->PositionB.Scale(normal, distance * 0.5f);
						contact->PositionA.Subtract(middle, contact->PositionB);
						contact->PositionB.Add(middle);
						contact->Depth = distance;
						contact++;
						room--;
					}
				}
				if (isOnWay)
					ResetVertNeedsH(intersection, 0, isPair, false);
				else
					ResetVertNeedsH(intersection, 0, isPair, false, distance);
			}
		}
	}

	for (i = 0; i < countA; i++) {
		if (IntersectionsA[i].NeedsH && !IntersectionsA[i].Unknown90_7 && !IntersectionsA[i].Unknown91_0 && room > 0)
			AddVertexContact(&IntersectionsA[i], contact, room, true);
	}
	for (i = 0; i < countB; i++) {
		if (IntersectionsB[i].NeedsH && !IntersectionsB[i].Unknown90_7 && !IntersectionsB[i].Unknown91_0 && room > 0)
			AddVertexContact(&IntersectionsB[i], contact, room, false);
	}
	impact->NumContacts = phImpact::MaxContacts - room;
	return impact->NumContacts > impact->NumOldContacts;
}

// 0x005B9CE0
int phBoundPolygonal::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	bool isAny = !in || segment->Flag == 3;
	float inDistance = 2.0f;
	float outDistance = -1.0f;
	int count = 0;
	int numPolygons = !Unknown58 ? NumPolygons : NumListPolygons;
	for (int i = numPolygons - 1; i >= 0; i--) {
		int index = !Unknown58 ? i : ListPolygons[i];
		phEdgeIntersection hit;
		const phPolygon &polygon = Polygons[index];
		if (polygon.TestSegmentUndirected(Vertices, *segment, &hit, inDistance, outDistance)) {
			count++;
			if (hit.Distance <= inDistance && (hit.IsFront || hit.Distance < inDistance)) {
				if (isAny)
					return 1;
				*in = hit;
				in->Index = index;
				inDistance = hit.Distance;
			}
			if (hit.Distance >= outDistance && (!hit.IsFront || hit.Distance > outDistance)) {
				if (isAny)
					return 1;
				if (out) {
					*out = hit;
					out->Index = index;
					outDistance = hit.Distance;
				}
			}
		}
	}
	if (count > 2)
		count = 2;
	return count;
}

// 0x005B9E80
bool phBoundPolygonal::TestPoint(const Vector3 &point, phIntersection *intersection) const
{
	phSegment segment;
	segment.Flag = 0;
	segment.StartPos.Set(point);
	segment.EndPos.Set(point);
	segment.EndPos.y += 2.0f * Radius;
	phIntersection hits[2];
	int count = FindIntersections(&segment, &hits[0], &hits[1]);
	if (count > 0) {
		// The original compares each one with FLT_MAX, not with the smallest so far.
		intersection->Depth = FLT_MAX;
		int first = 0;
		int i;
		for (i = 0; i < count; i++) {
			if (hits[i].Depth < FLT_MAX)
				first = i;
		}
		if (Polygons[hits[first].Index].Normal.y < 0.0f)
			return false;
		Vector3 polygonNormal(ORIGIN);
		Vector3 normal(ORIGIN);
		int polygon = 0;
		float min = FLT_MAX;
		for (i = 0; i < NumPolygons; i++) {
			float distance = ComputeDistance(point, i, polygonNormal);
			if (distance < min) {
				min = distance;
				polygon = i;
				normal.Set(polygonNormal);
			}
		}
		intersection->Set(point, normal, 0.0f, min, polygon, false, 0);
		return true;
	}
	return false;
}


// 0x005BA080
bool phBoundPolygonal::TestImpactHotdog(phImpact *impact)
{
	const Matrix34 &matrixB = *impact->MatrixB;
	const Matrix34 &matrixA = *impact->MatrixA;
	Vector3 worldOffset(matrixB.d);
	worldOffset.Subtract(matrixA.d);
	Vector3 worldMovement;
	ComputeRelativeMovement(matrixA, impact->LastMatrixA, impact->LastMatrixB, worldOffset, worldMovement);
	const phBoundHotdog *boundB = (const phBoundHotdog *)impact->BoundB;
	if (boundB->IsOffset) {
		Vector3 boundOffset;
		Transform3x3InOrder<231, 132, 132>(boundOffset, boundB->Offset, matrixB);
		worldOffset.Add(boundOffset);
	}
	Vector3 center;
	{
		center.x = (worldOffset.x * matrixA.a.x + worldOffset.y * matrixA.a.y) + worldOffset.z * matrixA.a.z;
		center.y = (worldOffset.y * matrixA.b.y + worldOffset.z * matrixA.b.z) + worldOffset.x * matrixA.b.x;
		center.z = (worldOffset.y * matrixA.c.y + worldOffset.z * matrixA.c.z) + worldOffset.x * matrixA.c.x;
	}
	Vector3 axes[2];
	{
		axes[1].x = (matrixB.b.y * matrixA.a.y + matrixB.b.z * matrixA.a.z) + matrixB.b.x * matrixA.a.x;
		axes[1].y = (matrixB.b.y * matrixA.b.y + matrixB.b.z * matrixA.b.z) + matrixB.b.x * matrixA.b.x;
		axes[1].z = (matrixB.b.y * matrixA.c.y + matrixB.b.z * matrixA.c.z) + matrixB.b.x * matrixA.c.x;
	}
	axes[0].Negate(axes[1]);
	float halfLength = boundB->GetLength() * 0.5f;
	Vector3 ends[2];
	ends[0].Scale(axes[0], halfLength);
	ends[1].Negate(ends[0]);
	int i;
	for (i = 0; i < 2; i++) {
		ends[i].x += center.x;
		ends[i].y += center.y;
		ends[i].z += center.z;
	}

	// The box around this bound.
	float radius = boundB->GetHotdogRadius();
	for (i = 0; i < 3; i++) {
		float max, min;
		if (ends[0][i] > ends[1][i]) {
			max = ends[0][i];
			min = ends[1][i];
		} else {
			max = ends[1][i];
			min = ends[0][i];
		}
		if (min - radius > Max[i] || max + radius < Min[i])
			return false;
	}
	Vector3 offset;
	Vector3 point;
	Vector3 direction;
	Vector3 halfSize;
	{
		Vector3 boxCenter;
		boxCenter.Average(Max, Min);
		halfSize.Subtract(Max, boxCenter);
		direction.Subtract(ends[0], boxCenter);
		point.Subtract(ends[1], boxCenter);
	}
	if (FUN_005b3fc0(direction.x, direction.y, point.x, point.y, radius, halfSize.x, halfSize.y)
		|| FUN_005b3fc0(direction.y, direction.z, point.y, point.z, radius, halfSize.y, halfSize.z)
		|| FUN_005b3fc0(direction.x, direction.z, point.x, point.z, radius, halfSize.x, halfSize.z))
		return false;
	point.Subtract(direction);
	if (FUN_005b4080(point, direction, halfSize, radius))
		return false;
	Vector3 movement;
	{
		movement.x = (worldMovement.x * matrixA.a.x + worldMovement.y * matrixA.a.y) + worldMovement.z * matrixA.a.z;
		movement.y = (worldMovement.y * matrixA.b.y + worldMovement.z * matrixA.b.z) + worldMovement.x * matrixA.b.x;
		movement.z = (worldMovement.y * matrixA.c.y + worldMovement.z * matrixA.c.z) + worldMovement.x * matrixA.c.x;
	}

	bool isHit[2] = { false, false };
	Vector3 position(ORIGIN);
	Vector3 normal(ORIGIN);
	Vector3 hitPosition;
	Vector3 end;
	float distance;
	float depth = 0.0f;
	int index = -1;
	bool isFull = false;
	phSegment segment;

	// The corners of this bound in the hotdog.
	int count = Unknown58 ? NumListVertices : NumVertices;
	for (i = 0; i < count; i++) {
		int vertex = Unknown58 ? ListVertices[i] : i;
		{
			offset.x = ((Vertices[vertex].x * matrixA.a.x + Vertices[vertex].y * matrixA.b.x) + Vertices[vertex].z * matrixA.c.x) + matrixA.d.x;
			offset.y = ((Vertices[vertex].x * matrixA.a.y + Vertices[vertex].y * matrixA.b.y) + Vertices[vertex].z * matrixA.c.y) + matrixA.d.y;
			offset.z = ((Vertices[vertex].y * matrixA.b.z + Vertices[vertex].z * matrixA.c.z) + Vertices[vertex].x * matrixA.a.z) + matrixA.d.z;
		}
		point.Add(offset, worldMovement);
		Vector3 segmentEnd;
		{
			Vector3 relative;
			relative.Subtract(offset, matrixB.d);
			segmentEnd.x = (relative.x * matrixB.a.x + relative.z * matrixB.a.z) + relative.y * matrixB.a.y;
			segmentEnd.y = (relative.y * matrixB.b.y + relative.z * matrixB.b.z) + relative.x * matrixB.b.x;
			segmentEnd.z = (relative.y * matrixB.c.y + relative.z * matrixB.c.z) + relative.x * matrixB.c.x;
		}
		{
			Vector3 relative;
			relative.Subtract(point, matrixB.d);
			point.x = (relative.x * matrixB.a.x + relative.z * matrixB.a.z) + relative.y * matrixB.a.y;
			point.y = (relative.y * matrixB.b.y + relative.z * matrixB.b.z) + relative.x * matrixB.b.x;
			point.z = (relative.y * matrixB.c.y + relative.z * matrixB.c.z) + relative.x * matrixB.c.x;
		}
		segment.Set(point, segmentEnd);
		phIntersection hit;
		if (boundB->TestSegment(&segment, &hit, 2.0f)) {
			depth = hit.Depth;
			{
				normal.x = (hit.Normal.x * matrixB.a.x + hit.Normal.z * matrixB.c.x) + hit.Normal.y * matrixB.b.x;
				normal.y = (hit.Normal.x * matrixB.a.y + hit.Normal.y * matrixB.b.y) + hit.Normal.z * matrixB.c.y;
				normal.z = (hit.Normal.y * matrixB.b.z + hit.Normal.z * matrixB.c.z) + hit.Normal.x * matrixB.a.z;
			}
			{
				hitPosition.x = ((hit.Position.x * matrixB.a.x + hit.Position.z * matrixB.c.x) + hit.Position.y * matrixB.b.x) + matrixB.d.x;
				hitPosition.y = ((hit.Position.y * matrixB.b.y + hit.Position.z * matrixB.c.y) + hit.Position.x * matrixB.a.y) + matrixB.d.y;
				hitPosition.z = ((hit.Position.x * matrixB.a.z + hit.Position.y * matrixB.b.z) + hit.Position.z * matrixB.c.z) + matrixB.d.z;
			}
			position.Set(offset);
			index = hit.Index;
			int redundancy;
			if (hit.Index == 2) {
				end.Set(matrixB.d);
				if (boundB->IsOffset) {
					Vector3 boundOffset;
					{
						boundOffset.x = (boundB->Offset.x * matrixB.a.x + boundB->Offset.z * matrixB.c.x) + boundB->Offset.y * matrixB.b.x;
						boundOffset.y = (boundB->Offset.y * matrixB.b.y + boundB->Offset.z * matrixB.c.y) + boundB->Offset.x * matrixB.a.y;
						boundOffset.z = (boundB->Offset.y * matrixB.b.z + boundB->Offset.z * matrixB.c.z) + boundB->Offset.x * matrixB.a.z;
					}
					end.Add(boundOffset);
				}
				redundancy = 2;
			} else {
				redundancy = 1;
			}
			isFull = impact->AddContact(1, redundancy, position, hitPosition, normal, hit.Depth, phImpactContact::POINT_FACE, vertex, hit.Index,
				false, end, matrixB.b);
		}
	}

	// The ends of the hotdog in the polygons of this bound.
	Vector3 lastEnds[2];
	const Matrix34 &lastMatrixA = impact->LastMatrixA;
	const Matrix34 &lastMatrixB = impact->LastMatrixB;
	UnTransform3x3InOrder<231, 231, 231>(offset, lastMatrixB.b, lastMatrixA);
	lastEnds[0].Scale(offset, -halfLength);
	lastEnds[1].Negate(lastEnds[0]);
	offset.Subtract(center, movement);
	lastEnds[0].Add(offset);
	lastEnds[1].Add(offset);
	Vector3 vertices[4];
	count = Unknown58 ? NumListPolygons : NumPolygons;
	for (i = 0; i < count && !isFull; i++) {
		int poly = Unknown58 ? ListPolygons[i] : i;
		const phPolygon &polygon = Polygons[poly];
		int numVertices = polygon.GetNumVertices();
		int j;
		for (j = 0; j < numVertices; j++)
			vertices[j].Set(Vertices[polygon.GetVertexIndex(j)]);
		Vector3 polygonNormal(polygon.Normal);
		for (j = 0; j < 2 && !isFull; j++) {
			if (!(((polygonNormal.x * axes[j].x + polygonNormal.z * axes[j].z) + polygonNormal.y * axes[j].y) <= 0.1f))
				continue;
			end.Set(ends[j]);
			float sphereRadius = boundB->GetHotdogRadius();
			int type = FindImpactPolygonToSphere(end, sphereRadius, vertices, numVertices, polygonNormal, hitPosition, position, &index, normal, &depth);
			if (type == 2) {
				normal.Negate();
				index = poly;
				type = phImpactContact::FACE_POINT;
			} else if (type != 0 && type != 1) {
				if (!(polygonNormal.Dot(movement) < 0.0f))
					continue;
				segment.Set(lastEnds[j], end);
				phIntersection hit;
				if (!Polygons[poly].TestSegmentDirected(Vertices, segment, &hit, 2.0f))
					continue;
				hitPosition.Set(end);
				hitPosition.SubtractScaled(polygonNormal, boundB->GetHotdogRadius());
				offset.Subtract(vertices[0], hitPosition);
				depth = polygonNormal.DotProduct(offset);
				position.AddScaled(hitPosition, polygonNormal, depth);
				normal.Negate(polygonNormal);
				index = poly;
				type = phImpactContact::FACE_POINT;
			} else {
				normal.Negate();
				offset.Subtract(hitPosition, end);
				if (Dot132(offset, axes[j]) < 0.0f)
					continue;
				if (type == 0) {
					index = Polygons[poly].Vertices[index];
					type = phImpactContact::POINT_FACE;
				} else {
					index = Polygons[poly].Edges[index];
					Vector3 buffer;
					Vector3 edgeNormal(GetEdgeNormal(index, buffer));
					float dot = -((edgeNormal.y * normal.y + edgeNormal.z * normal.z) + edgeNormal.x * normal.x);
					if (GetEdgeCosine(index) - CosineFactor > dot)
						continue;
					type = phImpactContact::EDGE_EDGE;
				}
			}
			isFull = impact->AddContact(0, 1, position, hitPosition, normal, depth, type, index, j, true, ORIGIN, ORIGIN);
			isHit[j] = true;
		}
	}

	// The shaft of the hotdog and the edges of this bound.
	bool isFound = false;
	Vector3 shaftPosition(ORIGIN);
	count = Unknown58 ? NumListEdges : NumEdges;
	for (i = 0; i < count && !isFull; i++) {
		int edge = Unknown58 ? ListEdges[i] : i;
		const phPolyPair &pair = Edges[edge];
		vertices[0].Set(Vertices[pair.Vertex1]);
		vertices[1].Set(Vertices[pair.Vertex2]);
		Vector3 edgeDirection;
		edgeDirection.Subtract(vertices[1], vertices[0]);
		normal.Cross(axes[1], edgeDirection);
		distance = ((normal.x * normal.x + normal.z * normal.z) + normal.y * normal.y);
		bool isSide = false;
		int part;
		int type;
		if (distance > 1e-6f) {
			if (((normal.x * movement.x + normal.z * movement.z) + normal.y * movement.y) < 0.0f)
				normal.Negate();
			normal.Scale(1.0f / sqrtf(distance));
			Vector3 sideStart;
			sideStart.Scale(normal, boundB->GetHotdogRadius());
			Vector3 sideEnd;
			sideEnd.Add(ends[1], sideStart);
			sideStart.Add(ends[0]);
			Vector3 sideDirection;
			sideDirection.Subtract(sideEnd, sideStart);
			if (FindImpactMovingEdgeToEdge(vertices[0], vertices[1], edgeDirection, sideStart, sideEnd, sideDirection, movement, &position, &hitPosition,
				&depth)) {
				type = phImpactContact::EDGE_EDGE;
				index = edge;
				part = 1;
				isSide = true;
				isFound = true;
				shaftPosition.SubtractScaled(hitPosition, normal, boundB->GetHotdogRadius());
			}
		}
		if (!isSide) {
			float shaftRadius = boundB->GetHotdogRadius();
			type = FindImpactEdgeToShaft(ends[0], ends[1], vertices[0], vertices[1], shaftRadius, &index, &normal, &depth, &shaftPosition,
				&distance);
			if (type == 3 || type == 4)
				continue;
			normal.Negate();
			hitPosition.AddScaled(shaftPosition, normal, boundB->GetHotdogRadius());
			if (type == 0) {
				if (index == 1)
					index = pair.Vertex1;
				else
					index = pair.Vertex2;
				type = phImpactContact::POINT_FACE;
				float otherDepth = boundB->GetHotdogRadius() * 2.0f - depth;
				float speed = (normal.x * movement.x + normal.z * movement.z) + normal.y * movement.y;
				if (speed * -1.5f > otherDepth) {
					depth = otherDepth;
					hitPosition.SubtractScaled(normal, boundB->GetHotdogRadius() * 2.0f);
					normal.Negate();
				}
				if (normal.Dot(Vertices[index]) > 0.0f)
					continue;
			} else {
				index = edge;
				type = phImpactContact::EDGE_EDGE;
				Vector3 buffer;
				Vector3 edgeNormal(GetEdgeNormal(index, buffer));
				if (((edgeNormal.y * normal.y + edgeNormal.z * normal.z) + edgeNormal.x * normal.x) > 0.0f) {
					depth = boundB->GetHotdogRadius() * 2.0f - depth;
					hitPosition.SubtractScaled(normal, boundB->GetHotdogRadius() * 2.0f);
					normal.Negate();
				}
				Vector3 otherBuffer;
				edgeNormal.Set(GetEdgeNormal(index, otherBuffer));
				if (((edgeNormal.y * normal.y + edgeNormal.z * normal.z) + edgeNormal.x * normal.x) > 0.0f)
					continue;
				float dot = -((edgeNormal.y * normal.y + edgeNormal.z * normal.z) + edgeNormal.x * normal.x);
				if (GetEdgeCosine(index) - CosineFactor > dot)
					continue;
			}
			position.SubtractScaled(hitPosition, normal, depth);
			part = 0;
		}
		isFull = impact->AddContact(part, 2, position, hitPosition, normal, depth, type, index, 2, true, center, axes[0]);
		Vector3 fromEnd;
		fromEnd.Subtract(shaftPosition, ends[0]);
		if (((fromEnd.y * fromEnd.y + fromEnd.z * fromEnd.z) + fromEnd.x * fromEnd.x) > halfLength * halfLength)
			isHit[1] = true;
		else
			isHit[0] = true;
	}

	// The axis of the hotdog through the polygons of this bound.
	if (!isFound && !isFull) {
		phIntersection hits[2];
		segment.Set(ends[0], ends[1], 1);
		int numHits = phBoundPolygonal::FindIntersections(&segment, &hits[0], &hits[1]);
		if (numHits > 0) {
			int edge = 0;
			direction.Subtract(ends[1], ends[0]);
			for (i = 0; i < numHits && !isFull; i++) {
				const phPolygon &polygon = Polygons[hits[i].Index];
				float minDistance = FLT_MAX;
				float maxDepth = 0.0f;
				bool isAny = false;
				bool isAhead = false;
				int numVertices = polygon.GetNumVertices();
				for (int j = 0; j < numVertices; j++) {
					const phPolyPair &pair = Edges[polygon.Edges[j]];
					point.Set(Vertices[pair.Vertex1]);
					offset.Subtract(Vertices[pair.Vertex2], point);
					float t1, t2;
					if (!FindTValuesSegToSeg(point, offset, ends[0], direction, &t1, &t2))
						continue;
					point.AddScaled(offset, t1);
					offset.AddScaled(ends[0], direction, t2);
					offset.Subtract(point);
					distance = ((offset.x * offset.x + offset.z * offset.z) + offset.y * offset.y);
					if (distance > 0.0f) {
						distance = sqrtf(distance);
						float scale = 1.0f / distance;
					offset.Scale(scale);
						depth = offset.Dot(movement);
						bool isMoving;
						if (depth * 1.5f > distance) {
							isMoving = true;
							if (isAhead && !(depth > maxDepth))
								continue;
							maxDepth = depth;
							minDistance = distance;
						} else {
							isMoving = false;
							if ((t2 > 0.5f ? isHit[1] : isHit[0]) || isAhead || !(distance < minDistance))
								continue;
							minDistance = distance;
						}
						edge = polygon.Edges[j];
						normal.Set(offset);
						position.Set(point);
						isAny = true;
						if (isMoving)
							isAhead = true;
					}
				}
				if (isAny) {
					int type;
					int redundancy;
					bool isFace = false;
					if (!isAhead) {
						int side = Dot132(direction, polygon.Normal) > 0.0f ? 0 : 1;
						offset.Subtract(ends[side], Vertices[polygon.GetVertexIndex(0)]);
						depth = -offset.Dot(polygon.Normal);
						if (depth < minDistance) {
							minDistance = depth > 0.0f ? depth : 0.0f;
							position.SubtractScaled(ends[side], polygon.Normal, depth);
							normal.Negate(polygon.Normal);
							type = phImpactContact::FACE_POINT;
							redundancy = 1;
							isFace = true;
							index = hits[i].Index;
						}
					}
					if (!isFace) {
						end.Set(center);
						type = phImpactContact::EDGE_EDGE;
						redundancy = 2;
						index = edge;
					}
					depth = minDistance + boundB->GetHotdogRadius();
					hitPosition.AddScaled(position, normal, depth);
					isFull = impact->AddContact(0, redundancy, position, hitPosition, normal, depth, type, index, 2, true, end, direction);
				}
			}
		}
	}
	impact->RemoveOpposite(worldMovement);
	return impact->NumContacts > impact->NumOldContacts;
}

// 0x005BBF30
bool phBoundPolygonal::FindImpactsPolyToPoly(phImpact *impact, const Vector3 &offset, int &countA, int &countB) const
{
	int numAddedA = AddInteriorEdges(IntersectionsA, countA, IntersectionsB, countB);
	const phBoundPolygonal *boundB = (const phBoundPolygonal *)impact->BoundB;
	int numAddedB = boundB->AddInteriorEdges(IntersectionsB, countB, IntersectionsA, countA);
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	TransformIntersections(matrixA, IntersectionsB, countB);
	TransformIntersections(matrixB, IntersectionsA, countA);
	if (numAddedA) {
		TransformIntersections(matrixA, &IntersectionsA[countA], numAddedA);
		countA += numAddedA;
	}
	if (numAddedB) {
		TransformIntersections(matrixB, &IntersectionsB[countB], numAddedB);
		countB += numAddedB;
	}
	return FindImpacts(boundB, offset, &matrixA, &impact->LastMatrixA, &matrixB, &impact->LastMatrixB, countA, countB, impact);
}

// 0x005BC050
bool phBoundPolygonal::TestImpactGeometry(phImpact *impact)
{
	bool isHit = false;
	int countA = 0;
	int countB = 0;
	Vector3 offset(impact->MatrixB->d);
	offset.Subtract(impact->MatrixA->d);
	if (FindEdgeIntersections(impact, offset, countA, countB))
		isHit = FindImpactsPolyToPoly(impact, offset, countA, countB);
	return isHit;
}

// 0x005BC100
void phBoundPolygonal::Copy(const phBound *bound)
{
	const phBoundPolygonal *other = (const phBoundPolygonal *)bound;
	Vector3 *vertices = Vertices;
	phPolyPair *edges = Edges;
	phPolygon *polygons = Polygons;
	*this = *other;
	if (phConfig::IsRefCountingEnabled())
		RefCount = 0;
	Vertices = vertices;
	Edges = edges;
	Polygons = polygons;
	int i;
	for (i = 0; i < NumVertices; i++)
		Vertices[i].Set(other->Vertices[i]);
	for (i = 0; i < NumEdges; i++)
		Edges[i].Set(other->Edges[i]);
	for (i = 0; i < NumPolygons; i++)
		Polygons[i].Copy(other->Polygons[i]);
}

// 0x005C5520
bool phBoundPolygonal::TestImpactBox(phImpact *impact)
{
	return TestImpactGeometry(impact);
}
