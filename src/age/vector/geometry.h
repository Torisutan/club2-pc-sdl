#ifndef VECTOR_GEOMETRY_H
#define VECTOR_GEOMETRY_H

#include "vector/vector3.h"

// The first three results may be 0. Name: OpenMM2, data/symbols.json, for an older function that has only the sphere. 0x0060D540.
void ComputeBoundSphere(int count, const Vector3 *points, int stride, Vector3 *min, Vector3 *max, Vector3 *center, float *radius);
bool IsPointBehindPlane(const Vector3 &point, const Vector3 &planePoint, const Vector3 &normal, float tolerance);
int FindClosestPointSegToOrigin(const Vector3 &start, const Vector3 &dir, Vector3 *closest, float *t);
float DistanceParallelLineToLine(const Vector3 &a, const Vector3 &b, const Vector3 &dir, Vector3 *normal);
float DistanceLineToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point);
float FindTValueSegToOrigin(const Vector3 &start, const Vector3 &dir);
float FindTValueLineToOrigin(const Vector3 &start, const Vector3 &dir);
int SegmentToTriangleIntersection(const Vector3 &start, const Vector3 &dir, const Vector3 &end, const Vector3 &normal,
	const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, float *startDist, float *endDist, float *t);
int SegmentToPolygonIntersection(const Vector3 &start, const Vector3 &dir, const Vector3 &end, const Vector3 &normal,
	const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, const Vector3 *v3, float *startDist, float *endDist, float *t);
int SegmentToSphereIntersections(const Vector3 &start, const Vector3 &dir, float radius2, float *t1, float *t2);
bool TestSphereToBox(const Vector3 &center, float radius, const Vector3 &boxMin, const Vector3 &boxMax,
	const Matrix34 &box, float *dist2);
// A segment to a box along the axes. 0x006112B0.
int SegmentToAlignedBoxIntersections(const Vector3 &start, const Vector3 &dir, const Vector3 &boxMin, const Vector3 &boxMax,
	float *t1, float *t2, Vector3 *normal1, Vector3 *normal2, int *side1, int *side2);
// A segment to a box around the origin. 0x0060F800.
bool FindTValuesSegToBox(const Vector3 &start, const Vector3 &dir, const Vector3 &halfSize, float *t1, float *t2);
int AddIntersection(float t, float *t1, float *t2, int side, int *side1, int *side2, int count);
void ComputeRelativeMovement(const Matrix34 &m, const Matrix34 &from, const Matrix34 &to, const Vector3 &offset, Vector3 &out);
bool TestPolygonToBox(const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, const Vector3 *v3, const Vector3 &normal,
	const Vector3 &center, const Matrix34 &box, const Vector3 &halfSize);
bool TestSegmentToBox(const Vector3 &start, const Vector3 &end, const Vector3 &halfSize);
int MaxIndex(float a, float b);
int MaxIndex(float a, float b, float c);
int MaxIndex(float a, float b, float c, float d);
int MinIndex(float a, float b);
int MinIndex(float a, float b, float c);
int MinIndex(float a, float b, float c, float d);
bool IsPointInTriangleXZ(const Vector3 &point, const Vector3 &a, const Vector3 &b, const Vector3 &c);
bool TestSegmentToBoxXZ(const Vector3 &start, const Vector3 &end, const Vector3 &halfSize);
bool SegmentToSegment2D(float ax, float ay, float bx, float by, float *t,
	float cx, float cy, float dx, float dy, float *s, bool oneSided);
// A sphere against a polygon. Returns 0 for a corner, 1 for an edge, 2 for the inside, 3 if they do not touch. 0x0060DB90.
int FindImpactPolygonToSphere(const Vector3 &center, float radius, const Vector3 *vertices, int numVertices, const Vector3 &polygonNormal,
	Vector3 &position, Vector3 &polygonPosition, int *index, Vector3 &normal, float *depth);
int FindClosestPointSegToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point, Vector3 *closest, float *t);
float DistanceLineToLine(const Vector3 &a, const Vector3 &aDir, const Vector3 &b, const Vector3 &bDir, Vector3 *normal, float tolerance);
float Distance2SegToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point);
float FindTValueSegToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point);
float FindTValueLineToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point);
bool FindTValuesLineToLine(const Vector3 &a, const Vector3 &aDir, const Vector3 &b, const Vector3 &bDir, float *t1, float *t2);
// An edge that moves against another edge. 0x00610AA0.
bool FindImpactMovingEdgeToEdge(const Vector3 &a, const Vector3 &aMoved, const Vector3 &aDir, const Vector3 &b, const Vector3 &bEnd,
	const Vector3 &bDir, const Vector3 &move, Vector3 *aPoint, Vector3 *bPoint, float *dist);
bool FindTValuesLineToBoxFace(const Vector3 &start, const Vector3 &dir, const Vector3 &normal, const Vector3 &halfSize,
	float *t1, float *t2, int *side1, int *side2);
bool TestThickSegmentToBox(const Vector3 &start, const Vector3 &end, float radius, const Vector3 &boxMin, const Vector3 &boxMax);
float Distance2LineToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point);
bool FindTValuesSegToSeg(const Vector3 &a, const Vector3 &aDir, const Vector3 &b, const Vector3 &bDir, float *t1, float *t2);
// If a box on its way touches another box, from above. 0x00610240, a guess.
bool TestBoxToBoxXZ(const Vector3 &aPosition, const Vector3 &aDirection, float aLength, float aWidth, const Vector3 &bPosition,
	const Vector3 &bDirection, float bLength, float bWidth);
int FindImpactEdgeToShaft(const Vector3 &start, const Vector3 &end, const Vector3 &edge0, const Vector3 &edge1, float radius,
	int *type, Vector3 *normal, float *depth, Vector3 *point, float *t);

#endif
