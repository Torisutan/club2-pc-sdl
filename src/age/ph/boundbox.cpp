// The file name is in the style of the others. Names: see boundbox.h and bound.h.
#include "ph/boundbox.h"
#include "data/tokenizer.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/materialmgr.h"
#include "ph/mathinertia.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include <float.h>
#include <string.h>
#include "core/output.h"
#include "data/timemgr.h"
#include "ph/collisionprim.h"
#include "ph/octree.h"
#include "ph/polyintersect.h"
#include "ph/swap.h"
#include "vector/vector2.h"
#include "vector/sumorder.h"


#define INV_SQRT2 0.70710678f

Vector3 phBoundBox::UnitVertices[8] = {
	Vector3(0.5f, 0.5f, 0.5f), Vector3(-0.5f, 0.5f, 0.5f), Vector3(-0.5f, -0.5f, 0.5f), Vector3(0.5f, -0.5f, 0.5f),
	Vector3(0.5f, 0.5f, -0.5f), Vector3(-0.5f, 0.5f, -0.5f), Vector3(-0.5f, -0.5f, -0.5f), Vector3(0.5f, -0.5f, -0.5f)
};

Vector3 phBoundBox::FaceNormals[6] = {                   // 0x00674208
	Vector3(1.0f, 0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f),
	Vector3(0.0f, -1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f)
};

Vector3 phBoundBox::EdgeNormals[12] = {                  // 0x00674250
	Vector3(0.0f, INV_SQRT2, INV_SQRT2), Vector3(-INV_SQRT2, 0.0f, INV_SQRT2), Vector3(0.0f, -INV_SQRT2, INV_SQRT2),
	Vector3(INV_SQRT2, 0.0f, INV_SQRT2), Vector3(0.0f, INV_SQRT2, -INV_SQRT2), Vector3(-INV_SQRT2, 0.0f, -INV_SQRT2),
	Vector3(0.0f, -INV_SQRT2, -INV_SQRT2), Vector3(INV_SQRT2, 0.0f, -INV_SQRT2), Vector3(INV_SQRT2, INV_SQRT2, 0.0f),
	Vector3(-INV_SQRT2, INV_SQRT2, 0.0f), Vector3(-INV_SQRT2, -INV_SQRT2, 0.0f), Vector3(INV_SQRT2, -INV_SQRT2, 0.0f)
};

Vector3 phBoundBox::VertexNormals[8] = {                 // 0x006742E0
	Vector3(1.0f, 1.0f, 1.0f), Vector3(-1.0f, 1.0f, 1.0f), Vector3(-1.0f, -1.0f, 1.0f), Vector3(1.0f, -1.0f, 1.0f),
	Vector3(1.0f, 1.0f, -1.0f), Vector3(-1.0f, 1.0f, -1.0f), Vector3(-1.0f, -1.0f, -1.0f), Vector3(1.0f, -1.0f, -1.0f)
};

phPolyPair phBoundBox::EdgeVertices[12] = {              // 0x00674340
	phPolyPair(0, 1), phPolyPair(1, 2), phPolyPair(2, 3), phPolyPair(3, 0), phPolyPair(4, 5), phPolyPair(5, 6),
	phPolyPair(6, 7), phPolyPair(7, 4), phPolyPair(0, 4), phPolyPair(1, 5), phPolyPair(2, 6), phPolyPair(3, 7)
};

// The tables and variables of the impacts between two boxes. All their names are ours.
static const unsigned short FaceEdges[6][4] = {
	{ 8, 3, 11, 7 }, { 1, 9, 5, 10 }, { 0, 8, 4, 9 }, { 11, 2, 10, 6 }, { 3, 0, 1, 2 }, { 4, 7, 6, 5 }
};
static const unsigned short VertexEdges[8][3] = {
	{ 0, 3, 8 }, { 0, 9, 1 }, { 2, 1, 10 }, { 3, 2, 11 }, { 4, 8, 7 }, { 4, 5, 9 }, { 5, 6, 10 }, { 6, 7, 11 }
};
static const unsigned short EdgeFaces[12][2] = {
	{ 2, 4 }, { 1, 4 }, { 3, 4 }, { 0, 4 }, { 2, 5 }, { 1, 5 }, { 3, 5 }, { 0, 5 }, { 0, 2 }, { 1, 2 }, { 1, 3 }, { 0, 3 }
};

// Moves a point with a body, from its last matrix to its new one. In another file, the names of the parameters are ours.
void FUN_005bdd50(const Matrix34 &last, const Matrix34 &matrix, const Vector3 &point, Vector3 &moved);

static int NumBoxImpacts;                // -1 if the boxes are apart
static float BestTime;
static float MaxTime;
static float BestDepth;

// The edge between two faces, -1 if there is none.
// 0x005A8010
int FindEdge(int face1, int face2)
{
	for (int i = 0; i < 12; i++) {
		int a = EdgeFaces[i][0];
		int b = EdgeFaces[i][1];
		if ((a == face1 && b == face2) || (a == face2 && b == face1))
			return i;
	}
	return -1;
}


inline bool HasSameSign(float a, float b) { return (GetSignBit(a) ^ ~GetSignBit(b)) & 1; }

void FUN_005bd9d0(const Vector3 &startA, const Vector3 &endA, const Vector3 &directionA, const Vector3 &startB, const Vector3 &endB,
	const Vector3 &directionB, Vector3 &normal, Vector3 &positionA, Vector3 &positionB, float *distance, bool *isHit);

void FUN_005bdd50(const Matrix34 &last, const Matrix34 &matrix, const Vector3 &point, Vector3 &moved);

int FindEdge(int face1, int face2);

void FindNearestPart(const Vector3 &halfSize, const Vector3 &point, int *type, int *index);

int FindNearestFace(const Vector3 &halfSize, const Vector3 &point);

void ClipToFace(float t, int face, Vector3 &halfSize, float margin, Vector3 &start, Vector3 &end, Vector3 &direction, int *type,
	int *index, bool keepOutside);

void MarkVertexFace(int vertex, int face, bool isFirst);

void MarkEdgeFace(int edge, int face, bool isFirst);

void MarkEdgeFace(int edge, int face);

void SetOtherBox(const Vector3 &halfSize, const Vector3 &offset, bool isA);

void GetAxisSign(float cosine, int *sign, int *exactSign);

void UseBestAxis();

bool HasFreeAxes();

void UseBestFreeAxis();

bool IsBetterImpact(const Vector3 &point, const Vector3 &normal, float depth, const Matrix34 &lastA, const Matrix34 &a, const Matrix34 &lastB,
	const Matrix34 &b, float tolerance);

inline int GetRegion(const float &position, const float &halfSize)
{
	return -halfSize < position ? (position >= halfSize ? 2 : 1) : 0;
}

// 0x005A8050
void FindNearestPart(const Vector3 &halfSize, const Vector3 &point, int *type, int *index)
{
	int part = GetRegion(point.x, halfSize.x);
	int region = part;
	part = GetRegion(point.y, halfSize.y);
	region += part * 3;
	part = GetRegion(point.z, halfSize.z);
	switch (region + part * 9) {
	case 0:
		*type = 0;
		*index = 6;
		break;
	case 1:
		*type = 1;
		*index = 6;
		break;
	case 2:
		*type = 0;
		*index = 7;
		break;
	case 3:
		*type = 1;
		*index = 5;
		break;
	case 4:
		*type = 2;
		*index = 5;
		break;
	case 5:
		*type = 1;
		*index = 7;
		break;
	case 6:
		*type = 0;
		*index = 5;
		break;
	case 7:
		*type = 1;
		*index = 4;
		break;
	case 8:
		*type = 0;
		*index = 4;
		break;
	case 9:
		*type = 1;
		*index = 10;
		break;
	case 10:
		*type = 2;
		*index = 3;
		break;
	case 11:
		*type = 1;
		*index = 11;
		break;
	case 12:
		*type = 2;
		*index = 1;
		break;
	case 13:
		*type = -1;
		*index = -1;
		break;
	case 14:
		*type = 2;
		*index = 0;
		break;
	case 15:
		*type = 1;
		*index = 9;
		break;
	case 16:
		*type = 2;
		*index = 2;
		break;
	case 17:
		*type = 1;
		*index = 8;
		break;
	case 18:
		*type = 0;
		*index = 2;
		break;
	case 19:
		*type = 1;
		*index = 2;
		break;
	case 20:
		*type = 0;
		*index = 3;
		break;
	case 21:
		*type = 1;
		*index = 1;
		break;
	case 22:
		*type = 2;
		*index = 4;
		break;
	case 23:
		*type = 1;
		*index = 3;
		break;
	case 24:
		*type = 0;
		*index = 1;
		break;
	case 25:
		*type = 1;
		*index = 0;
		break;
	case 26:
		*type = 0;
		*index = 0;
		break;
	}
}


