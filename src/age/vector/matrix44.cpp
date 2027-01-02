// Names from the Midtown Madness 2 linker map, which has the functions in the same order.
#include "matrix44.h"
#include "matrix34.h"
#include "vector/matrix44.h"
#include "vector/vector3.h"


const Matrix44 M44_IDENTITY(	// 0x006796F0
	1.0f, 0.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f, 0.0f,
	0.0f, 0.0f, 1.0f, 0.0f,
	0.0f, 0.0f, 0.0f, 1.0f);

inline void Swap(float &a, float &b)
{
	float t = b;
	b = a;
	a = t;
}

// 0x00609C20
void TransformVector4(Vector4 &out, const Vector4 &v, const Matrix44 &m)
{
	out.x = v.y * m.b.x + v.w * m.d.x + v.z * m.c.x + v.x * m.a.x;
	out.y = v.y * m.b.y + v.w * m.d.y + v.x * m.a.y + v.z * m.c.y;
	out.z = v.y * m.b.z + v.w * m.d.z + v.x * m.a.z + v.z * m.c.z;
	out.w = v.y * m.b.w + v.w * m.d.w + v.x * m.a.w + v.z * m.c.w;
}

// 0x00609CB0
void Matrix44::Identity()
{
	a.Set(1.0f, 0.0f, 0.0f, 0.0f);
	b.Set(0.0f, 1.0f, 0.0f, 0.0f);
	c.Set(0.0f, 0.0f, 1.0f, 0.0f);
	d.Set(0.0f, 0.0f, 0.0f, 1.0f);
}

// 0x00609CF0
void Matrix44::Zero()
{
	a.Zero();
	b.Zero();
	c.Zero();
	d.Zero();
}

// 0x00609D30
void Matrix44::Set(const Matrix44 &m)
{
	a.Set(m.a);
	b.Set(m.b);
	c.Set(m.c);
	d.Set(m.d);
}

// 0x00609DA0
void Matrix44::Transpose()
{
	Swap(a.y, b.x);
	Swap(a.z, c.x);
	Swap(b.z, c.y);
	Swap(a.w, d.x);
	Swap(b.w, d.y);
	Swap(c.w, d.z);
}

// 0x00609DF0
void Matrix44::FromMatrix34(const Matrix34 &m)
{
	a.Set(m.a.x, m.a.y, m.a.z, 0.0f);
	b.Set(m.b.x, m.b.y, m.b.z, 0.0f);
	c.Set(m.c.x, m.c.y, m.c.z, 0.0f);
	d.Set(m.d.x, m.d.y, m.d.z, 1.0f);
}

// 0x00609E50
void Matrix44::ToMatrix34(Matrix34 &m) const
{
	m.a.x = a.x;
	m.a.y = a.y;
	m.a.z = a.z;
	m.b.x = b.x;
	m.b.y = b.y;
	m.b.z = b.z;
	m.c.x = c.x;
	m.c.y = c.y;
	m.c.z = c.z;
	m.d.x = d.x;
	m.d.y = d.y;
	m.d.z = d.z;
}

// 0x00609EA0
Matrix44 &Matrix44::Dot(const Matrix44 &m)
{
	float ax = a.y * m.b.x + a.z * m.c.x + a.x * m.a.x + a.w * m.d.x;
	float ay = a.y * m.b.y + a.z * m.c.y + a.w * m.d.y + a.x * m.a.y;
	float az = a.y * m.b.z + a.z * m.c.z + a.x * m.a.z + a.w * m.d.z;
	float aw = a.w * m.d.w + a.y * m.b.w + a.z * m.c.w + a.x * m.a.w;
	float bx = b.y * m.b.x + b.z * m.c.x + b.w * m.d.x + b.x * m.a.x;
	float by = b.y * m.b.y + b.z * m.c.y + b.w * m.d.y + b.x * m.a.y;
	float bz = b.x * m.a.z + b.y * m.b.z + b.z * m.c.z + b.w * m.d.z;
	float bw = b.w * m.d.w + b.y * m.b.w + b.z * m.c.w + b.x * m.a.w;
	float cx = c.w * m.d.x + c.x * m.a.x + c.y * m.b.x + c.z * m.c.x;
	float cy = c.w * m.d.y + c.y * m.b.y + c.x * m.a.y + c.z * m.c.y;
	float cz = c.w * m.d.z + c.y * m.b.z + c.z * m.c.z + c.x * m.a.z;
	float cw = c.w * m.d.w + c.y * m.b.w + c.z * m.c.w + c.x * m.a.w;
	float dx = d.w * m.d.x + d.x * m.a.x + d.y * m.b.x + d.z * m.c.x;
	float dy = d.w * m.d.y + d.y * m.b.y + d.x * m.a.y + d.z * m.c.y;
	float dz = d.y * m.b.z + d.z * m.c.z + d.w * m.d.z + d.x * m.a.z;
	float dw = d.w * m.d.w + d.y * m.b.w + d.z * m.c.w + d.x * m.a.w;

	a.Set(ax, ay, az, aw);
	b.Set(bx, by, bz, bw);
	c.Set(cx, cy, cz, cw);
	d.Set(dx, dy, dz, dw);
	return *this;
}

