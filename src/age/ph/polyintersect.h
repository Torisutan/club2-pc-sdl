#ifndef PH_POLYINTERSECT_H
#define PH_POLYINTERSECT_H

#include "vector/vector2.h"

// A corner of the overlap of two polygons. All names in this file are ours.
struct phPolyIntersection {
	enum { CROSSING, VERTEXA, VERTEXB };

	int Type;                            // +0x00
	int IndexA;                          // +0x04
	int IndexB;                          // +0x08
	float TA;                            // +0x0C, where on the edge of A
	float TB;                            // +0x10, where on the edge of B
};

// Two convex polygons of up to four points. Returns the number of corners. A type below 0 is a single result for polygons apart.
int phIntersectPolygons(int numA, const Vector2 *pointsA, int numB, const Vector2 *pointsB, phPolyIntersection *results);

#endif