// 0x005A83A0
int FindNearestFace(const Vector3 &halfSize, const Vector3 &point)
{
	float best = FLT_MAX;
	int face = -1;
	float distance = halfSize.x - point.x;
	if (distance < best) {
		best = distance;
		face = 0;
	}
	distance = halfSize.x + point.x;
	if (distance < best) {
		best = distance;
		face = 1;
	}
	distance = halfSize.y - point.y;
	if (distance < best) {
		best = distance;
		face = 2;
	}
	distance = halfSize.y + point.y;
	if (distance < best) {
		best = distance;
		face = 3;
	}
	distance = halfSize.z - point.z;
	if (distance < best) {
		best = distance;
		face = 4;
	}
	distance = halfSize.z + point.z;
	if (distance < best) {
		best = distance;
		face = 5;
	}
	return face;
}


// 0x005A8470
void ClipToFace(float t, int face, Vector3 &halfSize, float margin, Vector3 &start, Vector3 &end, Vector3 &direction, int *type,
	int *index, bool keepOutside)
{
	Vector3 point(start);
	point.AddScaled(direction, t);
	int axis1 = face / 2;
	int axis2 = (axis1 + 1) % 3;
	Vector3 distance;
	distance.Abs(point);
	int axis3 = (axis2 + 1) % 3;
	bool isInside, isStartNearer;
	if (distance[axis2] >= halfSize[axis2]) {
		if (distance[axis3] < halfSize[axis3]) {
			isStartNearer = fabsf(start[axis2]) < fabsf(end[axis2]);
			isInside = distance[axis2] < halfSize[axis2] + margin;
		} else {
			isStartNearer = Vector2(start[axis2], start[axis3]).Mag2() < Vector2(end[axis2], end[axis3]).Mag2();
			Vector2 side(distance[axis2], distance[axis3]);
			Vector2 corner(halfSize[axis2], halfSize[axis3]);
			float radius = corner.Mag() + margin;
			isInside = side.Mag2() < radius * radius;
		}
	} else if (distance[axis3] >= halfSize[axis3]) {
		isStartNearer = fabsf(start[axis3]) < fabsf(end[axis3]);
		isInside = distance[axis3] < halfSize[axis3] + margin;
	} else {
		isStartNearer = fabsf(start[axis1]) < fabsf(end[axis1]);
		isInside = true;
	}
	bool isStartCut = keepOutside ? !(isInside || isStartNearer) : !isStartNearer;
	if (!isStartCut)
		end.Set(point);
	else
		start.Set(point);
	direction.Subtract(end, start);
	point.Average(end, start);
	FindNearestPart(halfSize, point, type, index);
	if (*type == -1 && !keepOutside) {
		// Both ends are inside.
		int face1 = FindNearestFace(halfSize, start);
		int face2 = FindNearestFace(halfSize, end);
		if (face1 == face2) {
			*type = 2;
			*index = face1;
			return;
		}
		if ((face2 == face1 + 1 && face1 % 2 == 0) || (face1 == face2 + 1 && face2 % 2 == 0)) {
			// Opposite faces: the nearest one of the others.
			float best = FLT_MAX;
			int nearest = 0;
			float low, high, depth;
			if (start.x > end.x) {
				high = start.x;
				low = end.x;
			} else {
				high = end.x;
				low = start.x;
			}
			if (face1 != 0 && face2 != 0) {
				depth = halfSize.x - low;
				if (depth < best) {
					best = depth;
					nearest = 0;
				}
			}
			if (face1 != 1 && face2 != 1) {
				depth = halfSize.x + high;
				if (depth < best) {
					best = depth;
					nearest = 1;
				}
			}
			if (start.y > end.y) {
				high = start.y;
				low = end.y;
			} else {
				high = end.y;
				low = start.y;
			}
			if (face1 != 2 && face2 != 2) {
				depth = halfSize.y - low;
				if (depth < best) {
					best = depth;
					nearest = 2;
				}
			}
			if (face1 != 3 && face2 != 3) {
				depth = halfSize.y + high;
				if (depth < best) {
					best = depth;
					nearest = 3;
				}
			}
			if (start.z > end.z) {
				high = start.z;
				low = end.z;
			} else {
				high = end.z;
				low = start.z;
			}
			if (face1 != 4 && face2 != 4) {
				depth = halfSize.z - low;
				if (depth < best) {
					best = depth;
					nearest = 4;
				}
			}
			if (face1 != 5 && face2 != 5) {
				depth = halfSize.z + high;
				if (depth < best) {
					best = depth;
					nearest = 5;
				}
			}
			*type = 2;
			*index = nearest;
			return;
		}
		float start2 = halfSize[axis2] - fabsf(start[axis2]);
		float start3 = halfSize[axis3] - fabsf(start[axis3]);
		float end2 = halfSize[axis2] - fabsf(end[axis2]);
		float end3 = halfSize[axis3] - fabsf(end[axis3]);
		if (start.Dist(end) > fabsf(start2 * start2 + start3 * start3 - (end2 * end2 + end3 * end3))) {
			*type = 1;
			*index = FindEdge(face1, face2);
			return;
		}
		*type = 2;
		axis1 = face1 / 2;
		axis2 = face2 / 2;
		float depth1 = halfSize[axis1] - Min(fabsf(start[axis1]), fabsf(end[axis1]));
		float depth2 = halfSize[axis2] - Min(fabsf(start[axis2]), fabsf(end[axis2]));
		if (depth1 < depth2)
			*index = face1;
		else
			*index = face2;
	}
}

// 0x005A8A00
phBoundBox::~phBoundBox()
{
}

// 0x005A8A10
phMaterial *phBoundBox::GetMaterialByIndex(int index) const
{
	return Material;
}

// 0x005A8A20
void phBoundBox::SetMaterial(phMaterial *material)
{
	Material = material;
}

// 0x005A8A30
phMaterial *phBoundBox::GetMaterial(int index, int part) const
{
	return Material;
}

// 0x005A8A40
float phBoundBox::GetVolume() const
{
	return (Max.z - Min.z) * (Max.y - Min.y) * (Max.x - Min.x);
}

// 0x005A8A60
float phBoundBox::GetEdgeCosine(int edge) const
{
	return 0.70710678f;
}

// 0x005A8A70
bool phBoundBox::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("size: ");
	tokenizer.Put(Size);
	tokenizer.PutDelimiter("\n");
	if (IsOffset) {
		tokenizer.PutDelimiter("centroid: ");
		tokenizer.Put(Offset);
		tokenizer.PutDelimiter("\n");
	}
	if (HasCentroid) {
		tokenizer.PutDelimiter("cg: ");
		tokenizer.Put(Centroid);
		tokenizer.PutDelimiter("\n");
	}
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("materials: ");
	tokenizer.Put(NumMaterials);
	tokenizer.PutDelimiter("\n");
	if (NumMaterials > 0)
		Material->Save(tokenizer);
	tokenizer.PutDelimiter("\n");
	return true;
}

// 0x005A8B90
bool phBoundBox::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.Put(Size);
	tokenizer.Put(Offset);
	tokenizer.Put(Centroid);
	tokenizer.Put(NumMaterials);
	if (NumMaterials)
		Material->SaveBinary(tokenizer.GetStream());
	return true;
}

// 0x005A8C00
void phBoundBox::SetSize(const Vector3 &size)
{
	Size.Set(size);
	for (int i = 7; i >= 0; i--) {
		Vector3 *vertex = &BoxVertices[i];
		vertex->Multiply(UnitVertices[i], size);
		BoxVertices[i].Add(Offset);
	}
	for (int j = 5; j >= 0; j--)
		BoxPolygons[j].CalculateNormal(BoxVertices);
	CalculateExtents();
}

// 0x005A8CB0
void phBoundBox::SetOffset(const Vector3 &offset)
{
	Vector3 *vertices = Vertices;
	for (int i = 7; i >= 0; i--) {
		vertices[i].Set(UnitVertices[i].x * Size.x, UnitVertices[i].y * Size.y, UnitVertices[i].z * Size.z);
		vertices[i].Add(offset);
	}
	phBound::SetOffset(offset);
	CalculateExtents();
}

// 0x005A8D40
void phBoundBox::ShiftOffset(const Vector3 &offset)
{
	for (int i = 0; i < 8; i++)
		BoxVertices[i].Add(offset);
	CalculateExtents();
}

// 0x005A8EB0
void phBoundBox::CalculateExtents()
{
	Max.Scale(Size, 0.5f);
	Min.Negate(Max);
	Radius = Max.Length();
	Max.Add(Offset);
	Min.Add(Offset);
	Unknown3C = sqrtf(::Max(Max.Length2(), Min.Length2()));
	UpdateTolerance();
}

// 0x005A8FB0
float phBoundBox::GetExtent(const Vector3 &direction) const
{
	Vector3 v(direction);
	v.Normalize();
	Vector3 halfSize(Max);
	halfSize.Subtract(Min);
	halfSize.Scale(0.5f);
	return v.x * Offset.x + (v.y * Offset.y + (v.z * Offset.z + (fabsf(v.x * halfSize.x) + (fabsf(v.y * halfSize.y) + fabsf(v.z * halfSize.z)))));
}

// 0x005A9060
const Vector3 &phBoundBox::GetEdgeNormal(int edge, Vector3 &normal) const
{
	return EdgeNormals[edge];
}