// 0x0060A120
Matrix44 &Matrix44::Dot(const Matrix44 &m, const Matrix44 &n)
{
	TransformVector4(a, n.a, m);
	TransformVector4(b, n.b, m);
	TransformVector4(c, n.c, m);
	TransformVector4(d, n.d, m);
	return *this;
}

// 0x0060A170
Vector4 &Vector4::Dot(const Vector4 &v, const Matrix44 &m)
{
	TransformVector4(*this, v, m);
	return *this;
}

// 0x0060A190
void Matrix44::FastInverse(const Matrix44 &m)
{
	float x = m.d.x;
	float y = m.d.y;
	float z = m.d.z;
	float dot, t;

	t = m.a.x;
	dot = x * t;
	a.x = t;
	t = m.a.y;
	dot += y * t;
	b.x = t;
	t = m.a.z;
	dot += z * t;
	c.x = t;
	d.x = -dot;

	t = m.b.x;
	dot = x * t;
	a.y = t;
	t = m.b.y;
	dot += y * t;
	b.y = t;
	t = m.b.z;
	dot += z * t;
	c.y = t;
	d.y = -dot;

	t = m.c.x;
	dot = x * t;
	a.z = t;
	t = m.c.y;
	dot += y * t;
	b.z = t;
	t = m.c.z;
	dot += z * t;
	c.z = t;
	d.z = -dot;

	a.w = b.w = c.w = 0.0f;
	d.w = 1.0f;
}

// 0x0060A260
float Matrix44::Determinant() const
{
	return a.x * Det3x3(b.y, b.z, b.w, c.y, c.z, c.w, d.y, d.z, d.w)
		- a.y * Det3x3(b.x, b.z, b.w, c.x, c.z, c.w, d.x, d.z, d.w)
		+ a.z * Det3x3(b.x, b.y, b.w, c.x, c.y, c.w, d.x, d.y, d.w)
		- a.w * Det3x3(b.x, b.y, b.z, c.x, c.y, c.z, d.x, d.y, d.z);
}


// The same as Det3x3, added in another order: the retail code has both.
static inline float Det3x3RowOrder(float ax, float ay, float az, float bx, float by, float bz, float cx, float cy, float cz)
{
	return ax * by * cz + ay * bz * cx + az * bx * cy
		- ax * bz * cy - ay * bx * cz - az * by * cx;
}

static inline float Det3x3OddOrder(float ax, float ay, float az, float bx, float by, float bz, float cx, float cy, float cz)
{
	return ay * bz * cx + ax * by * cz + az * bx * cy
		- ax * bz * cy - ay * bx * cz - az * by * cx;
}

// Products of SolveSVD in the orders of the original, as those of vector/sumorder.h.
static inline float Dot1432(const Vector4 &a, const Vector4 &b)
{
	return a.x * b.x + a.w * b.w + a.z * b.z + a.y * b.y;
}

static inline float Dot2431(const Vector4 &a, const Vector4 &b)
{
	return a.y * b.y + a.w * b.w + a.z * b.z + a.x * b.x;
}

static inline float Mag3Squared132(const Vector4 &v)
{
	return v.x * v.x + v.z * v.z + v.y * v.y;
}

static inline float Mag3Squared231(const Vector4 &v)
{
	return v.z * v.z + v.y * v.y + v.x * v.x;
}

