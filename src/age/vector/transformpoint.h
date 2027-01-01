// The product of a vector with a matrix as functions, with the result as the first parameter. mcBanger::Init (0x004762B0) and
// vehSim::UpdateInstMatrix (0x005750D0) use this form: the methods of Vector3 and Matrix34 give the terms another order there.
// With a translation and without one. The file name and the names are ours.
#ifndef VECTOR_TRANSFORMPOINT_H
#define VECTOR_TRANSFORMPOINT_H

#include "vector/matrix34.h"

inline void TransformPoint(Vector3 &out, const Vector3 &in, const Matrix34 &m)
{
	out.x = in.x * m.a.x + in.y * m.b.x + in.z * m.c.x + m.d.x;
	out.y = in.x * m.a.y + in.y * m.b.y + in.z * m.c.y + m.d.y;
	out.z = in.x * m.a.z + in.y * m.b.z + in.z * m.c.z + m.d.z;
}

inline void TransformVector(Vector3 &out, const Vector3 &in, const Matrix34 &m)
{
	out.x = in.x * m.a.x + in.y * m.b.x + in.z * m.c.x;
	out.y = in.x * m.a.y + in.y * m.b.y + in.z * m.c.y;
	out.z = in.x * m.a.z + in.y * m.b.z + in.z * m.c.z;
}

#endif