// 0x005A9080
Vector3 phBoundBox::ComputeAngInertia(float mass) const
{
	Vector3 angInertia;
	ComputeBoxAngInertia(mass, Max.x - Min.x, Max.y - Min.y, Max.z - Min.z, angInertia);
	return angInertia;
}

static int AxisUsed[3][3];
static int AxisSign[3][3];
static float AxisCosine[3][3];
static Vector3 OtherAxes[3];             // the axes of one box in the space of the other
static Vector3 OtherVertices[8];
static unsigned char EdgePairs[12][12];  // for an edge of each box, what has already been tested with them


// 0x005A90D0
bool phBoundBox::TestImpactSphere(phImpact *impact)
{
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	const phBound *boundB = impact->BoundB;
	Vector3 center(matrixB.d);
	center.Subtract(matrixA.d);
	Vector3 worldMovement, movement;
	ComputeRelativeMovement(matrixA, impact->LastMatrixA, impact->LastMatrixB, center, worldMovement);
	UnTransform3x3InOrder<123, 231, 231>(movement, worldMovement, matrixA);
	if (boundB->IsOffset)
		center.Add(boundB->Offset);
	Vector3 end;
	UnTransform3x3InOrder<132, 231, 231>(end, center, matrixA);
	Vector3 start;
	start.Subtract(end, movement);
	float radius = boundB->GetRadius();
	float depth = 0.0f;
	float length = movement.Mag();
	Vector3 position, normal, positionB;
	bool isHit = false;
	if (TestHotdog(start, movement, radius, length, position, normal, depth, true)) {
		isHit = true;
		float t = depth / length;
		positionB.AddScaled(position, movement, t);
		depth = -(normal.Dot(movement) * t);
	} else if (TestSphere(end, radius, position, normal, depth)) {
		isHit = true;
		positionB.SubtractScaled(position, normal, depth);
	}
	if (isHit) {
		center.Set(position);
		Vector3 halfSize(Max);
		if (IsOffset) {
			halfSize.Subtract(Offset);
			center.Subtract(Offset);
		}
		int type, index;
		FindNearestPart(halfSize, center, &type, &index);
		normal.Negate();
		TransformInOrder<231, 123, 123>(position, position, matrixA);
		TransformInOrder<231, 123, 123>(positionB, positionB, matrixA);
		Transform3x3InOrder<123, 231, 231>(normal, normal, matrixA);
		impact->AddContact(position, positionB, normal, depth, type, index, 0);
	}
	return isHit;
}

// A vertex of one box touches a face of the other: its edges need no test with those of the face.
// 0x005A94D0
void MarkVertexFace(int vertex, int face, bool isFirst)
{
	int i;
	if (isFirst) {
		for (i = 0; i < 3; i++) {
			EdgePairs[VertexEdges[vertex][i]][FaceEdges[face][0]] |= 1;
			EdgePairs[VertexEdges[vertex][i]][FaceEdges[face][1]] |= 1;
			EdgePairs[VertexEdges[vertex][i]][FaceEdges[face][2]] |= 1;
			EdgePairs[VertexEdges[vertex][i]][FaceEdges[face][3]] |= 1;
		}
	} else {
		for (i = 0; i < 3; i++) {
			int edge = VertexEdges[vertex][i];
			EdgePairs[FaceEdges[face][0]][edge] |= 2;
			EdgePairs[FaceEdges[face][1]][edge] |= 2;
			EdgePairs[FaceEdges[face][2]][edge] |= 2;
			EdgePairs[FaceEdges[face][3]][edge] |= 2;
		}
	}
}

// 0x005A95E0
void MarkEdgeFace(int edge, int face, bool isFirst)
{
	if (isFirst) {
		EdgePairs[edge][FaceEdges[face][0]] |= 4;
		EdgePairs[edge][FaceEdges[face][1]] |= 4;
		EdgePairs[edge][FaceEdges[face][2]] |= 4;
		EdgePairs[edge][FaceEdges[face][3]] |= 4;
	} else {
		EdgePairs[FaceEdges[face][0]][edge] |= 4;
		EdgePairs[FaceEdges[face][1]][edge] |= 4;
		EdgePairs[FaceEdges[face][2]][edge] |= 4;
		EdgePairs[FaceEdges[face][3]][edge] |= 4;
	}
}

// 0x005A96E0
void MarkEdgeFace(int edge, int face)
{
	EdgePairs[edge][FaceEdges[face][0]] |= 4;
	EdgePairs[edge][FaceEdges[face][1]] |= 4;
	EdgePairs[edge][FaceEdges[face][2]] |= 4;
	EdgePairs[edge][FaceEdges[face][3]] |= 4;
}

// Sets the axes and the vertices of one box in the space of the other. The offset is that of its center.
// 0x005A9760
void SetOtherBox(const Vector3 &halfSize, const Vector3 &offset, bool isA)
{
	if (isA) {
		OtherAxes[0].Set(AxisCosine[0][0], AxisCosine[0][1], AxisCosine[0][2]);
		OtherAxes[1].Set(AxisCosine[1][0], AxisCosine[1][1], AxisCosine[1][2]);
		OtherAxes[2].Set(AxisCosine[2][0], AxisCosine[2][1], AxisCosine[2][2]);
	} else {
		OtherAxes[0].Set(AxisCosine[0][0], AxisCosine[1][0], AxisCosine[2][0]);
		OtherAxes[1].Set(AxisCosine[0][1], AxisCosine[1][1], AxisCosine[2][1]);
		OtherAxes[2].Set(AxisCosine[0][2], AxisCosine[1][2], AxisCosine[2][2]);
	}
	Vector3 x, y, z;
	x.Scale(OtherAxes[0], halfSize.x);
	y.Scale(OtherAxes[1], halfSize.y);
	z.Scale(OtherAxes[2], halfSize.z);
	OtherVertices[0].Add(y, x);
	OtherVertices[1].Subtract(y, x);
	OtherVertices[2].Negate(OtherVertices[0]);
	OtherVertices[3].Negate(OtherVertices[1]);
	OtherVertices[0].Add(z);
	OtherVertices[1].Add(z);
	OtherVertices[2].Add(z);
	OtherVertices[3].Add(z);
	OtherVertices[4].Negate(OtherVertices[2]);
	OtherVertices[5].Negate(OtherVertices[3]);
	OtherVertices[6].Negate(OtherVertices[0]);
	OtherVertices[7].Negate(OtherVertices[1]);
	OtherVertices[0].Add(offset);
	OtherVertices[1].Add(offset);
	OtherVertices[2].Add(offset);
	OtherVertices[3].Add(offset);
	OtherVertices[4].Add(offset);
	OtherVertices[5].Add(offset);
	OtherVertices[6].Add(offset);
	OtherVertices[7].Add(offset);
}

// The sign of the cosine of two axes, and 0 for the first one if they are almost at a right angle.
// 0x005A9BF0
void GetAxisSign(float cosine, int *sign, int *exactSign)
{
	if (cosine > 0.035f) {
		*sign = 1;
		*exactSign = 1;
	} else if (cosine > 0.0f) {
		*sign = 0;
		*exactSign = 1;
	} else if (cosine < -0.035f) {
		*sign = -1;
		*exactSign = -1;
	} else if (cosine < 0.0f) {
		*sign = 0;
		*exactSign = -1;
	} else {
		*sign = 0;
		*exactSign = 0;
	}
}

// Uses the pair of axes with the largest cosine of those that are left.
// 0x005A9CA0
void UseBestAxis()
{
	int bestRow = -1;
	int bestColumn = -1;
	float best = 0.0f;
	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			if (AxisUsed[i][j] == 0 && AxisSign[i][j] != 0) {
				float cosine = fabsf(AxisCosine[i][j]);
				if (cosine > best) {
					best = cosine;
					bestRow = i;
					bestColumn = j;
				}
			}
		}
	}
	AxisUsed[bestRow][bestColumn] = AxisSign[bestRow][bestColumn];
}

// Whether each axis of both boxes has one or two axes left.
// 0x005A9D20
bool HasFreeAxes()
{
	for (int i = 0; i < 3; i++) {
		int row = 0;
		int column = 0;
		if (AxisUsed[i][0] == 0)
			row++;
		if (AxisUsed[0][i] == 0)
			column++;
		if (AxisUsed[i][1] == 0)
			row++;
		if (AxisUsed[1][i] == 0)
			column++;
		if (AxisUsed[i][2] == 0)
			row++;
		if (AxisUsed[2][i] == 0)
			column++;
		if ((row != 1 && row != 2) || (column != 1 && column != 2))
			return false;
	}
	return true;
}

// As UseBestAxis, but only with a pair that keeps axes free.
// 0x005A9DA0
void UseBestFreeAxis()
{
	int bestRow = -1;
	int bestColumn = -1;
	float best = 0.0f;
	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			if (AxisUsed[i][j] == 0 && AxisSign[i][j] != 0) {
				float cosine = fabsf(AxisCosine[i][j]);
				if (cosine > best) {
					AxisUsed[i][j] = 1;
					if (HasFreeAxes()) {
						best = cosine;
						bestRow = i;
						bestColumn = j;
					}
					AxisUsed[i][j] = 0;
				}
			}
		}
	}
	AxisUsed[bestRow][bestColumn] = AxisSign[bestRow][bestColumn];
}

