// The file name is ours. DrawWireSphere is in the Midtown Madness 2 linker map, the other names are ours.
#ifndef GFX_WIRESPHERE_H
#define GFX_WIRESPHERE_H

class Matrix34;
class Vector3;

// Lines round an ellipsoid, for debugging. segments: how many lines a circle has. bothWays: circles round two axes, not only one.
void DrawWireEllipsoid(const Vector3 &radius, const Matrix34 &matrix, int segments, bool bothWays);
void DrawWireSphere(float radius, const Matrix34 &matrix, int segments, bool bothWays);
void DrawWireSphere(float radius, const Vector3 &center, int segments, bool bothWays);

#endif
