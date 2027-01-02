#ifndef VECTOR_SUMORDER_H
#define VECTOR_SUMORDER_H

#include "vector/matrix34.h"

// Dot products and matrix products with the sums in the order of the retail program, where the plain functions come out
// differently and the last bit with them. The digits are the components in the order they are added (231: y, z, then x).

static inline float Dot123(const Vector3 &a, const Vector3 &b) { return (a.x * b.x + a.y * b.y) + a.z * b.z; }
static inline float Dot132(const Vector3 &a, const Vector3 &b) { return (a.x * b.x + a.z * b.z) + a.y * b.y; }
static inline float Dot231(const Vector3 &a, const Vector3 &b) { return (a.y * b.y + a.z * b.z) + a.x * b.x; }

template <int Order> inline float SumInOrder(float x, float y, float z);
template <> inline float SumInOrder<123>(float x, float y, float z) { return (x + y) + z; }
template <> inline float SumInOrder<132>(float x, float y, float z) { return (x + z) + y; }
template <> inline float SumInOrder<231>(float x, float y, float z) { return (y + z) + x; }

// One order for each component of the result, which may be the vector itself.
template <int X, int Y, int Z>
inline void Transform3x3InOrder(Vector3 &out, const Vector3 &v, const Matrix34 &m)
{
	float x = SumInOrder<X>(v.x * m.a.x, v.y * m.b.x, v.z * m.c.x);
	float y = SumInOrder<Y>(v.x * m.a.y, v.y * m.b.y, v.z * m.c.y);
	out.z = SumInOrder<Z>(v.x * m.a.z, v.y * m.b.z, v.z * m.c.z);
	out.x = x;
	out.y = y;
}

template <int X, int Y, int Z>
inline void TransformInOrder(Vector3 &out, const Vector3 &v, const Matrix34 &m)
{
	float x = SumInOrder<X>(v.x * m.a.x, v.y * m.b.x, v.z * m.c.x) + m.d.x;
	float y = SumInOrder<Y>(v.x * m.a.y, v.y * m.b.y, v.z * m.c.y) + m.d.y;
	out.z = SumInOrder<Z>(v.x * m.a.z, v.y * m.b.z, v.z * m.c.z) + m.d.z;
	out.x = x;
	out.y = y;
}

template <int X, int Y, int Z>
inline void UnTransformInOrder(Vector3 &out, const Vector3 &v, const Matrix34 &m)
{
	Vector3 u;
	u.Subtract(v, m.d);
	out.x = SumInOrder<X>(u.x * m.a.x, u.y * m.a.y, u.z * m.a.z);
	out.y = SumInOrder<Y>(u.x * m.b.x, u.y * m.b.y, u.z * m.b.z);
	out.z = SumInOrder<Z>(u.x * m.c.x, u.y * m.c.y, u.z * m.c.z);
}

template <int X, int Y, int Z>
inline void UnTransform3x3InOrder(Vector3 &out, const Vector3 &v, const Matrix34 &m)
{
	float x = SumInOrder<X>(v.x * m.a.x, v.y * m.a.y, v.z * m.a.z);
	float y = SumInOrder<Y>(v.x * m.b.x, v.y * m.b.y, v.z * m.b.z);
	out.z = SumInOrder<Z>(v.x * m.c.x, v.y * m.c.y, v.z * m.c.z);
	out.x = x;
	out.y = y;
}

#endif