static const unsigned short QuadVertices[6][4] = {
	{ 4, 0, 3, 7 }, { 2, 1, 5, 6 }, { 1, 0, 4, 5 }, { 7, 3, 2, 6 }, { 3, 0, 1, 2 }, { 5, 4, 7, 6 }
};

// Whether an impact is better than the one that has been found. The point moves with both boxes: its way along the normal and the
// depth give the time since the impact.
// 0x005A9E50
bool IsBetterImpact(const Vector3 &point, const Vector3 &normal, float depth, const Matrix34 &lastA, const Matrix34 &a, const Matrix34 &lastB,
	const Matrix34 &b, float tolerance)
{
	Vector3 pointA, pointB, way;
	FUN_005bdd50(lastA, a, point, pointA);
	FUN_005bdd50(lastB, b, point, pointB);
	way.Subtract(pointB, pointA);
	float distance = way.Dot(normal);
	float penetration = depth - tolerance;
	float time, newDepth;
	if (distance > 0.0f) {
		if (penetration > 0.0f) {
			time = penetration / distance;
			newDepth = penetration;
		} else {
			time = 0.0f;
			newDepth = 0.0f;
		}
	} else {
		time = FLT_MAX;
		newDepth = penetration;
	}
	if (NumBoxImpacts > 0 && ((BestTime < MaxTime && BestTime <= time) || BestDepth <= newDepth))
		return false;
	BestTime = time;
	BestDepth = newDepth;
	return true;
}


static const int SignVertices[8] = { 6, 7, 5, 4, 2, 3, 1, 0 };

