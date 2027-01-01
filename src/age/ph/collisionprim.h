#ifndef PH_COLLISIONPRIM_H
#define PH_COLLISIONPRIM_H

#include "vector/vector3.h"

class Matrix34;
class phBoundPolygonal;
class phSegment;

// Tests with simple shapes. The class, SegmentSphereTest and SphereToPolygonal are in OpenMM2, code/midtown2/ph/phcollisionprim.h
// (GPL-3.0), the last with other arguments. The other names are ours.
class phCollisionPrim {
public:
	// Whether a sphere that moves along an axis (of length 1) hits a point, coming from the side of the normal.
	static bool SweptSpherePointTest(const Vector3 &center, const Vector3 &axis, float radius2, const Vector3 &point, const Vector3 &normal);
	// How far a sphere that has moved to end has to go back until it only touches a point, if that is more than depth.
	static bool SweptSphereToPoint(const Vector3 &center, const Vector3 &axis, const Vector3 &end, float radius2, const Vector3 &point,
		float &depth, Vector3 &position, Vector3 &normal);
	// The same for an edge or its ends. 0x005BCAE0.
	static bool SweptSphereToEdge(const Vector3 &center, const Vector3 &axis, const Vector3 &end, const Vector3 &start, const Vector3 &edge,
		float radius, float length, const Vector3 &polygonNormal, float minCosine, float &depth, Vector3 &position, Vector3 &normal);
	// Whether a segment comes within a radius of a point. The first and the last take the square of the radius, the last is for the origin.
	static bool SegmentSphereTest(const Vector3 &center, float radius2, const Vector3 &start, const Vector3 &end);	// 0x005BC510
	static bool SegmentSphereTest(const Vector3 &center, float radius, const phSegment &segment);	// 0x005BC630
	static bool SegmentSphereTest(float radius2, const Vector3 &start, const Vector3 &end);	// 0x005BC730
	static bool SphereToPolygonal(const Vector3 &center, float radius, const phBoundPolygonal *bound, Vector3 &position, Vector3 &normal,
		float &depth);                                       // 0x005BC840
	static bool HotdogToPolygonal(const Vector3 &center, const Vector3 &axis, float radius, float length, const phBoundPolygonal *bound,
		Vector3 &position, Vector3 &normal, float &depth, bool isSweep);	// 0x005BCED0
};

#endif