// 0x0060A4A0
void Matrix44::Inverse()
{
	Matrix44 m;
	float det = Determinant();
	det = 1.0f / det;
	m.a.x = Det3x3(b.y, b.z, b.w, c.y, c.z, c.w, d.y, d.z, d.w) * det;
	m.b.x = -(Det3x3(b.x, b.z, b.w, c.x, c.z, c.w, d.x, d.z, d.w) * det);
	m.c.x = Det3x3(b.x, b.y, b.w, c.x, c.y, c.w, d.x, d.y, d.w) * det;
	m.d.x = -(Det3x3RowOrder(b.x, b.y, b.z, c.x, c.y, c.z, d.x, d.y, d.z) * det);
	m.a.y = -(Det3x3(a.y, a.z, a.w, c.y, c.z, c.w, d.y, d.z, d.w) * det);
	m.b.y = Det3x3(a.x, a.z, a.w, c.x, c.z, c.w, d.x, d.z, d.w) * det;
	m.c.y = -(Det3x3(a.x, a.y, a.w, c.x, c.y, c.w, d.x, d.y, d.w) * det);
	m.d.y = Det3x3(a.x, a.y, a.z, c.x, c.y, c.z, d.x, d.y, d.z) * det;
	m.a.z = Det3x3(a.y, a.z, a.w, b.y, b.z, b.w, d.y, d.z, d.w) * det;
	m.b.z = -(Det3x3(a.x, a.z, a.w, b.x, b.z, b.w, d.x, d.z, d.w) * det);
	m.c.z = Det3x3(a.x, a.y, a.w, b.x, b.y, b.w, d.x, d.y, d.w) * det;
	m.d.z = -(Det3x3(a.x, a.y, a.z, b.x, b.y, b.z, d.x, d.y, d.z) * det);
	m.a.w = -(Det3x3(a.y, a.z, a.w, b.y, b.z, b.w, c.y, c.z, c.w) * det);
	m.b.w = Det3x3RowOrder(a.x, a.z, a.w, b.x, b.z, b.w, c.x, c.z, c.w) * det;
	m.c.w = -(Det3x3(a.x, a.y, a.w, b.x, b.y, b.w, c.x, c.y, c.w) * det);
	m.d.w = Det3x3(a.x, a.y, a.z, b.x, b.y, b.z, c.x, c.y, c.z) * det;
	Set(m);
}

// 0x0060AC60
float Det2x2(float ax, float ay, float bx, float by)
{
	return ax * by - ay * bx;
}