// 0x005A9F70
void phBoundBox::FindBoxVertexImpacts(const Vector3 &halfSize, const Vector3 &lastOffset, const Vector3 &offset, phImpact *impact, bool isFirst,
	const Matrix34 &a, const Matrix34 &lastA, const Matrix34 &b, const Matrix34 &lastB, float tolerance)
{
	Vector3 impactNormal(0.0f, 1.0f, 0.0f);
	Vector3 position(0.0f, 0.0f, 0.0f);
	for (int face = 0; face < 6; face++) {
		Vector3 normal;
		normal.Set(FaceNormals[face]);
		if (Dot132(normal, lastOffset) <= 0.0f)
			continue;
		// The vertex that is the furthest inside, and the axes of the other box that are not parallel to the face.
		int sign = -1;
		bool isPositive = true;
		if (face & 1) {
			sign = 1;
			isPositive = false;
		}
		int axis = face >> 1;
		int x, y, z;
		bool signX, signY, signZ;
		if (isFirst) {
			x = AxisUsed[0][axis] * sign;
			y = AxisUsed[1][axis] * sign;
			z = AxisUsed[2][axis] * sign;
			signX = (AxisSign[0][axis] >= 0) ^ isPositive;
			signY = (AxisSign[1][axis] >= 0) ^ isPositive;
			signZ = (AxisSign[2][axis] >= 0) ^ isPositive;
		} else {
			x = AxisUsed[axis][0] * sign;
			y = AxisUsed[axis][1] * sign;
			z = AxisUsed[axis][2] * sign;
			signX = (AxisSign[axis][0] >= 0) ^ isPositive;
			signY = (AxisSign[axis][1] >= 0) ^ isPositive;
			signZ = (AxisSign[axis][2] >= 0) ^ isPositive;
		}
		int vertex = SignVertices[signX + (signY + signZ * 2) * 2];
		Vector3 point;
		point.Set(OtherVertices[vertex]);
		float depth = fabsf(normal.Dot(halfSize)) - Dot132(point, normal);
		if (depth < 0.0f) {
			NumBoxImpacts = -1;
			return;
		}

		Vector3 temp;
		if (x * y * z != 0) {
			// Only a vertex touches the face.
			if (((face == 0 || face == 1) && fabsf(point.y) <= halfSize.y && fabsf(point.z) <= halfSize.z)
				|| ((face == 2 || face == 3) && fabsf(point.x) <= halfSize.x && fabsf(point.z) <= halfSize.z)
				|| ((face == 4 || face == 5) && fabsf(point.x) <= halfSize.x && fabsf(point.y) <= halfSize.y)) {
				temp.Set(normal);
				Transform3x3InOrder<231, 123, 123>(normal, temp, b);
				temp.Scale(depth * 0.5f);
				temp.Add(point);
				temp.Add(offset);
				TransformInOrder<231, 123, 123>(position, temp, b);
				if (IsBetterImpact(position, normal, depth, a, lastA, b, lastB, tolerance)) {
					Vector3 contactNormal;
					int type, indexA, indexB;
					contactNormal.Set(normal);
					if (isFirst) {
						type = 1;
						indexA = vertex;
						indexB = face;
					} else {
						contactNormal.Negate();
						type = 2;
						indexA = face;
						indexB = vertex;
					}
					impact->NumContacts = impact->NumOldContacts;
					impact->AddContact(position, position, contactNormal, depth, type, indexA, indexB);
					NumBoxImpacts = 1;
				} else {
					// An original bug: the normal is in world space here, the vertices are not.
					float extent = fabsf(normal.Dot(halfSize));
					for (int i = 0; i < 8; i++) {
						if (i != vertex && extent > Dot132(normal, OtherVertices[i]))
							MarkVertexFace(i, face, isFirst);
					}
				}
			}
			MarkVertexFace(vertex, face, isFirst);
		} else if (x * y == 0 && y * z == 0 && x * z == 0) {
			// Two faces. Only tested for one of the boxes, the result is the same.
			MarkVertexFace(vertex, face, isFirst);
			if (!isFirst)
				continue;
			Vector3 positions[8];
			Vector3 otherNormal(0.0f, 1.0f, 0.0f);
			Vector3 vertices[8];
			Vector2 pointsA[4];
			Vector2 pointsB[4];
			vertices[0].Multiply(VertexNormals[0], halfSize);
			vertices[1].Multiply(VertexNormals[1], halfSize);
			vertices[2].Multiply(VertexNormals[2], halfSize);
			vertices[3].Multiply(VertexNormals[3], halfSize);
			vertices[4].Negate(vertices[2]);
			vertices[5].Negate(vertices[3]);
			vertices[6].Negate(vertices[0]);
			vertices[7].Negate(vertices[1]);
			int otherFace = -1;
			if (x == 1) {
				otherFace = 0;
				otherNormal.Set(OtherAxes[0]);
			} else if (x == -1) {
				otherFace = 1;
				otherNormal.Negate(OtherAxes[0]);
			} else if (y == 1) {
				otherFace = 2;
				otherNormal.Set(OtherAxes[1]);
			} else if (y == -1) {
				otherFace = 3;
				otherNormal.Negate(OtherAxes[1]);
			} else if (z == 1) {
				otherFace = 4;
				otherNormal.Set(OtherAxes[2]);
			} else if (z == -1) {
				otherFace = 5;
				otherNormal.Negate(OtherAxes[2]);
			}
			int i;
			for (i = 0; i < 4; i++) {
				OtherVertices[QuadVertices[otherFace][i]].GetVector2(face, pointsA[i]);
				vertices[QuadVertices[face][3 - i]].GetVector2(face, pointsB[i]);
				MarkEdgeFace(FaceEdges[otherFace][i], face);
			}
			phPolyIntersection corners[8];
			int numCorners = phIntersectPolygons(4, pointsA, 4, pointsB, corners);
			if (numCorners == 0)
				continue;
			float depths[8];
			int indicesA[8], indicesB[8], types[8];
			int count = 0;
			bool isInside = false;
			for (i = 0; i < numCorners; i++) {
				Vector3 pointA, pointB;
				if (corners[i].Type == phPolyIntersection::CROSSING) {
					int index = corners[i].IndexA;
					int next = index + 1;
					if (next == 4)
						next = 0;
					pointA.Subtract(OtherVertices[QuadVertices[otherFace][next]], OtherVertices[QuadVertices[otherFace][index]]);
					pointA.Scale(corners[i].TA);
					pointA.Add(OtherVertices[QuadVertices[otherFace][index]]);
					pointB.Set(vertices[QuadVertices[face][0]]);
					pointB.Subtract(pointA);
					depth = pointB.Dot(normal);
					if (depth >= 0.0f) {
						position.Set(pointA);
						impactNormal.Set(normal);
						isInside = true;
					} else {
						isInside = false;
					}
				} else if (corners[i].Type == phPolyIntersection::VERTEXA) {
					pointA.Set(OtherVertices[QuadVertices[otherFace][corners[i].IndexA]]);
					pointB.Set(vertices[QuadVertices[face][0]]);
					pointB.Subtract(pointA);
					depth = pointB.Dot(normal);
					if (depth >= 0.0f) {
						position.Set(pointA);
						impactNormal.Set(normal);
						isInside = true;
					} else {
						isInside = false;
					}
				} else if (corners[i].Type == phPolyIntersection::VERTEXB) {
					pointA.Set(OtherVertices[QuadVertices[otherFace][0]]);
					pointB.Set(vertices[QuadVertices[face][3 - corners[i].IndexB]]);
					pointA.Subtract(pointB);
					depth = Dot132(pointA, otherNormal);
					if (depth >= 0.0f) {
						position.Set(pointB);
						impactNormal.Set(otherNormal);
						isInside = true;
					} else {
						isInside = false;
					}
				}
				if (isInside) {
					depths[count] = depth;
					positions[count].Set(position);
					positions[count].AddScaled(impactNormal, depth * 0.5f);
					positions[count].Add(offset);
					types[count] = corners[i].Type;
					if (corners[i].Type == phPolyIntersection::CROSSING) {
						indicesA[count] = FaceEdges[otherFace][corners[i].IndexA];
						if (corners[i].IndexB == 0)
							indicesB[count] = FaceEdges[face][2];
						else if (corners[i].IndexB == 2)
							indicesB[count] = FaceEdges[face][0];
						else
							indicesB[count] = FaceEdges[face][corners[i].IndexB];
					} else if (corners[i].Type == phPolyIntersection::VERTEXA) {
						indicesA[count] = QuadVertices[otherFace][corners[i].IndexA];
						indicesB[count] = face;
					} else if (corners[i].Type == phPolyIntersection::VERTEXB) {
						indicesA[count] = otherFace;
						indicesB[count] = QuadVertices[face][3 - corners[i].IndexB];
					}
					count++;
				}
			}
			if (count == 0) {
				NumBoxImpacts = -1;
				return;
			}

			// The test is for the mean of all points.
			float totalDepth = depths[0];
			position.Set(positions[0]);
			for (i = 1; i < count; i++) {
				totalDepth += depths[i];
				position.Add(positions[i]);
			}
			float share = 1.0f / count;
			Vector3 local;
			local.Set(normal);
			{
				normal.x = (local.y * b.b.x + local.z * b.c.x) + local.x * b.a.x;
				normal.y = (local.x * b.a.y + local.y * b.b.y) + local.z * b.c.y;
				normal.z = (local.x * b.a.z + local.y * b.b.z) + local.z * b.c.z;
			}
			local.Scale(position, share);
			TransformInOrder<231, 132, 132>(position, local, b);
			if (IsBetterImpact(position, normal, totalDepth * share, a, lastA, b, lastB, tolerance)) {
				Transform3x3InOrder<231, 231, 132>(impactNormal, otherNormal, b);
				impact->NumContacts = impact->NumOldContacts;
				for (i = 0; i < count; i++) {
					Vector3 contactPosition, contactNormal;
					TransformInOrder<123, 123, 231>(contactPosition, positions[i], b);
					if (types[i] == phPolyIntersection::VERTEXB)
						contactNormal.Negate(impactNormal);
					else
						contactNormal.Set(normal);
					impact->AddContact(contactPosition, contactPosition, contactNormal, depths[i], types[i], indicesA[i], indicesB[i]);
				}
				NumBoxImpacts = count;
			}
		} else {
			// An edge.
			int edge;
			if (x == 1) {
				if (y == 1)
					edge = 8;
				else if (y == 0)
					edge = z == 1 ? 3 : 7;
				else
					edge = 11;
			} else if (x == 0) {
				if (y == 1)
					edge = z == 1 ? 0 : 4;
				else
					edge = z == 1 ? 2 : 6;
			} else {
				if (y == 1)
					edge = 9;
				else if (y == 0)
					edge = z == 1 ? 1 : 5;
				else
					edge = 10;
			}
			MarkEdgeFace(edge, face, isFirst);
			int vertex2 = EdgeVertices[edge].Vertex1;
			if (vertex2 == vertex)
				vertex2 = EdgeVertices[edge].Vertex2;
			Vector3 direction;
			direction.Subtract(OtherVertices[vertex2], OtherVertices[vertex]);
			float t1, t2;
			int side1, side2;
			if (!FindTValuesLineToBoxFace(OtherVertices[vertex], direction, normal, halfSize, &t1, &t2, &side1, &side2)) {
				MarkVertexFace(vertex, face, isFirst);
				MarkVertexFace(vertex2, face, isFirst);
				continue;
			}
			if (t1 < 0.0f)
				t1 = 0.0f;
			if (t2 > 1.0f)
				t2 = 1.0f;
			Vector3 point1, point2;
			point1.Scale(direction, t1);
			point1.Add(OtherVertices[vertex]);
			point2.Scale(direction, t2);
			point2.Add(OtherVertices[vertex]);
			float extent = fabsf(normal.Dot(halfSize));
			float depth2 = extent - point2.Dot(normal);
			float depth1 = extent - point1.DotProduct(normal);
			if (depth1 >= 0.0f) {
				temp.Set(normal);
				Transform3x3InOrder<231, 123, 123>(normal, temp, b);
				temp.Scale(depth1 * 0.5f);
				temp.Add(point1);
				temp.Add(offset);
				TransformInOrder<231, 123, 123>(point1, temp, b);
				if (depth2 >= 0.0f) {
					temp.Add(point2, offset);
					TransformInOrder<231, 123, 123>(point2, temp, b);
					point2.AddScaled(normal, depth2 * 0.5f);
					position.Add(point2, point1);
					position.Scale(0.5f);
					if (!IsBetterImpact(position, normal, (depth2 + depth1) * 0.5f, a, lastA, b, lastB, tolerance))
						continue;
					Vector3 contactNormal;
					contactNormal.Set(normal);
					int type1, indexA1, indexB1;
					if (t1 == 0.0f) {
						if (isFirst) {
							type1 = 1;
							indexA1 = vertex;
							indexB1 = face;
						} else {
							contactNormal.Negate();
							type1 = 2;
							indexA1 = face;
							indexB1 = vertex;
						}
						MarkVertexFace(vertex, face, isFirst);
					} else {
						type1 = 0;
						if (isFirst) {
							indexA1 = edge;
							indexB1 = FaceEdges[face][side1];
						} else {
							contactNormal.Negate();
							indexA1 = FaceEdges[face][side1];
							indexB1 = edge;
						}
					}
					if (t2 <= t1) {
						impact->NumContacts = impact->NumOldContacts;
						impact->AddContact(point1, point1, contactNormal, depth1, type1, indexA1, indexB1);
						NumBoxImpacts = 1;
					} else {
						int type2, indexA2, indexB2;
						if (t2 == 1.0f) {
							if (isFirst) {
								type2 = 1;
								indexA2 = vertex2;
								indexB2 = face;
							} else {
								type2 = 2;
								indexA2 = face;
								indexB2 = vertex2;
							}
							MarkVertexFace(vertex2, face, isFirst);
						} else {
							type2 = 0;
							if (isFirst) {
								indexA2 = edge;
								indexB2 = FaceEdges[face][side2];
							} else {
								indexA2 = FaceEdges[face][side2];
								indexB2 = edge;
							}
						}
						impact->NumContacts = impact->NumOldContacts;
						impact->AddContact(point1, point1, contactNormal, depth1, type1, indexA1, indexB1);
						impact->AddContact(point2, point2, contactNormal, depth2, type2, indexA2, indexB2);
						NumBoxImpacts = 2;
					}
				} else {
					Vector3 contactNormal;
					contactNormal.Set(normal);
					int type, indexA, indexB;
					if (t1 == 0.0f) {
						if (isFirst) {
							type = 1;
							indexA = vertex;
							indexB = face;
						} else {
							contactNormal.Negate();
							type = 2;
							indexA = face;
							indexB = vertex;
						}
						MarkVertexFace(vertex, face, isFirst);
					} else {
						type = 0;
						if (isFirst) {
							indexA = edge;
							indexB = FaceEdges[face][side1];
						} else {
							contactNormal.Negate();
							indexA = FaceEdges[face][side1];
							indexB = edge;
						}
					}
					if (!IsBetterImpact(point1, normal, depth1, a, lastA, b, lastB, tolerance))
						continue;
					impact->NumContacts = impact->NumOldContacts;
					impact->AddContact(point1, point1, contactNormal, depth1, type, indexA, indexB);
					NumBoxImpacts = 1;
				}
			} else if (depth2 >= 0.0f) {
				temp.Set(normal);
				Transform3x3InOrder<231, 123, 123>(normal, temp, b);
				temp.Scale(depth2 * 0.5f);
				temp.Add(point2);
				temp.Add(offset);
				TransformInOrder<231, 123, 123>(point2, temp, b);
				Vector3 contactNormal;
				contactNormal.Set(normal);
				int type, indexA, indexB;
				if (t2 == 1.0f) {
					if (isFirst) {
						type = 1;
						indexA = vertex2;
						indexB = face;
					} else {
						contactNormal.Negate();
						type = 2;
						indexA = face;
						indexB = vertex2;
					}
					MarkVertexFace(vertex2, face, isFirst);
				} else {
					type = 0;
					if (isFirst) {
						indexA = edge;
						indexB = FaceEdges[face][side2];
					} else {
						contactNormal.Negate();
						indexA = FaceEdges[face][side2];
						indexB = edge;
					}
				}
				if (!IsBetterImpact(point2, normal, depth2, a, lastA, b, lastB, tolerance))
					continue;
				impact->NumContacts = impact->NumOldContacts;
				impact->AddContact(point2, point2, contactNormal, depth2, type, indexA, indexB);
				NumBoxImpacts = 1;
			} else {
				NumBoxImpacts = -1;
				return;
			}
		}
	}
}

