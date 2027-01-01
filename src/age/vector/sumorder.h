#ifndef VECTOR_SUMORDER_H
#define VECTOR_SUMORDER_H

#include "vector/matrix34.h"

// Dot products and matrix products with the sums in the order of the retail program, where the plain functions come out
// differently and the last bit with them. The digits are the components in the order they are added (231: y, z, then x);
// without a letter they hold for all components of the result.

static inline float Dot123(const Vector3 &a, const Vector3 &b) { return (a.x * b.x + a.y * b.y) + a.z * b.z; }
static inline float Dot132(const Vector3 &a, const Vector3 &b) { return (a.x * b.x + a.z * b.z) + a.y * b.y; }
static inline float Dot231(const Vector3 &a, const Vector3 &b) { return (a.y * b.y + a.z * b.z) + a.x * b.x; }

static inline void Transform231(Vector3 &out, const Vector3 &v, const Matrix34 &m)
{
	out.x = (v.y * m.b.x + v.z * m.c.x) + v.x * m.a.x;
	out.y = (v.y * m.b.y + v.z * m.c.y) + v.x * m.a.y;
	out.z = (v.y * m.b.z + v.z * m.c.z) + v.x * m.a.z;
}

static inline void Transform231(Vector3 &v, const Matrix34 &m)
{
	float x = (v.y * m.b.x + v.z * m.c.x) + v.x * m.a.x;
	float y = (v.y * m.b.y + v.z * m.c.y) + v.x * m.a.y;
	v.z = (v.y * m.b.z + v.z * m.c.z) + v.x * m.a.z;
	v.x = x;
	v.y = y;
}

static inline void Transform132(Vector3 &out, const Vector3 &v, const Matrix34 &m)
{
	out.x = (v.x * m.a.x + v.z * m.c.x) + v.y * m.b.x;
	out.y = (v.x * m.a.y + v.z * m.c.y) + v.y * m.b.y;
	out.z = (v.x * m.a.z + v.z * m.c.z) + v.y * m.b.z;
}

static inline void TransformX231YZ123(Vector3 &out, const Vector3 &v, const Matrix34 &m)
{
	out.x = (v.y * m.b.x + v.z * m.c.x) + v.x * m.a.x;
	out.y = (v.x * m.a.y + v.y * m.b.y) + v.z * m.c.y;
	out.z = (v.x * m.a.z + v.y * m.b.z) + v.z * m.c.z;
}

static inline void TransformX231YZ132(Vector3 &out, const Vector3 &v, const Matrix34 &m)
{
	out.x = (v.y * m.b.x + v.z * m.c.x) + v.x * m.a.x;
	out.y = (v.x * m.a.y + v.z * m.c.y) + v.y * m.b.y;
	out.z = (v.x * m.a.z + v.z * m.c.z) + v.y * m.b.z;
}

static inline void UnTransform231(Vector3 &out, const Vector3 &v, const Matrix34 &m)
{
	out.x = Dot231(v, m.a);
	out.y = Dot231(v, m.b);
	out.z = Dot231(v, m.c);
}

static inline void UnTransformX123YZ231(Vector3 &out, const Vector3 &v, const Matrix34 &m)
{
	out.x = Dot123(v, m.a);
	out.y = Dot231(v, m.b);
	out.z = Dot231(v, m.c);
}

#endif