// 0x0060AC80
Vector4 Matrix44::SolveSVD(const Vector4 &v) const
{
	int maxRow = 0;
	int maxCol = 0;
	float maxElement = 0.0f;
	if (maxElement < a.x) {
		maxElement = a.x;
		maxRow = 1;
		maxCol = 1;
	} else if (maxElement < -a.x) {
		maxElement = -a.x;
		maxRow = 1;
		maxCol = 1;
	}
	if (maxElement < a.y) {
		maxElement = a.y;
		maxRow = 1;
		maxCol = 2;
	} else if (maxElement < -a.y) {
		maxElement = -a.y;
		maxRow = 1;
		maxCol = 2;
	}
	if (maxElement < a.z) {
		maxElement = a.z;
		maxRow = 1;
		maxCol = 3;
	} else if (maxElement < -a.z) {
		maxElement = -a.z;
		maxRow = 1;
		maxCol = 3;
	}
	if (maxElement < a.w) {
		maxElement = a.w;
		maxRow = 1;
		maxCol = 4;
	} else if (maxElement < -a.w) {
		maxElement = -a.w;
		maxRow = 1;
		maxCol = 4;
	}
	if (maxElement < b.x) {
		maxElement = b.x;
		maxRow = 2;
		maxCol = 1;
	} else if (maxElement < -b.x) {
		maxElement = -b.x;
		maxRow = 2;
		maxCol = 1;
	}
	if (maxElement < b.y) {
		maxElement = b.y;
		maxRow = 2;
		maxCol = 2;
	} else if (maxElement < -b.y) {
		maxElement = -b.y;
		maxRow = 2;
		maxCol = 2;
	}
	if (maxElement < b.z) {
		maxElement = b.z;
		maxRow = 2;
		maxCol = 3;
	} else if (maxElement < -b.z) {
		maxElement = -b.z;
		maxRow = 2;
		maxCol = 3;
	}
	if (maxElement < b.w) {
		maxElement = b.w;
		maxRow = 2;
		maxCol = 4;
	} else if (maxElement < -b.w) {
		maxElement = -b.w;
		maxRow = 2;
		maxCol = 4;
	}
	if (maxElement < c.x) {
		maxElement = c.x;
		maxRow = 3;
		maxCol = 1;
	} else if (maxElement < -c.x) {
		maxElement = -c.x;
		maxRow = 3;
		maxCol = 1;
	}
	if (maxElement < c.y) {
		maxElement = c.y;
		maxRow = 3;
		maxCol = 2;
	} else if (maxElement < -c.y) {
		maxElement = -c.y;
		maxRow = 3;
		maxCol = 2;
	}
	if (maxElement < c.z) {
		maxElement = c.z;
		maxRow = 3;
		maxCol = 3;
	} else if (maxElement < -c.z) {
		maxElement = -c.z;
		maxRow = 3;
		maxCol = 3;
	}
	if (maxElement < c.w) {
		maxElement = c.w;
		maxRow = 3;
		maxCol = 4;
	} else if (maxElement < -c.w) {
		maxElement = -c.w;
		maxRow = 3;
		maxCol = 4;
	}
	if (maxElement < d.x) {
		maxElement = d.x;
		maxRow = 4;
		maxCol = 1;
	} else if (maxElement < -d.x) {
		maxElement = -d.x;
		maxRow = 4;
		maxCol = 1;
	}
	if (maxElement < d.y) {
		maxElement = d.y;
		maxRow = 4;
		maxCol = 2;
	} else if (maxElement < -d.y) {
		maxElement = -d.y;
		maxRow = 4;
		maxCol = 2;
	}
	if (maxElement < d.z) {
		maxElement = d.z;
		maxRow = 4;
		maxCol = 3;
	} else if (maxElement < -d.z) {
		maxElement = -d.z;
		maxRow = 4;
		maxCol = 3;
	}
	if (maxElement < d.w) {
		maxElement = d.w;
		maxRow = 4;
		maxCol = 4;
	} else if (maxElement < -d.w) {
		maxElement = -d.w;
		maxRow = 4;
		maxCol = 4;
	}
	if (maxElement == 0.0f)
		return ORIGIN4;

	float tolerance = maxElement * 0.004f;
	Matrix44 cofactors;
	cofactors.a.x = Det3x3(b.y, b.z, b.w, c.y, c.z, c.w, d.y, d.z, d.w);
	cofactors.a.y = -Det3x3(b.x, b.z, b.w, c.x, c.z, c.w, d.x, d.z, d.w);
	cofactors.a.z = Det3x3(b.x, b.y, b.w, c.x, c.y, c.w, d.x, d.y, d.w);
	cofactors.a.w = -Det3x3(b.x, b.y, b.z, c.x, c.y, c.z, d.x, d.y, d.z);
	cofactors.b.x = -Det3x3(a.y, a.z, a.w, c.y, c.z, c.w, d.y, d.z, d.w);
	cofactors.b.y = Det3x3OddOrder(a.x, a.z, a.w, c.x, c.z, c.w, d.x, d.z, d.w);
	cofactors.b.z = -Det3x3(a.x, a.y, a.w, c.x, c.y, c.w, d.x, d.y, d.w);
	cofactors.b.w = Det3x3(a.x, a.y, a.z, c.x, c.y, c.z, d.x, d.y, d.z);
	cofactors.c.x = Det3x3(a.y, a.z, a.w, b.y, b.z, b.w, d.y, d.z, d.w);
	cofactors.c.y = -Det3x3(a.x, a.z, a.w, b.x, b.z, b.w, d.x, d.z, d.w);
	cofactors.c.z = Det3x3(a.x, a.y, a.w, b.x, b.y, b.w, d.x, d.y, d.w);
	cofactors.c.w = -Det3x3(a.x, a.y, a.z, b.x, b.y, b.z, d.x, d.y, d.z);
	cofactors.d.x = -Det3x3RowOrder(a.y, a.z, a.w, b.y, b.z, b.w, c.y, c.z, c.w);
	cofactors.d.y = Det3x3(a.x, a.z, a.w, b.x, b.z, b.w, c.x, c.z, c.w);
	cofactors.d.z = -Det3x3(a.x, a.y, a.w, b.x, b.y, b.w, c.x, c.y, c.w);
	cofactors.d.w = Det3x3(a.x, a.y, a.z, b.x, b.y, b.z, c.x, c.y, c.z);

	float maxA = 0.0f;
	int maxColA = 1;
	if (maxA < cofactors.a.x) {
		maxA = cofactors.a.x;
	} else if (maxA < -cofactors.a.x) {
		maxA = -cofactors.a.x;
	}
	if (maxA < cofactors.a.y) {
		maxA = cofactors.a.y;
		maxColA = 2;
	} else if (maxA < -cofactors.a.y) {
		maxA = -cofactors.a.y;
		maxColA = 2;
	}
	if (maxA < cofactors.a.z) {
		maxA = cofactors.a.z;
		maxColA = 3;
	} else if (maxA < -cofactors.a.z) {
		maxA = -cofactors.a.z;
		maxColA = 3;
	}
	if (maxA < cofactors.a.w) {
		maxA = cofactors.a.w;
		maxColA = 4;
	} else if (maxA < -cofactors.a.w) {
		maxA = -cofactors.a.w;
		maxColA = 4;
	}
	float maxB = 0.0f;
	int maxColB = 1;
	if (maxB < cofactors.b.x) {
		maxB = cofactors.b.x;
	} else if (maxB < -cofactors.b.x) {
		maxB = -cofactors.b.x;
	}
	if (maxB < cofactors.b.y) {
		maxB = cofactors.b.y;
		maxColB = 2;
	} else if (maxB < -cofactors.b.y) {
		maxB = -cofactors.b.y;
		maxColB = 2;
	}
	if (maxB < cofactors.b.z) {
		maxB = cofactors.b.z;
		maxColB = 3;
	} else if (maxB < -cofactors.b.z) {
		maxB = -cofactors.b.z;
		maxColB = 3;
	}
	if (maxB < cofactors.b.w) {
		maxB = cofactors.b.w;
		maxColB = 4;
	} else if (maxB < -cofactors.b.w) {
		maxB = -cofactors.b.w;
		maxColB = 4;
	}
	float maxC = 0.0f;
	int maxColC = 1;
	if (maxC < cofactors.c.x) {
		maxC = cofactors.c.x;
	} else if (maxC < -cofactors.c.x) {
		maxC = -cofactors.c.x;
	}
	if (maxC < cofactors.c.y) {
		maxC = cofactors.c.y;
		maxColC = 2;
	} else if (maxC < -cofactors.c.y) {
		maxC = -cofactors.c.y;
		maxColC = 2;
	}
	if (maxC < cofactors.c.z) {
		maxC = cofactors.c.z;
		maxColC = 3;
	} else if (maxC < -cofactors.c.z) {
		maxC = -cofactors.c.z;
		maxColC = 3;
	}
	if (maxC < cofactors.c.w) {
		maxC = cofactors.c.w;
		maxColC = 4;
	} else if (maxC < -cofactors.c.w) {
		maxC = -cofactors.c.w;
		maxColC = 4;
	}
	float maxD = 0.0f;
	int maxColD = 1;
	if (maxD < cofactors.d.x) {
		maxD = cofactors.d.x;
	} else if (maxD < -cofactors.d.x) {
		maxD = -cofactors.d.x;
	}
	if (maxD < cofactors.d.y) {
		maxD = cofactors.d.y;
		maxColD = 2;
	} else if (maxD < -cofactors.d.y) {
		maxD = -cofactors.d.y;
		maxColD = 2;
	}
	if (maxD < cofactors.d.z) {
		maxD = cofactors.d.z;
		maxColD = 3;
	} else if (maxD < -cofactors.d.z) {
		maxD = -cofactors.d.z;
		maxColD = 3;
	}
	if (maxD < cofactors.d.w) {
		maxD = cofactors.d.w;
		maxColD = 4;
	} else if (maxD < -cofactors.d.w) {
		maxD = -cofactors.d.w;
		maxColD = 4;
	}
	int maxCofactorRow = 1;
	float maxCofactor = maxA;
	if (maxCofactor < maxB) {
		maxCofactor = maxB;
		maxCofactorRow = 2;
	}
	if (maxCofactor < maxC) {
		maxCofactor = maxC;
		maxCofactorRow = 3;
	}
	if (maxCofactor < maxD) {
		maxCofactor = maxD;
		maxCofactorRow = 4;
	}

	float det = a.Dot(cofactors.a);
	float tolerance3 = tolerance * tolerance * tolerance;
	if (fabsf(det) > tolerance3 * tolerance && fabsf(det) > maxCofactor * tolerance
		&& ((maxRow == 1 && maxB > tolerance3 && maxC > tolerance3 && maxD > tolerance3)
			|| (maxRow == 2 && maxA > tolerance3 && maxC > tolerance3 && maxD > tolerance3)
			|| (maxRow == 3 && maxA > tolerance3 && maxB > tolerance3 && maxD > tolerance3)
			|| (maxRow == 4 && maxA > tolerance3 && maxB > tolerance3 && maxC > tolerance3))) {
		float inv = 1.0f / det;
		Vector4 result;
		result.x = (cofactors.a.y * v.y + cofactors.a.w * v.w + cofactors.a.z * v.z + cofactors.a.x * v.x) * inv;
		result.y = (cofactors.b.y * v.y + cofactors.b.w * v.w + cofactors.b.z * v.z + cofactors.b.x * v.x) * inv;
		result.z = (cofactors.c.y * v.y + cofactors.c.w * v.w + cofactors.c.z * v.z + cofactors.c.x * v.x) * inv;
		result.w = (cofactors.d.z * v.z + cofactors.d.w * v.w + cofactors.d.x * v.x + cofactors.d.y * v.y) * inv;
		return result;
	}

	if (maxCofactor > tolerance3) {
		// Three rows that are independent, and the normal of their space.
		Vector4 row1, row2, row3, normal;
		int col;
		if (maxCofactorRow == 1) {
			col = maxColA;
			row1.Set(b);
			row2.Set(c);
			row3.Set(d);
			normal.Set(cofactors.a);
		} else {
			row1.Set(a);
			if (maxCofactorRow == 2) {
				col = maxColB;
				row2.Set(c);
				row3.Set(d);
				normal.Set(cofactors.b);
			} else {
				row2.Set(b);
				if (maxCofactorRow == 3) {
					col = maxColC;
					row3.Set(d);
					normal.Set(cofactors.c);
				} else {
					row3.Set(c);
					col = maxColD;
					normal.Set(cofactors.d);
				}
			}
		}

		Vector4 p;
		p.Set(v);
		p.SubtractScaled(normal, Dot2431(normal, v) / Mag3Squared231(normal));

		Vector4 col1, col2, col3;
		float r1, r2, r3, m11, m12, m13, m21, m22, m23, m31, m32, m33;
		if (col == 1) {
			col1.Set(a.y, b.y, c.y, d.y);
			col2.Set(a.z, b.z, c.z, d.z);
			col3.Set(a.w, b.w, c.w, d.w);
			r1 = p.y;
			r2 = p.z;
			r3 = p.w;
			m11 = row1.y;
			m12 = row1.z;
			m13 = row1.w;
			m21 = row2.y;
			m22 = row2.z;
			m23 = row2.w;
			m31 = row3.y;
			m32 = row3.z;
			m33 = row3.w;
		} else {
			col1.Set(a.x, b.x, c.x, d.x);
			r1 = p.x;
			m11 = row1.x;
			m21 = row2.x;
			m31 = row3.x;
			if (col == 2) {
				col2.Set(a.z, b.z, c.z, d.z);
				col3.Set(a.w, b.w, c.w, d.w);
				r2 = p.z;
				r3 = p.w;
				m12 = row1.z;
				m13 = row1.w;
				m22 = row2.z;
				m23 = row2.w;
				m32 = row3.z;
				m33 = row3.w;
			} else {
				col2.Set(a.y, b.y, c.y, d.y);
				r2 = p.y;
				m12 = row1.y;
				m22 = row2.y;
				m32 = row3.y;
				if (col == 3) {
					col3.Set(a.w, b.w, c.w, d.w);
					r3 = p.w;
					m13 = row1.w;
					m23 = row2.w;
					m33 = row3.w;
				} else {
					col3.Set(a.z, b.z, c.z, d.z);
					r3 = p.z;
					m13 = row1.z;
					m23 = row2.z;
					m33 = row3.z;
				}
			}
		}

		float inv = 1.0f / Det3x3(m11, m12, m13, m21, m22, m23, m31, m32, m33);
		float x1 = (r1 * Det2x2(m22, m23, m32, m33) - r2 * Det2x2(m21, m23, m31, m33) + r3 * Det2x2(m21, m22, m31, m32)) * inv;
		// The original has the signs of this one the wrong way round.
		float x2 = (r1 * Det2x2(m12, m13, m32, m33) - r2 * Det2x2(m11, m13, m31, m33) + r3 * Det2x2(m11, m12, m31, m32)) * inv;
		float x3 = (r1 * Det2x2(m12, m13, m22, m23) - r2 * Det2x2(m11, m13, m21, m23) + r3 * Det2x2(m11, m12, m21, m22)) * inv;
		Vector4 result;
		if (maxCofactorRow == 1)
			result.Set(0.0f, x1, x2, x3);
		else if (maxCofactorRow == 2)
			result.Set(x1, 0.0f, x2, x3);
		else if (maxCofactorRow == 3)
			result.Set(x1, x2, 0.0f, x3);
		else
			result.Set(x1, x2, x3, 0.0f);

		// Makes the three columns perpendicular, then finds a direction that is perpendicular to all of them.
		float inv1 = 1.0f / Mag3Squared132(col1);
		col2.SubtractScaled(col1, Dot1432(col2, col1) * inv1);
		col3.SubtractScaled(col1, Dot1432(col3, col1) * inv1);
		float inv2 = 1.0f / Mag3Squared132(col2);
		col3.SubtractScaled(col2, Dot1432(col3, col2) * inv2);
		normal.Set(1.0f, 1.0f, 1.0f, 1.0f);
		normal.SubtractScaled(col3, Dot1432(normal, col3) / Mag3Squared132(col3));
		normal.SubtractScaled(col2, Dot1432(normal, col2) * inv2);
		normal.SubtractScaled(col1, Dot1432(normal, col1) * inv1);
		result.SubtractScaled(normal, Dot1432(normal, result) / Mag3Squared231(normal));
		return result;
	}

	// One independent row and one independent column.
	Vector4 line, result;
	if (maxRow == 1)
		line.Set(a);
	else if (maxRow == 2)
		line.Set(b);
	else if (maxRow == 3)
		line.Set(c);
	else
		line.Set(d);
	result.Scale(line, line.Dot(v) / Mag3Squared132(line));

	float s;
	if (maxCol == 1) {
		line.Set(a.x, b.x, c.x, d.x);
		s = result.x;
	} else if (maxCol == 2) {
		line.Set(a.y, b.y, c.y, d.y);
		s = result.y;
	} else if (maxCol == 3) {
		line.Set(a.z, b.z, c.z, d.z);
		s = result.z;
	} else {
		line.Set(a.w, b.w, c.w, d.w);
		s = result.w;
	}
	result.Scale(line, s / Mag3Squared132(line));
	return result;
}

// 0x0060CA60
Matrix44 &Matrix44::MakeRotX(float angle)
{
	float cosine = (float)cos(angle);
	float sine = (float)sin(angle);

	a.Set(1.0f, 0.0f, 0.0f, 0.0f);
	b.Set(0.0f, cosine, sine, 0.0f);
	c.Set(0.0f, -sine, cosine, 0.0f);
	d.Set(0.0f, 0.0f, 0.0f, 1.0f);
	return *this;
}

// 0x0060CAB0
Matrix44 &Matrix44::MakeRotY(float angle)
{
	float cosine = (float)cos(angle);
	float sine = (float)sin(angle);

	a.Set(cosine, 0.0f, -sine, 0.0f);
	b.Set(0.0f, 1.0f, 0.0f, 0.0f);
	c.Set(sine, 0.0f, cosine, 0.0f);
	d.Set(0.0f, 0.0f, 0.0f, 1.0f);
	return *this;
}