// 0x005ABAD0
int phBoundBox::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	const Vector3 &start = segment->StartPos;
	const Vector3 &end = segment->EndPos;
	Vector3 dir, normal1, normal2;
	float t1, t2;
	int side1, side2;
	dir.Subtract(end, start);
	int count = SegmentToAlignedBoxIntersections(start, dir, Min, Max, &t1, &t2, &normal1, &normal2, &side1, &side2);
	if ((!in || segment->Flag == 3) && count > 0)
		return 1;
	if (count >= 1) {
		Vector3 v;
		v.Subtract(end, BoxVertices[QuadVertices[side1][0]]);
		in->Depth = -v.Dot(normal1);
		in->Normal.Set(normal1);
		in->Position.AddScaled(start, dir, t1);
		in->Index = side1;
		in->IsFront = true;
		in->Distance = t1;
	}
	if (count == 2) {
		if (out) {
			Vector3 v;
			v.Subtract(start, BoxVertices[QuadVertices[side2][0]]);
			out->Depth = -v.Dot(normal2);
			out->Normal.Set(normal2);
			out->Position.AddScaled(start, dir, t2);
			out->Index = side2;
			out->IsFront = false;
			out->Distance = t2;
		} else {
			count = 1;
		}
	}
	return count;
}

// 0x005ABCB0
bool phBoundBox::TestPoint(const Vector3 &point, phIntersection *intersection) const
{
	Vector3 local(point);
	if (IsOffset)
		local.Subtract(Offset);
	Vector3 halfSize;
	halfSize.Subtract(Max, Min);
	halfSize.Scale(0.5f);
	for (int i = 0; i < 3; i++) {
		if (local[i] > halfSize[i] || local[i] < -halfSize[i])
			return false;
	}
	Vector3 depth;
	depth.Abs(local);
	depth.Negate();
	depth.Add(halfSize);
	int axis = MinIndex(depth.x, depth.y, depth.z);
	int side = axis * 2;
	if (local[axis] < 0.0f)
		side++;
	intersection->Set(point, FaceNormals[side], 0.0f, depth[axis], side, false, 0);
	return true;
}


// 0x005ABE10
bool phBoundBox::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	Vector3 halfSize(Max);
	Vector3 local(center);
	if (IsOffset) {
		halfSize.Subtract(Offset);
		local.Subtract(Offset);
	}
	Vector3 reach;
	reach.Set(halfSize);
	reach.AddScalar(radius);
	if (local.x > reach.x || -reach.x > local.x || local.y > reach.y || -reach.y > local.y || local.z > reach.z || -reach.z > local.z)
		return false;
	int type, index;
	FindNearestPart(halfSize, local, &type, &index);
	switch (type) {
	case 0: {
		Vector3 vertex(UnitVertices[index]);
		vertex.Scale(2.0f);
		vertex.Multiply(halfSize);
		normal.Subtract(local, vertex);
		float distance2 = normal.Length2();
		depth = distance2;
		if (radius * radius < distance2)
			return false;
		if (distance2 > 0.0f) {
			distance2 = depth = sqrtf(distance2);
			normal.InvScale(distance2);
		} else {
			depth = 0.0f;
			normal.Normalize(VertexNormals[index]);
		}
		position.Set(vertex);
		depth = radius - depth;
		break;
	}
	case 1: {
		int face1 = EdgeFaces[index][0];
		int face2 = EdgeFaces[index][1];
		int axis1 = face1 / 2;
		int axis2 = face2 / 2;
		int axis3 = 3 - axis2 - axis1;
		normal[axis1] = local[axis1] - halfSize[axis1] * FaceNormals[face1][axis1];
		normal[axis2] = local[axis2] - halfSize[axis2] * FaceNormals[face2][axis2];
		float distance2 = normal[axis1] * normal[axis1] + normal[axis2] * normal[axis2];
		depth = distance2;
		if (radius * radius < distance2)
			return false;
		if (distance2 > 0.0f) {
			depth = sqrtf(distance2);
			float scale = 1.0f / depth;
			normal[axis1] *= scale;
			normal[axis2] *= scale;
			normal[axis3] = 0.0f;
		} else {
			depth = 0.0f;
			normal.Set(EdgeNormals[index]);
		}
		depth = radius - depth;
		position[axis1] = halfSize[axis1] * FaceNormals[face1][axis1];
		position[axis2] = halfSize[axis2] * FaceNormals[face2][axis2];
		position[axis3] = local[axis3];
		break;
	}
	case 2: {
		int axis1 = index / 2;
		int axis2 = (axis1 + 1) % 3;
		int axis3 = (axis2 + 1) % 3;
		position[axis1] = FaceNormals[index][axis1] * halfSize[axis1];
		position[axis2] = local[axis2];
		position[axis3] = local[axis3];
		normal.Set(FaceNormals[index]);
		depth = radius - (float)fabs(local[axis1]) + halfSize[axis1];
		break;
	}
	case -1: {
		// The center is inside of the box: out through the nearest face.
		int axis1 = MinIndex(halfSize.x - (float)fabs(local.x), halfSize.y - (float)fabs(local.y), halfSize.z - (float)fabs(local.z));
		int axis2 = (axis1 + 1) % 3;
		int axis3 = (axis2 + 1) % 3;
		normal[axis1] = local[axis1] > 0.0f ? 1.0f : -1.0f;
		normal[axis2] = 0.0f;
		normal[axis3] = 0.0f;
		position[axis1] = normal[axis1] * halfSize[axis1];
		position[axis2] = local[axis2];
		position[axis3] = local[axis3];
		float inside = halfSize[axis1] - fabsf(local[axis1]);
		depth = inside + radius;
		break;
	}
	}
	if (IsOffset)
		position.Add(Offset);
	return true;
}


