#ifndef PH_PHMATH_H
#define PH_PHMATH_H

#include "vector/matrix34.h"

// Mathematics for the physics library. The file name and the names of the arguments are ours.

// The rotation is an axis whose length is the angle.
Matrix34 MatrixFromRotation(const Vector3 &position, const Vector3 &rotation);
// The frame of the segment between two points: d is the middle and b the direction, which is also returned with its length.
void MatrixFromSegment(const Vector3 &start, const Vector3 &end, Matrix34 &matrix, Vector3 &direction, float *length);
// Whether the angles of a triangle at its first two corners are not above 90 degrees.
bool IsBaseAcute(const Vector3 *vertices);
// The cube root.
Unrounded CubeRoot(float x);
// As atan2f.
Unrounded ArcTangent(float y, float x);
// Of x * x + b * x + c = 0. Returns how many there are.
int SolveQuadratic(float b, float c, float *first, float *second, float tolerance);
// Of x * x * x + b * x * x + c * x + d = 0. Returns how many there are.
int SolveCubic(float b, float c, float d, float *first, float *second, float *third, float tolerance);
// The indices of the values, the highest first.
void SortIndices(const float *values, int *order, int count);
// Of a1 * x + b1 * y + c1 = 0 and a2 * x + b2 * y + c2 = 0. Returns whether there is a solution.
bool SolveTwoEquations(float a1, float b1, float c1, float a2, float b2, float c2, float *x, float *y);

#endif
