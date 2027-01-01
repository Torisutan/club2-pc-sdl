// The code of Vector3::Dist2 has the same result, but not the same instructions. The names are ours.
#ifndef MCAI_DISTANCE_H
#define MCAI_DISTANCE_H

#include "vector/vector3.h"

inline float Dist2(const Vector3 &a, const Vector3 &b)
{
	float dx = a.x - b.x;
	float dy = a.y - b.y;
	float dz = a.z - b.z;
	return dx * dx + dy * dy + dz * dz;
}

#endif