// 0x005AC320
bool phBoundBox::TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
	float &depth, bool isSweep) const
{
	Vector3 end, point, moved, size, unit, last, halfSize, local, start, direction, vertex, edge;
	halfSize.Set(Max);
	local.Set(center);
	if (IsOffset) {
		halfSize.Subtract(Offset);
		local.Subtract(Offset);
	}
	// Where the line goes through the planes of the faces.
	float times[6];
	int faces[6];
	int count = 0;
	float inverse, time, t;
	if (axis.x != 0.0f) {
		inverse = 1.0f / axis.x;
		time = (halfSize.x - local.x) * inverse;
		if (time >= 0.0f && time <= 1.0f) {
			times[count] = time;
			faces[count] = 0;
			count++;
		}
		t = (-halfSize.x - local.x) * inverse;
		if (t >= 0.0f && t <= 1.0f) {
			times[count] = t;
			faces[count] = 1;
			count++;
		}
	}
	if (axis.y != 0.0f) {
		inverse = 1.0f / axis.y;
		time = (halfSize.y - local.y) * inverse;
		if (time >= 0.0f && time <= 1.0f) {
			times[count] = time;
			faces[count] = 2;
			count++;
		}
		t = (-halfSize.y - local.y) * inverse;
		if (t >= 0.0f && t <= 1.0f) {
			times[count] = t;
			faces[count] = 3;
			count++;
		}
	}
	if (axis.z != 0.0f) {
		inverse = 1.0f / axis.z;
		time = (halfSize.z - local.z) * inverse;
		if (time >= 0.0f && time <= 1.0f) {
			times[count] = time;
			faces[count] = 4;
			count++;
		}
		t = (-halfSize.z - local.z) * inverse;
		if (t >= 0.0f && t <= 1.0f) {
			times[count] = t;
			faces[count] = 5;
			count++;
		}
	}
	start.Set(local);
	direction.Set(axis);
	end.Add(local, direction);
	int type = 0;
	int index = 0;
	switch (count) {
	default: {
		// How far each of the points is outside of the sides of its face, negative if it is on the face.
		float distances[6];
		float firstTime = 2.0f;
		int i;
		for (i = 0; i < count; i++) {
			int axis1 = (faces[i] / 2 + 1) % 3;
			time = times[i];
			point.x = fabsf(local.x + axis.x * time);
			point.y = fabsf(local.y + axis.y * time);
			point.z = fabsf(local.z + axis.z * time);
			int axis2 = (axis1 + 1) % 3;
			if (point[axis1] <= halfSize[axis1]) {
				if (point[axis2] > halfSize[axis2]) {
					distances[i] = point[axis2] - halfSize[axis2];
				} else {
					distances[i] = point[axis1] - halfSize[axis1];
					float distance = point[axis2] - halfSize[axis2];
					if (fabsf(distance) < fabsf(distances[i]))
						distances[i] = distance;
				}
			} else {
				if (point[axis2] > halfSize[axis2]) {
					float distance1 = point[axis1] - halfSize[axis1];
					float distance2 = point[axis2] - halfSize[axis2];
					distances[i] = sqrtf(distance1 * distance1 + distance2 * distance2);
				} else {
					distances[i] = point[axis1] - halfSize[axis1];
				}
			}
			if (isSweep && distances[i] < radius && firstTime > times[i])
				firstTime = times[i];
		}
		int best = -1;
		for (i = 0; i < count; i++) {
			if (isSweep) {
				if ((best == -1 && firstTime >= times[i])
					|| (distances[i] < distances[best] && distances[i] > radius && firstTime > times[i]
						&& (distances[best] > radius || times[i] < times[best]))
					|| (times[i] < times[best] && distances[best] < radius))
					best = i;
			} else if (best == -1 || distances[i] < distances[best]) {
				best = i;
			}
		}
		// The piece of the line between the next points on both sides.
		t = 0.0f;
		float endTime = 1.0f;
		for (i = 0; i < count; i++) {
			if (i != best) {
				if (times[i] < times[best] && times[i] > t)
					t = times[i];
				else if (times[i] > times[best] && endTime > times[i])
					endTime = times[i];
			}
		}
		start.AddScaled(local, axis, t);
		end.AddScaled(local, axis, endTime);
		direction.Subtract(end, start);
		t = (times[best] - t) / (endTime - t);
		ClipToFace(t, faces[best], halfSize, radius, start, end, direction, &type, &index,
			isSweep);
		break;
	}
	case 1:
		ClipToFace(times[0], faces[0], halfSize, radius, start, end, direction, &type, &index, isSweep);
		break;
	case 0:
		position.AddScaled(local, axis, 0.5f);
		FindNearestPart(halfSize, position, &type, &index);
		break;
	}
	switch (type) {
	case 2: {
		int axis1 = index / 2;
		if (isSweep && fabsf(start[axis1]) < radius + halfSize[axis1])
			return false;
		position.Set(local);
		if (fabsf(start[axis1]) > fabsf(end[axis1]))
			position.Add(axis);
		normal.Set(FaceNormals[index]);
		position.SubtractScaled(normal, radius);
		if (HasSameSign(normal[axis1], position[axis1]))
			depth = halfSize[axis1] - fabsf(position[axis1]);
		else
			depth = halfSize[axis1] + fabsf(position[axis1]);
		if (depth < 0.0f)
			return false;
		if (isSweep) {
			depth /= fabsf((&axis.x)[axis1]);
			position.SubtractScaled(axis, depth);
			if (fabsf(start[axis1]) < fabsf(position[axis1]))
				return false;
			moved.Subtract(position, local);
			if (((moved.x * axis.x + moved.y * axis.y) + moved.z * axis.z) < 0.0f)
				return false;
			depth *= length;
		} else {
			position.AddScaled(normal, depth);
		}
		break;
	}
	case 1: {
		vertex.Set(UnitVertices[Edges[index].Vertex1]);
		size.Scale(halfSize, 2.0f);
		vertex.Multiply(size);
		edge.Set(UnitVertices[Edges[index].Vertex2]);
		edge.Multiply(size);
		edge.Subtract(vertex);
		if (isSweep) {
			if (!phCollisionPrim::SweptSphereToEdge(start, direction, end, vertex, edge, radius, direction.Mag(), EdgeNormals[index],
				0.70710678f, depth, position, normal))
				return false;
			moved.Subtract(end, local);
			depth = length - sqrtf((moved.x * moved.x + moved.y * moved.y) + moved.z * moved.z) + depth;
		} else {
			float t2;
			FindTValuesSegToSeg(start, direction, vertex, edge, &t, &t2);
			position.AddScaled(start, direction, t);
			normal.AddScaled(vertex, edge, t2);
			normal.Negate();
			normal.Add(position);
			float distance2 = normal.Mag2();
			depth = distance2;
			bool isInside;
			if (distance2 > 1e-12f) {
				if (!(position.x > halfSize.x || -halfSize.x > position.x || position.y > halfSize.y || -halfSize.y > position.y
					|| position.z > halfSize.z || -halfSize.z > position.z)) {
					isInside = true;
					normal.Negate();
				} else {
					isInside = false;
					if (distance2 > radius * radius)
						return false;
				}
				depth = sqrtf(depth);
				normal.InvScale(depth);
			} else {
				isInside = false;
				normal.Cross(axis, edge);
				normal.Normalize();
				if (normal.Dot(position) < 0.0f)
					normal.Negate();
			}
			if (!isInside)
				position.SubtractScaled(normal, depth);
			else
				position.AddScaled(normal, depth);
			if (position.x > halfSize.x || -halfSize.x > position.x || position.y > halfSize.y || -halfSize.y > position.y
				|| position.z > halfSize.z || -halfSize.z > position.z)
				depth = radius - depth;
			else
				depth = radius + depth;
		}
		break;
	}
	case 0: {
		vertex.Set(UnitVertices[index]);
		if (isSweep && vertex.Dot(axis) > 0.0f)
			return false;
		vertex.Multiply(halfSize);
		vertex.Scale(2.0f);
		if (isSweep) {
			unit.Scale(direction, direction.InvMag());
			last.Add(local, axis);
			if (!phCollisionPrim::SweptSphereToPoint(start, unit, last, radius * radius, vertex, depth, position, normal))
				return false;
		} else {
			time = FindTValueSegToPoint(start, direction, vertex);
			position.AddScaled(start, direction, time);
			normal.Subtract(position, vertex);
			float distance2 = normal.Length2();
			depth = distance2;
			if (radius * radius < distance2)
				return false;
			if (distance2 > 0.0f) {
				depth = sqrtf(distance2);
				normal.InvScale(depth);
				if (position.x > halfSize.x || -halfSize.x > position.x || position.y > halfSize.y || -halfSize.y > position.y
					|| position.z > halfSize.z || -halfSize.z > position.z)
					depth = radius - depth;
				else
					depth = radius + depth;
			} else {
				depth = radius;
				normal.Scale(VertexNormals[index], 0.57735026919f);
			}
			position.SubtractScaled(normal, radius - depth);
		}
		break;
	}
	default:
		return false;
	}
	if (IsOffset)
		position.Add(Offset);
	return true;
}

// 0x005AD5A0
bool phBoundBox::TestSegmentSlave(const phSegment *segment, phIntersection *intersection, int *side, float maxDistance) const
{
	const Vector3 &start = segment->StartPos;
	const Vector3 &end = segment->EndPos;
	Vector3 dir, normal1, normal2;
	float t1, t2;
	int side1, side2;
	dir.Set(end.x - start.x, end.y - start.y, end.z - start.z);
	if (!SegmentToAlignedBoxIntersections(start, dir, Min, Max, &t1, &t2, &normal1, &normal2, &side1, &side2))
		return false;
	if (t1 > maxDistance)
		return false;
	if (intersection && side) {
		Vector3 v;
		v.Subtract(end, BoxVertices[QuadVertices[side1][0]]);
		intersection->Depth = -v.Dot(FaceNormals[side1]);
		intersection->Normal.Set(FaceNormals[side1]);
		intersection->Position.Lerp(t1, start, end);
		intersection->IsFront = true;
		intersection->Distance = t1;
		*side = side1;
	}
	return true;
}

// 0x005AD6E0
phBoundBox::phBoundBox()
{
	Type = BOX;
	Edges = EdgeVertices;
	NumEdges = 12;
	NumPolygons = 6;
	NumVertices = 8;
	Vertices = BoxVertices;
	Polygons = BoxPolygons;
	NumMaterials = 1;
	phMaterialMgr::GetInstance();
	Material = phMaterialMgr::Default;
	Size.Set(1.0f);
	memcpy((void *)BoxVertices, UnitVertices, sizeof(BoxVertices));
	for (int i = 0; i < 6; i++) {
		BoxPolygons[i].InitQuad(QuadVertices[i][0], QuadVertices[i][1], QuadVertices[i][2], QuadVertices[i][3], BoxVertices);
		for (int j = 0; j < 4; j++)
			BoxPolygons[i].Edges[j] = FaceEdges[i][j];
		BoxPolygons[i].Material = 0;
	}
	Offset.Zero();
	CalculateExtents();
}

// 0x005AD8E0
bool phBoundBox::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	Vector3 v;
	tokenizer.MatchToken("size:");
	tokenizer.GetVector(v);
	SetSize(v);
	if (tokenizer.CheckToken("centroid:")) {
		tokenizer.GetVector(v);
		SetOffset(v);
	}
	if (tokenizer.CheckToken("cg:")) {
		tokenizer.GetVector(v);
		SetCentroid(v);
	} else if (IsOffset) {
		SetCentroid(Offset);
	}
	if (tokenizer.CheckToken("materials:")) {
		if (tokenizer.GetInt() == 1)
			Material = phMaterialMgr::GetInstance()->Load(tokenizer);
	}
	CalculateExtents();
	return true;
}

