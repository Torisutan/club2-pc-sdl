// The file name is ours, and so is Convert.
#ifndef VECTOR_CONVERT_H
#define VECTOR_CONVERT_H

#include "vector/matrix34.h"
#include "vector/matrix44.h"

// The exe has a copy that is not inlined at 0x005DE260.
inline Matrix44 &Convert(Matrix44 &out, const Matrix34 &m)
{
	out.a.x = m.a.x;
	out.a.y = m.a.y;
	out.a.z = m.a.z;
	out.a.w = 0.0f;
	out.b.x = m.b.x;
	out.b.y = m.b.y;
	out.b.z = m.b.z;
	out.b.w = 0.0f;
	out.c.x = m.c.x;
	out.c.y = m.c.y;
	out.c.z = m.c.z;
	out.c.w = 0.0f;
	out.d.x = m.d.x;
	out.d.y = m.d.y;
	out.d.z = m.d.z;
	out.d.w = 1.0f;
	return out;
}

#endif
