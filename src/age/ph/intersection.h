#ifndef PH_INTERSECTION_H
#define PH_INTERSECTION_H

#include "vector/matrix34.h"

class phBound;
class phInst;
class phPolygon;

// The file name is ours. phSegment is in OpenMM2, code/midtown2/ph/phsegment.h (GPL-3.0), with the same layout.
class phSegment {
public:
	void Set(const Vector3 &start, const Vector3 &end) { StartPos.Set(start); EndPos.Set(end); Flag = 0; }
	void Set(const Vector3 &start, const Vector3 &end, int flag) { StartPos.Set(start); EndPos.Set(end); Flag = flag; }	// not inlined at 0x0046E9B0
	// Our name. Both ends in the space of the matrix, without the flag. phBoundComposite::FindIntersections (0x005A77F0) shows that there is
	// such a method: only through it do the sums have the order of the exe.
	void UnTransform(const Matrix34 &m, phSegment &local) const
	{
		m.UnTransform(StartPos, local.StartPos);
		m.UnTransform(EndPos, local.EndPos);
	}

	int Flag;
	Vector3 StartPos;
	Vector3 EndPos;
};

// The class name is from OpenMM2, the layout is not the one there. The members are named after what vehWheel does with them.
class phIntersection {
public:
	void Set(const Vector3 &position, const Vector3 &normal, float distance, float depth, int index, bool isFront, unsigned short part);
	void Transform(const Matrix34 &matrix);

	phInst *Inst;
	Vector3 Position;
	Vector3 Normal;
	float Distance; // 0 at the start of the segment, 1 at its end
	float Depth; // of the end of the segment under the surface
	int Index; // of the polygon
	bool IsFront; // hit from the front
	unsigned short Part;
};

// An edge or corner of one polygonal bound that goes through a polygon of another. The class in OpenMM2 has all this in phIntersection.
// Our names.
class phEdgeIntersection : public phIntersection {
public:
	int Edge;                            // +0x2C, of the bound, -1 for a corner
	int Vertex1;                         // +0x30, -1 for a corner
	int Vertex2;                         // +0x34
	Vector3 StartPos;                    // +0x38
	Vector3 EndPos;                      // +0x44
	Vector3 EdgeNormal;                  // +0x50
	const phPolygon *Polygon;            // +0x5C
	const phBound *EdgeBound;            // +0x60
	const phBound *PolygonBound;         // +0x64
	float Unknown68;
	int Unknown6C;
	float Unknown70;
	Vector3 Unknown74;
	Vector3 Unknown80;
	float Unknown8C;
	bool IsVertex : 1;                   // +0x90
	bool IsInterior : 1;                 // an edge between two polygons that were hit
	bool Unknown90_2 : 1;
	bool Unknown90_3 : 1;
	bool NeedsH : 1;                     // the name of the methods that clear it
	bool Unknown90_5 : 1;
	bool Unknown90_6 : 1;
	bool Unknown90_7 : 1;
	bool Unknown91_0 : 1;
};

// Shared by the tests of polygonal bounds. Our names.
enum { MaxIntersections = 64 };
extern phEdgeIntersection IntersectionsA[MaxIntersections];	// 0x006CBCC8, the edges of A against the polygons of B
extern phEdgeIntersection IntersectionsB[MaxIntersections];	// 0x006C97C8

// Segments that are tested together: they all lie in one sphere. The names are ours.
class phSegmentGroup {
public:
	phSegmentGroup(int count, const phSegment *const *segments, const Vector3 &boundCenter, const Matrix34 *boundMatrix, const Vector3 &center,
		float radius, const Matrix34 &matrix, phIntersection *const *intersections, unsigned short *hits);

	int Count;                           // +0x00
	const phSegment *const *Segments;    // +0x04
	Vector3 BoundCenter;                 // +0x08, of the bound that is tested, in the world
	Vector3 Center;                      // +0x14
	Matrix34 Matrix;                     // +0x20
	float Radius;                        // +0x50
	const Matrix34 *BoundMatrix;         // +0x54
	phIntersection *const *Intersections;	// +0x58
	int NumHits;                         // +0x5C
	unsigned short *Hits;                // +0x60, the indices of the segments that hit this bound
};

#endif