// 0x005AD9D0
bool phBoundBox::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	Vector3 v;
	tokenizer.GetVector(v);
	SetSize(v);
	tokenizer.GetVector(v);
	SetOffset(v);
	tokenizer.GetVector(v);
	SetCentroid(v);
	if (tokenizer.GetInt() == 1)
		Material = phMaterialMgr::GetInstance()->Load(tokenizer.GetStream());
	CalculateExtents();
	return true;
}


// 0x005ADA70
bool phBoundBox::TestImpactBox(phImpact *impact)
{
	if (phImpact::MaxContacts - impact->NumContacts < 8) {
		Warningf("phBoundBox::FindImpactsToBox() exceeded MAX_NUM_IMPACTS\n");
		return false;
	}
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	const phBound *boundB = impact->BoundB;
	const Matrix34 &lastA = impact->LastMatrixA;
	const Matrix34 &lastB = impact->LastMatrixB;
	Vector3 offset;
	offset.Set(matrixB.d);
	offset.Subtract(matrixA.d);
	AxisCosine[0][0] = matrixA.a.Dot(matrixB.a);
	AxisCosine[0][1] = matrixA.a.Dot(matrixB.b);
	AxisCosine[0][2] = matrixA.a.Dot(matrixB.c);
	AxisCosine[1][0] = matrixA.b.Dot(matrixB.a);
	AxisCosine[1][1] = matrixB.b.Dot(matrixA.b);
	AxisCosine[1][2] = matrixA.b.Dot(matrixB.c);
	AxisCosine[2][0] = matrixA.c.Dot(matrixB.a);
	AxisCosine[2][1] = matrixA.c.Dot(matrixB.b);
	AxisCosine[2][2] = matrixA.c.Dot(matrixB.c);
	memset(EdgePairs, 0, sizeof(EdgePairs));
	MaxTime = datTimeManager::GetSeconds() * 1.5f;

	// The center of this box from the other one, now and before the last step.
	Vector3 lastCenter, center, temp, world;
	Vector3 directionA, directionB, normal, positionA, startA, endA;
	center.Negate(offset);
	lastCenter.Set(lastA.d);
	lastCenter.Subtract(lastB.d);
	if (IsOffset) {
		Transform3x3InOrder<231, 123, 123>(world, Offset, matrixA);
		center.Add(world);
		Transform3x3InOrder<231, 123, 123>(world, Offset, lastA);
		lastCenter.Add(world);
	}
	UnTransform3x3InOrder<231, 231, 231>(temp, center, matrixB);
	center.Set(temp);
	lastB.UnTransform3x3(lastCenter, temp);
	lastCenter.Set(temp);
	if (boundB->IsOffset) {
		center.Subtract(boundB->Offset);
		lastCenter.Subtract(boundB->Offset);
	}
	Vector3 halfSizeA(Max);
	if (IsOffset)
		halfSizeA.Subtract(Offset);
	Vector3 halfSizeB(boundB->Max);
	if (boundB->IsOffset)
		halfSizeB.Subtract(boundB->Offset);
	SetOtherBox(halfSizeA, center, true);

	int numFree = 0;
	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			int *used = &AxisUsed[i][j];
			GetAxisSign(AxisCosine[i][j], used, &AxisSign[i][j]);
			if (*used == 0)
				numFree++;
		}
	}
	if (numFree == 2) {
		UseBestAxis();
	} else if (numFree == 3) {
		UseBestAxis();
		UseBestAxis();
	} else if (numFree == 4) {
		if (!HasFreeAxes()) {
			UseBestAxis();
			UseBestAxis();
			UseBestAxis();
		}
	} else if (numFree == 5) {
		UseBestFreeAxis();
	}

	NumBoxImpacts = 0;
	temp.Zero();
	if (boundB->IsOffset)
		temp.Set(boundB->Offset);
	FindBoxVertexImpacts(halfSizeB, lastCenter, temp, impact, true, matrixA, lastA, matrixB, lastB,
		impact->Tolerance);
	if (NumBoxImpacts == -1) {
		impact->NumContacts = impact->NumOldContacts;
		return false;
	}
	// The same for the other box, seen from this one.
	Transform3x3InOrder<132, 231, 231>(temp, center, matrixB);
	UnTransform3x3InOrder<123, 231, 231>(center, temp, matrixA);
	Transform3x3InOrder<123, 231, 231>(temp, lastCenter, lastB);
	lastA.UnTransform3x3(temp, lastCenter);
	center.Negate();
	lastCenter.Negate();
	SetOtherBox(halfSizeB, center, false);
	temp.Zero();
	if (IsOffset)
		temp.Set(Offset);
	FindBoxVertexImpacts(halfSizeA, lastCenter, temp, impact, false, matrixB, lastB, matrixA, lastA,
		impact->Tolerance);
	if (NumBoxImpacts == -1) {
		impact->NumContacts = impact->NumOldContacts;
		return false;
	}

	Vector3 otherNormals[6];
	otherNormals[0].Set(OtherAxes[0]);
	otherNormals[1].Negate(OtherAxes[0]);
	otherNormals[2].Set(OtherAxes[1]);
	otherNormals[3].Negate(OtherAxes[1]);
	otherNormals[4].Set(OtherAxes[2]);
	otherNormals[5].Negate(OtherAxes[2]);
	for (int edgeA = 0; edgeA < 12; edgeA++) {
		for (int edgeB = 0; edgeB < 12; edgeB++) {
			if (EdgePairs[edgeA][edgeB] != 3)
				continue;
			temp.Set(Max);
			if (IsOffset)
				temp.Subtract(Offset);
			int vertexA1 = EdgeVertices[edgeA].Vertex1;
			int vertexA2 = EdgeVertices[edgeA].Vertex2;
			directionA.Subtract(VertexNormals[vertexA2], VertexNormals[vertexA1]);
			directionA.Multiply(temp);
			int faceB1 = EdgeFaces[edgeB][0];
			int faceB2 = EdgeFaces[edgeB][1];
			if (HasSameSign(directionA.Dot(otherNormals[faceB1]), directionA.Dot(otherNormals[faceB2])))
				continue;
			const Vector3 &normalA1 = FaceNormals[EdgeFaces[edgeA][0]];
			const Vector3 &normalA2 = FaceNormals[EdgeFaces[edgeA][1]];
			int vertexB1 = EdgeVertices[edgeB].Vertex1;
			int vertexB2 = EdgeVertices[edgeB].Vertex2;
			directionB.Subtract(OtherVertices[vertexB2], OtherVertices[vertexB1]);
			if (HasSameSign(Dot132(directionB, normalA1), directionB.Dot(normalA2)))
				continue;
			positionA.Add(normalA2, normalA1);
			temp.Add(otherNormals[faceB2], otherNormals[faceB1]);
			if (positionA.Dot(temp) >= 0.0f)
				continue;
			temp.Set(Max);
			if (IsOffset)
				temp.Subtract(Offset);
			startA.Multiply(temp, VertexNormals[vertexA1]);
			endA.Multiply(temp, VertexNormals[vertexA2]);
			float depth;
			bool isHit;
			FUN_005bd9d0(startA, endA, directionA, OtherVertices[vertexB1], OtherVertices[vertexB2], directionB, normal, positionA, temp, &depth, &isHit);
			if (!isHit)
				continue;
			if (normal.Dot(otherNormals[faceB1]) > 0.0f) {
				if (normal.Dot(otherNormals[faceB2]) > 0.0f) {
					impact->NumContacts = impact->NumOldContacts;
					return false;
				}
				continue;
			}
			if (normal.Dot(otherNormals[faceB2]) > 0.0f)
				continue;
			if (normal.Dot(center) <= 0.0f)
				continue;
			temp.AddScaled(normal, depth * 0.5f);
			if (IsOffset)
				temp.Add(Offset);
			TransformInOrder<231, 123, 123>(positionA, temp, matrixA);
			normal.Negate();
			Transform3x3InOrder<231, 123, 123>(world, normal, matrixA);
			if (IsBetterImpact(positionA, world, depth, matrixA, lastA, matrixB, lastB, impact->Tolerance)) {
				impact->NumContacts = impact->NumOldContacts;
				impact->AddContact(positionA, positionA, world, depth, phImpactContact::EDGE_EDGE, edgeA, edgeB);
				NumBoxImpacts = 1;
			}
		}
	}
	int last = impact->NumContacts;
	for (int i = impact->NumOldContacts; i < last; i++) {
		phImpactContact &contact = impact->Contacts[i];
		Vector3 half;
		half.Scale(contact.Normal, contact.Depth * 0.5f);
		contact.PositionA.Subtract(half);
		contact.PositionB.Add(half);
	}
	return impact->NumContacts > impact->NumOldContacts;
}

// 0x005AEB30
bool phBoundBox::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	phIntersection temp;
	if (!intersection || segment->Flag == 2) {
		if (TestSegmentSlave(segment, &temp, &temp.Index, maxDistance))
			return true;
	} else {
		if (TestSegmentSlave(segment, intersection, &intersection->Index, maxDistance))
			return true;
	}
	return false;
}
