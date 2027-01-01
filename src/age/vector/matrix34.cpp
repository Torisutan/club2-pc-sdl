// Names from the Midtown Madness 2 linker map, which has the functions in the same order. The Euler angle and inverse formulas follow
// OpenMM2 (GPL-3.0), code/midtown2/vector7/matrix34.cpp.
#include "matrix34.h"
#include "mathutil.h"
#include "quaternion.h"
#include "vector4.h"
#include "core/output.h"
#include "vector/matrix34.h"
#include "vector/quaternion.h"


const Matrix34 M34_IDENTITY(	// 0x00679684
	1.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f,
	0.0f, 0.0f, 1.0f,
	0.0f, 0.0f, 0.0f);

// 0x00606470
void Matrix34::FUN_00606470(const Matrix34 &m)
{
	a.Add(m.a);
	b.Add(m.b);
	c.Add(m.c);
}

// 0x006064D0
void Matrix34::Add3x3(const Matrix34 &m, const Matrix34 &n)
{
	a.Add(m.a, n.a);
	b.Add(m.b, n.b);
	c.Add(m.c, n.c);
}

// 0x00606530
void Matrix34::Subtract(const Matrix34 &m)
{
	a.Subtract(m.a);
	b.Subtract(m.b);
	c.Subtract(m.c);
	d.Subtract(m.d);
}

// 0x006065A0
void Matrix34::Subtract(const Matrix34 &m, const Matrix34 &n)
{
	a.Subtract(m.a, n.a);
	b.Subtract(m.b, n.b);
	c.Subtract(m.c, n.c);
	d.Subtract(m.d, n.d);
}

// 0x00606620
void Matrix34::Subtract3x3(const Matrix34 &m, const Matrix34 &n)
{
	a.Subtract(m.a, n.a);
	b.Subtract(m.b, n.b);
	c.Subtract(m.c, n.c);
}

// 0x00606680
void Matrix34::AddScaled(const Matrix34 &m, float s)
{
	a.AddScaled(m.a, s);
	b.AddScaled(m.b, s);
	c.AddScaled(m.c, s);
}

// 0x00606700
void Matrix34::Dot(const Matrix34 &m)
{
	float ax = a.x * m.a.x + a.y * m.b.x + a.z * m.c.x;
	float ay = a.y * m.b.y + a.z * m.c.y + a.x * m.a.y;
	float az = a.y * m.b.z + a.z * m.c.z + a.x * m.a.z;
	float bx = b.y * m.b.x + b.z * m.c.x + b.x * m.a.x;
	float by = b.y * m.b.y + b.z * m.c.y + b.x * m.a.y;
	float bz = b.x * m.a.z + b.y * m.b.z + b.z * m.c.z;
	float cx = c.x * m.a.x + c.y * m.b.x + c.z * m.c.x;
	float cy = c.x * m.a.y + c.y * m.b.y + c.z * m.c.y;
	float cz = c.y * m.b.z + c.z * m.c.z + c.x * m.a.z;
	float dx = d.x * m.a.x + d.y * m.b.x + d.z * m.c.x + m.d.x;
	float dy = d.x * m.a.y + d.y * m.b.y + d.z * m.c.y + m.d.y;
	float dz = d.y * m.b.z + d.z * m.c.z + d.x * m.a.z + m.d.z;

	a.Set(ax, ay, az);
	b.Set(bx, by, bz);
	c.Set(cx, cy, cz);
	d.Set(dx, dy, dz);
}

// 0x00606890
void Matrix34::Dot(const Matrix34 &m, const Matrix34 &n)
{
	a.x = m.a.x * n.a.x + m.a.y * n.b.x + m.a.z * n.c.x;
	a.y = m.a.y * n.b.y + m.a.z * n.c.y + m.a.x * n.a.y;
	a.z = m.a.y * n.b.z + m.a.z * n.c.z + m.a.x * n.a.z;
	b.x = m.b.x * n.a.x + m.b.y * n.b.x + m.b.z * n.c.x;
	b.y = m.b.y * n.b.y + m.b.z * n.c.y + m.b.x * n.a.y;
	b.z = m.b.y * n.b.z + m.b.z * n.c.z + m.b.x * n.a.z;
	c.x = m.c.x * n.a.x + m.c.z * n.c.x + m.c.y * n.b.x;
	c.y = m.c.y * n.b.y + m.c.z * n.c.y + m.c.x * n.a.y;
	c.z = m.c.y * n.b.z + m.c.z * n.c.z + m.c.x * n.a.z;
	d.x = m.d.x * n.a.x + m.d.y * n.b.x + m.d.z * n.c.x + n.d.x;
	d.y = m.d.y * n.b.y + m.d.z * n.c.y + m.d.x * n.a.y + n.d.y;
	d.z = m.d.y * n.b.z + m.d.z * n.c.z + m.d.x * n.a.z + n.d.z;
}

// 0x006069D0
void Matrix34::DotTranspose(const Matrix34 &m)
{
	float x, y;
	x = a.x * m.a.x + a.y * m.a.y + a.z * m.a.z;
	y = a.x * m.b.x + a.z * m.b.z + a.y * m.b.y;
	a.z = (a.y * m.c.y + a.z * m.c.z) + a.x * m.c.x;
	a.x = x;
	a.y = y;
	x = (b.x * m.a.x + b.y * m.a.y) + b.z * m.a.z;
	y = b.x * m.b.x + b.z * m.b.z + b.y * m.b.y;
	b.z = (b.y * m.c.y + b.z * m.c.z) + b.x * m.c.x;
	b.x = x;
	b.y = y;
	x = (c.y * m.a.y + c.z * m.a.z) + c.x * m.a.x;
	y = c.x * m.b.x + c.z * m.b.z + c.y * m.b.y;
	c.z = (c.y * m.c.y + c.z * m.c.z) + c.x * m.c.x;
	c.x = x;
	c.y = y;
	d.Subtract(m.d);
	x = d.y * m.a.y + d.z * m.a.z + d.x * m.a.x;
	y = d.x * m.b.x + d.z * m.b.z + d.y * m.b.y;
	d.z = (d.y * m.c.y + d.z * m.c.z) + d.x * m.c.x;
	d.x = x;
	d.y = y;
}

// 0x00606B20
void Matrix34::DotTranspose(const Matrix34 &m, const Matrix34 &n)
{
	a.x = m.a.x * n.a.x + m.a.y * n.a.y + m.a.z * n.a.z;
	a.y = m.a.x * n.b.x + m.a.y * n.b.y + m.a.z * n.b.z;
	a.z = m.a.y * n.c.y + m.a.z * n.c.z + m.a.x * n.c.x;
	b.x = m.b.x * n.a.x + m.b.y * n.a.y + m.b.z * n.a.z;
	b.y = m.b.y * n.b.y + m.b.z * n.b.z + m.b.x * n.b.x;
	b.z = m.b.y * n.c.y + m.b.z * n.c.z + m.b.x * n.c.x;
	c.x = m.c.x * n.a.x + m.c.z * n.a.z + m.c.y * n.a.y;
	c.y = m.c.y * n.b.y + m.c.z * n.b.z + m.c.x * n.b.x;
	c.z = m.c.y * n.c.y + m.c.z * n.c.z + m.c.x * n.c.x;

	float x = m.d.x - n.d.x;
	float y = m.d.y - n.d.y;
	float z = m.d.z - n.d.z;
	d.x = x * n.a.x + z * n.a.z + y * n.a.y;
	d.y = x * n.b.x + z * n.b.z + y * n.b.y;
	d.z = x * n.c.x + z * n.c.z + y * n.c.y;
}

// 0x00606C60
void Matrix34::Dot3x3(const Matrix34 &m)
{
	float ax = a.x * m.a.x + a.y * m.b.x + a.z * m.c.x;
	float ay = a.y * m.b.y + a.z * m.c.y + a.x * m.a.y;
	float az = a.y * m.b.z + a.z * m.c.z + a.x * m.a.z;
	float bx = b.y * m.b.x + b.z * m.c.x + b.x * m.a.x;
	float by = b.y * m.b.y + b.z * m.c.y + b.x * m.a.y;
	float bz = b.x * m.a.z + b.y * m.b.z + b.z * m.c.z;
	float cx = c.x * m.a.x + c.y * m.b.x + c.z * m.c.x;
	float cy = c.x * m.a.y + c.y * m.b.y + c.z * m.c.y;
	float cz = c.y * m.b.z + c.z * m.c.z + c.x * m.a.z;

	a.Set(ax, ay, az);
	b.Set(bx, by, bz);
	c.Set(cx, cy, cz);
}

// 0x00606D80
void Matrix34::Dot3x3(const Matrix34 &m, const Matrix34 &n)
{
	a.x = m.a.x * n.a.x + m.a.y * n.b.x + m.a.z * n.c.x;
	a.y = m.a.y * n.b.y + m.a.z * n.c.y + m.a.x * n.a.y;
	a.z = m.a.y * n.b.z + m.a.z * n.c.z + m.a.x * n.a.z;
	b.x = m.b.x * n.a.x + m.b.y * n.b.x + m.b.z * n.c.x;
	b.y = m.b.y * n.b.y + m.b.z * n.c.y + m.b.x * n.a.y;
	b.z = m.b.y * n.b.z + m.b.z * n.c.z + m.b.x * n.a.z;
	c.x = m.c.x * n.a.x + m.c.z * n.c.x + m.c.y * n.b.x;
	c.y = m.c.y * n.b.y + m.c.z * n.c.y + m.c.x * n.a.y;
	c.z = m.c.y * n.b.z + m.c.z * n.c.z + m.c.x * n.a.z;
}

// 0x00606E70
void Matrix34::Dot3x3Transpose(const Matrix34 &m)
{
	float x, y;
	x = a.x * m.a.x + a.y * m.a.y + a.z * m.a.z;
	y = a.x * m.b.x + a.z * m.b.z + a.y * m.b.y;
	a.z = (a.y * m.c.y + a.z * m.c.z) + a.x * m.c.x;
	a.x = x;
	a.y = y;
	x = (b.x * m.a.x + b.y * m.a.y) + b.z * m.a.z;
	y = b.x * m.b.x + b.z * m.b.z + b.y * m.b.y;
	b.z = (b.y * m.c.y + b.z * m.c.z) + b.x * m.c.x;
	b.x = x;
	b.y = y;
	x = (c.y * m.a.y + c.z * m.a.z) + c.x * m.a.x;
	y = c.x * m.b.x + c.z * m.b.z + c.y * m.b.y;
	c.z = (c.y * m.c.y + c.z * m.c.z) + c.x * m.c.x;
	c.x = x;
	c.y = y;
}

// 0x00606F60
void Matrix34::Dot3x3Transpose(const Matrix34 &m, const Matrix34 &n)
{
	a.x = m.a.x * n.a.x + m.a.y * n.a.y + m.a.z * n.a.z;
	a.y = m.a.x * n.b.x + m.a.y * n.b.y + m.a.z * n.b.z;
	a.z = m.a.y * n.c.y + m.a.z * n.c.z + m.a.x * n.c.x;
	b.x = m.b.x * n.a.x + m.b.y * n.a.y + m.b.z * n.a.z;
	b.y = m.b.y * n.b.y + m.b.z * n.b.z + m.b.x * n.b.x;
	b.z = m.b.y * n.c.y + m.b.z * n.c.z + m.b.x * n.c.x;
	c.x = m.c.x * n.a.x + m.c.z * n.a.z + m.c.y * n.a.y;
	c.y = m.c.y * n.b.y + m.c.z * n.b.z + m.c.x * n.b.x;
	c.z = m.c.y * n.c.y + m.c.z * n.c.z + m.c.x * n.c.x;
}

// Turns the matrix about its own y axis.
// 0x00607050
void Matrix34::FUN_00607050(float angle)
{
	Unrounded cosine = cos(angle);
	float sine = (float)sin(angle);

	Vector3 side;
	side.x = (float)(a.x * cosine);
	side.y = (float)(a.y * cosine);
	side.z = (float)(a.z * cosine);
	side.SubtractScaled(c, sine);
	c.x = (float)(c.x * cosine);
	c.y = (float)(c.y * cosine);
	c.z = (float)(c.z * cosine);
	c.AddScaled(a, sine);
	a.Set(side);
}

// 0x00607100
void Matrix34::MakeRotateX(float angle)
{
	float cosine = (float)cos(angle);
	float sine = (float)sin(angle);

	a.Set(1.0f, 0.0f, 0.0f);
	b.Set(0.0f, cosine, sine);
	c.Set(0.0f, -sine, cosine);
}

// 0x00607140
void Matrix34::MakeRotateY(float angle)
{
	float cosine = (float)cos(angle);
	float sine = (float)sin(angle);

	a.Set(cosine, 0.0f, -sine);
	b.Set(0.0f, 1.0f, 0.0f);
	c.Set(sine, 0.0f, cosine);
}

// 0x00607180
void Matrix34::MakeRotateZ(float angle)
{
	float cosine = (float)cos(angle);
	float sine = (float)sin(angle);

	a.Set(cosine, sine, 0.0f);
	b.Set(-sine, cosine, 0.0f);
	c.Set(0.0f, 0.0f, 1.0f);
}

// 0x006071C0
void Matrix34::MakeRotateUnitAxis(const Vector3 &axis, float angle)
{
	Unrounded cosine = cos(angle);
	Unrounded sine = sin(angle);
	float t = (float)(1.0 - cosine);

	a.x = (float)(t * (axis.x * axis.x) + cosine);
	b.y = (float)(t * (axis.y * axis.y) + cosine);
	c.z = (float)(t * (axis.z * axis.z) + cosine);
	a.y = t * (axis.x * axis.y) + Mul(sine, axis.z);
	b.x = t * (axis.x * axis.y) - Mul(sine, axis.z);
	a.z = t * (axis.x * axis.z) - Mul(sine, axis.y);
	c.x = t * (axis.x * axis.z) + Mul(sine, axis.y);
	b.z = t * (axis.y * axis.z) + Mul(sine, axis.x);
	c.y = t * (axis.y * axis.z) - Mul(sine, axis.x);
}

// Sets the matrix upright if its up axis leans further than the limit.
// 0x00607280
void Matrix34::FUN_00607280(float limit)
{
	if (b.y < limit) {
		float inv = 1.0f / sqrtf(b.x * b.x + b.z * b.z);
		float sine = a.CrossY(b) * inv;
		float cosine = sqrtf(Max(0.0f, 1.0f - sine * sine)) * inv;
		sine *= inv;

		a.Set(cosine * b.x - sine * b.z, 0.0f, cosine * b.z + sine * b.x);
		b.Set(0.0f, 1.0f, 0.0f);
		c.Set(-a.z, 0.0f, a.x);
	}
}

// 0x00607340
Vector3 Matrix34::GetEulers(const char *order) const
{
	if (order[2] == 'x') {
		if (order[1] == 'y' && order[0] == 'z') {
			return Vector3((float)atan2(-c.y, c.z), (float)asin(c.x), (float)atan2(-b.x, a.x));
		} else if (order[1] == 'z' && order[0] == 'y') {
			return Vector3((float)atan2(b.z, b.y), (float)atan2(c.x, a.x), (float)asin(-b.x));
		}
	} else if (order[2] == 'y') {
		if (order[1] == 'x' && order[0] == 'z') {
			return Vector3((float)asin(-c.y), (float)atan2(c.x, c.z), (float)atan2(a.y, b.y));
		} else if (order[1] == 'z' && order[0] == 'x') {
			return Vector3((float)atan2(-c.y, b.y), (float)atan2(-a.z, a.x), (float)asin(a.y));
		}
	} else if (order[2] == 'z') {
		if (order[1] == 'x' && order[0] == 'y') {
			return Vector3((float)asin(b.z), (float)atan2(-a.z, c.z), (float)atan2(-b.x, b.y));
		} else if (order[1] == 'y' && order[0] == 'x') {
			return Vector3((float)atan2(b.z, c.z), (float)asin(-a.z), (float)atan2(a.y, a.x));
		}
	}

	Warningf("Matrix34::GetEulers() - order variable is invalid");
	return Vector3(0.0f, 0.0f, 0.0f);
}

// 0x00607500
void Matrix34::FromEulersXYZ(const Vector3 &e)
{
	Unrounded cx, cy, cz;
	float sx, sy, sz;

	if (e.x == 0.0f) {
		sx = 0.0f;
		cx = 1.0f;
	} else {
		cx = cos(e.x);
		sx = (float)sin(e.x);
	}
	if (e.y == 0.0f) {
		sy = 0.0f;
		cy = 1.0f;
	} else {
		cy = cos(e.y);
		sy = (float)sin(e.y);
	}
	if (e.z == 0.0f) {
		sz = 0.0f;
		cz = 1.0f;
	} else {
		cz = cos(e.z);
		sz = (float)sin(e.z);
	}

	a.x = Mul(cz, cy);
	a.y = Mul(sz, cy);
	a.z = -sy;
	b.x = sx * Mul(sy, cz) - Mul(sz, cx);
	b.y = sz * sy * sx + Mul(cz, cx);
	b.z = Mul(cy, sx);
	c.x = Mul(Mul(sy, cz), cx) + sz * sx;
	c.y = Mul(sz * sy, cx) - Mul(cz, sx);
	c.z = Mul(cy, cx);
}

// 0x00607630
void Matrix34::FromEulersXZY(const Vector3 &e)
{
	Unrounded cx, cy, cz, sz;
	float sx, sy;

	if (e.x == 0.0f) {
		sx = 0.0f;
		cx = 1.0f;
	} else {
		cx = cos(e.x);
		sx = (float)sin(e.x);
	}
	if (e.y == 0.0f) {
		sy = 0.0f;
		cy = 1.0f;
	} else {
		cy = cos(e.y);
		sy = (float)sin(e.y);
	}
	if (e.z == 0.0f) {
		sz = 0.0f;
		cz = 1.0f;
	} else {
		cz = cos(e.z);
		sz = sin(e.z);
	}

	a.x = Mul(cz, cy);
	a.y = (float)sz;
	a.z = -Mul(cz, sy);
	b.x = sy * sx - Mul(Mul(sz, cy), cx);
	b.y = Mul(cz, cx);
	b.z = Mul(Mul(sz, sy), cx) + Mul(cy, sx);
	c.x = Mul(sz, cy) * sx + Mul(sy, cx);
	c.y = -Mul(cz, sx);
	c.z = Mul(cy, cx) - Mul(sz, sy) * sx;
}


// 0x00607750
void Matrix34::FromEulersYXZ(const Vector3 &e)
{
	Unrounded cx, cy, cz;
	float sx, sy, sz;

	if (e.x == 0.0f) {
		sx = 0.0f;
		cx = 1.0f;
	} else {
		cx = cos(e.x);
		sx = (float)sin(e.x);
	}
	if (e.y == 0.0f) {
		sy = 0.0f;
		cy = 1.0f;
	} else {
		cy = cos(e.y);
		sy = (float)sin(e.y);
	}
	if (e.z == 0.0f) {
		sz = 0.0f;
		cz = 1.0f;
	} else {
		cz = cos(e.z);
		sz = (float)sin(e.z);
	}

	a.x = Mul(cz, cy) - sx * (sz * sy);
	a.y = Mul(cz, sy) * sx + Mul(sz, cy);
	a.z = -Mul(sy, cx);
	b.x = -Mul(sz, cx);
	b.y = Mul(cz, cx);
	c.x = Mul(sz, cy) * sx + Mul(cz, sy);
	b.z = sx;
	c.y = sz * sy - Mul(cz, cy) * sx;
	c.z = Mul(cy, cx);
}

// 0x00607870
void Matrix34::FromEulersYZX(const Vector3 &e)
{
	Unrounded cx, cy, cz, sy;
	float sx, sz;

	if (e.x == 0.0f) {
		sx = 0.0f;
		cx = 1.0f;
	} else {
		cx = cos(e.x);
		sx = (float)sin(e.x);
	}
	if (e.y == 0.0f) {
		sy = 0.0f;
		cy = 1.0f;
	} else {
		cy = cos(e.y);
		sy = sin(e.y);
	}
	if (e.z == 0.0f) {
		sz = 0.0f;
		cz = 1.0f;
	} else {
		cz = cos(e.z);
		sz = (float)sin(e.z);
	}

	a.x = Mul(cz, cy);
	a.y = Mul(Mul(sz, cy), cx) + Mul(sy, sx);
	a.z = Mul(sz, cy) * sx - Mul(sy, cx);
	b.x = -sz;
	b.y = Mul(cz, cx);
	b.z = Mul(sx, cz);
	c.x = Mul(cz, sy);
	c.y = Mul(Mul(sy, sz), cx) - Mul(cy, sx);
	c.z = Mul(sy, sz) * sx + Mul(cy, cx);
}

// 0x00607990
void Matrix34::FromEulersZYX(const Vector3 &e)
{
	Unrounded cx, cz, sy, sz;
	float cy, sx;

	if (e.x == 0.0f) {
		sx = 0.0f;
		cx = 1.0f;
	} else {
		cx = cos(e.x);
		sx = (float)sin(e.x);
	}
	if (e.y == 0.0f) {
		sy = 0.0f;
		cy = 1.0f;
	} else {
		cy = (float)cos(e.y);
		sy = sin(e.y);
	}
	if (e.z == 0.0f) {
		sz = 0.0f;
		cz = 1.0f;
	} else {
		cz = cos(e.z);
		sz = sin(e.z);
	}

	a.x = Mul(cz, cy);
	a.y = sx * Mul(cz, sy) + Mul(sz, cx);
	a.z = Mul(sz, sx) - Mul(Mul(cz, sy), cx);
	b.x = -Mul(cy, sz);
	b.y = Mul(cz, cx) - Mul(sz, sy) * sx;
	b.z = Mul(Mul(sz, sy), cx) + Mul(cz, sx);
	c.x = (float)sy;
	c.y = -(cy * sx);
	c.z = Mul(cy, cx);
}

// 0x00607AB0
void Matrix34::FromEulersZXY(const Vector3 &e)
{
	Unrounded cx, cy, cz;
	float sx, sy, sz;

	if (e.x == 0.0f) {
		sx = 0.0f;
		cx = 1.0f;
	} else {
		cx = cos(e.x);
		sx = (float)sin(e.x);
	}
	if (e.y == 0.0f) {
		sy = 0.0f;
		cy = 1.0f;
	} else {
		cy = cos(e.y);
		sy = (float)sin(e.y);
	}
	if (e.z == 0.0f) {
		sz = 0.0f;
		cz = 1.0f;
	} else {
		cz = cos(e.z);
		sz = (float)sin(e.z);
	}

	a.x = sz * sy * sx + Mul(cz, cy);
	a.y = Mul(sz, cx);
	a.z = Mul(sz, cy) * sx - Mul(cz, sy);
	b.x = Mul(cz, sy) * sx - Mul(sz, cy);
	b.y = Mul(cz, cx);
	b.z = Mul(cz, cy) * sx + sz * sy;
	c.x = Mul(sy, cx);
	c.y = -sx;
	c.z = Mul(cy, cx);
}


// 0x00607BD0
void Matrix34::FromQuaternion(const Quaternion &q)
{
	float x = 1.4142135f * q.x;
	float y = 1.4142135f * q.y;
	float z = 1.4142135f * q.z;
	float w = q.w * 1.4142135f;

	float zw = w * z;
	float xy = y * x;
	a.y = zw + xy;
	b.x = xy - zw;
	float xz = z * x;
	float yw = w * y;
	a.z = xz - yw;
	c.x = yw + xz;
	float yz = y * z;
	float xw = x * w;
	b.z = yz + xw;
	c.y = yz - xw;
	float yy = y * y;
	float zz = z * z;
	float xx = x * x;
	b.y = 1.0f - (zz + xx);
	a.x = 1.0f - (zz + yy);
	c.z = 1.0f - (xx + yy);
}

// 0x00607C90
void Matrix34::Scale(float s)
{
	a.Scale(s);
	b.Scale(s);
	c.Scale(s);
}

// 0x00607CF0
void Matrix34::Scale(float x, float y, float z)
{
	a.x *= x;
	b.x *= x;
	c.x *= x;
	a.y *= y;
	b.y *= y;
	c.y *= y;
	a.z *= z;
	b.z *= z;
	c.z *= z;
}

// 0x00607D50
void Matrix34::ScaleFull(float s)
{
	a.Scale(s);
	b.Scale(s);
	c.Scale(s);
	d.Scale(s);
}

// 0x00607DD0
void Matrix34::MakeScale(float x, float y, float z)
{
	a.Set(x, 0.0f, 0.0f);
	b.Set(0.0f, y, 0.0f);
	c.Set(0.0f, 0.0f, z);
}


// 0x00607E00
bool Matrix34::Inverse(const Matrix34 &m)
{
	float x = m.b.y * m.c.z - m.c.y * m.b.z;
	float y = m.b.x * m.c.z - m.c.x * m.b.z;
	float z = m.b.x * m.c.y - m.c.x * m.b.y;
	float largest = Max(
		Max(fabsf(m.a.x), fabsf(m.a.y), fabsf(m.a.z)),
		Max(fabsf(m.b.x), fabsf(m.b.y), fabsf(m.b.z)),
		Max(fabsf(m.c.x), fabsf(m.c.y), fabsf(m.c.z)));
	float det = (m.a.x * x - m.a.y * y) + m.a.z * z;
	if (fabsf(det) > largest * 3.6e-7f) {
		float inv = 1.0f / det;
		a.x = x * inv;
		b.x = -(y * inv);
		c.x = z * inv;
		d.x = -((m.d.x * a.x + m.d.y * b.x) + m.d.z * c.x);

		x = m.a.y * m.c.z - m.c.y * m.a.z;
		y = m.a.x * m.c.z - m.c.x * m.a.z;
		z = m.a.x * m.c.y - m.c.x * m.a.y;
		a.y = -(x * inv);
		b.y = y * inv;
		c.y = -(z * inv);
		d.y = -((m.d.x * a.y + m.d.y * b.y) + m.d.z * c.y);

		x = m.a.y * m.b.z - m.a.z * m.b.y;
		y = m.a.x * m.b.z - m.b.x * m.a.z;
		z = m.a.x * m.b.y - m.b.x * m.a.y;
		a.z = x * inv;
		b.z = -(y * inv);
		c.z = z * inv;
		d.z = -(m.d.z * c.z + m.d.y * b.z + m.d.x * a.z);
		return true;
	}
	return false;
}

// Our name.
// 0x006080B0
bool Matrix34::Inverse3x3(const Matrix34 &m)
{
	float x = m.b.y * m.c.z - m.c.y * m.b.z;
	float y = m.b.x * m.c.z - m.c.x * m.b.z;
	float z = m.b.x * m.c.y - m.c.x * m.b.y;
	float largest = Max(
		Max(fabsf(m.a.x), fabsf(m.a.y), fabsf(m.a.z)),
		Max(fabsf(m.b.x), fabsf(m.b.y), fabsf(m.b.z)),
		Max(fabsf(m.c.x), fabsf(m.c.y), fabsf(m.c.z)));
	float det = m.a.x * x - m.a.y * y + m.a.z * z;
	if (fabsf(det) > largest * 3.6e-7f) {
		float inv = 1.0f / det;
		a.x = x * inv;
		b.x = -(y * inv);
		c.x = z * inv;

		x = m.a.y * m.c.z - m.c.y * m.a.z;
		y = m.a.x * m.c.z - m.c.x * m.a.z;
		z = m.a.x * m.c.y - m.c.x * m.a.y;
		a.y = -(x * inv);
		b.y = y * inv;
		c.y = -(z * inv);

		x = m.a.y * m.b.z - m.a.z * m.b.y;
		y = m.a.x * m.b.z - m.b.x * m.a.z;
		z = m.a.x * m.b.y - m.b.x * m.a.y;
		a.z = x * inv;
		b.z = -(y * inv);
		c.z = z * inv;
		return true;
	}
	return false;
}

// 0x00608310
void Matrix34::FastInverse(const Matrix34 &m)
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
}

// 0x006083D0
void Matrix34::Transpose()
{
	float t;
	t = b.x; b.x = a.y; a.y = t;
	t = c.x; c.x = a.z; a.z = t;
	t = c.y; c.y = b.z; b.z = t;
}

// 0x00608400
void Matrix34::Transpose(const Matrix34 &m)
{
	a.Set(m.a.x, m.b.x, m.c.x);
	b.Set(m.a.y, m.b.y, m.c.y);
	c.Set(m.a.z, m.b.z, m.c.z);
}

// 0x00608440
void Matrix34::LookAt(const Vector3 &from, const Vector3 &to)
{
	d = from;
	c.Subtract(d, to);
	c.Scale(c.InvLength());
	if (c.x != 0.0f || c.z != 0.0f) {
		a.Set(c.z, 0.0f, -c.x);
		a.Normalize();
		b.Cross(c, a);
	} else {
		a.Set(-c.y, 0.0f, 0.0f);
		b.Set(0.0f, 0.0f, c.CrossZ(a));
	}
}

// 0x00608520
void Matrix34::LookAt(const Vector3 &to)
{
	c.Subtract(d, to);
	c.Normalize();
	if (c.x != 0.0f || c.z != 0.0f) {
		a.Set(c.z, 0.0f, -c.x);
		a.Normalize();
		b.Cross(c, a);
	} else {
		a.Set(-c.y, 0.0f, 0.0f);
		b.Set(0.0f, 0.0f, c.CrossZ(a));
	}
}

// 0x006085F0
void Matrix34::PolarView(float distance, float azimuth, float incline, float twist)
{
	Vector3 e;
	e.Set(-incline, azimuth, twist);
	FromEulersZXY(e);
	d.Scale(c, distance);
}

// 0x00608640
void Matrix34::Dot3x3CrossProdMtx(const Vector3 &v)
{
	a.Cross(v);
	b.Cross(v);
	c.Cross(v);
}

// 0x006086E0
void Matrix34::Dot3x3CrossProdTranspose(const Vector3 &v)
{
	float x, y, z;

	x = a.z * v.y - a.y * v.z;
	y = a.x * v.z - a.z * v.x;
	z = a.y * v.x - a.x * v.y;
	a.Set(x, y, z);

	x = b.z * v.y - b.y * v.z;
	y = b.x * v.z - b.z * v.x;
	z = b.y * v.x - b.x * v.y;
	b.Set(x, y, z);

	x = c.z * v.y - c.y * v.z;
	y = c.x * v.z - c.z * v.x;
	z = c.y * v.x - c.x * v.y;
	c.Set(x, y, z);
}

// 0x00608780
void Matrix34::Normalize()
{
	a.Cross(b, c);
	a.Scale(a.InvLength());
	b.Cross(c, a);
	b.Scale(b.InvLength());
	c.Normalize();
}

// 0x00608800
float Matrix34::Determinant3x3() const
{
	return Det3x3(a.x, a.y, a.z, b.x, b.y, b.z, c.x, c.y, c.z);
}

// 0x00608880
void Matrix34::Print(const char *caption) const
{
	if (caption)
		Printf("%s {", caption);
	else
		Printf("matrix {");
	a.Print(" a", false);
	Displayf(" ");
	b.Print(" b", false);
	Displayf(" ");
	c.Print(" c", false);
	Displayf(" ");
	d.Print(" d", false);
	Displayf(" ");
	Printf("}\n");
}


// 0x00608930
Vector3 Matrix34::SolveSVD(const Vector3 &v) const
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
	if (maxElement == 0.0f)
		return ORIGIN;

	float tolerance = maxElement * 0.0006f;
	Matrix34 cofactors;
	cofactors.a.x = b.y * c.z - b.z * c.y;
	cofactors.a.y = -(b.x * c.z - b.z * c.x);
	cofactors.a.z = b.x * c.y - b.y * c.x;
	cofactors.b.x = -(a.y * c.z - a.z * c.y);
	cofactors.b.y = a.x * c.z - a.z * c.x;
	cofactors.b.z = -(a.x * c.y - a.y * c.x);
	cofactors.c.x = a.y * b.z - a.z * b.y;
	cofactors.c.y = -(a.x * b.z - a.z * b.x);
	cofactors.c.z = a.x * b.y - a.y * b.x;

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

	float det = (a.y * cofactors.a.y + a.z * cofactors.a.z) + a.x * cofactors.a.x;
	float tolerance2 = tolerance * tolerance;
	if (fabsf(det) > tolerance2 * tolerance && fabsf(det) > maxCofactor * tolerance
		&& ((maxRow == 1 && maxB > tolerance2 && maxC > tolerance2)
			|| (maxRow == 2 && maxA > tolerance2 && maxC > tolerance2)
			|| (maxRow == 3 && maxA > tolerance2 && maxB > tolerance2))) {
		float inv = 1.0f / det;
		Vector3 result;
		result.x = cofactors.a.Dot(v) * inv;
		result.y = cofactors.b.Dot(v) * inv;
		result.z = cofactors.c.Dot(v) * inv;
		return result;
	}

	Vector3 line, result;
	if (maxCofactor > tolerance2) {
		// Two rows that are independent, and the normal of their plane.
		Vector3 row1, row2, normal;
		int col;
		if (maxCofactorRow == 1) {
			col = maxColA;
			row1.Set(b);
			row2.Set(c);
			normal.Set(cofactors.a);
		} else {
			row1.Set(a);
			if (maxCofactorRow == 2) {
				col = maxColB;
				row2.Set(c);
				normal.Set(cofactors.b);
			} else {
				row2.Set(b);
				col = maxColC;
				normal.Set(cofactors.c);
			}
		}

		result.Set(v);
		result.SubtractScaled(normal, ((normal.x * v.x + normal.y * v.y) + normal.z * v.z) / ((normal.x * normal.x + normal.y * normal.y) + normal.z * normal.z));

		Vector3 col1, col2;
		float r1, r2, m11, m12, m21, m22;
		if (col == 1) {
			col1.Set(a.y, b.y, c.y);
			col2.Set(a.z, b.z, c.z);
			r1 = result.y;
			r2 = result.z;
			m11 = row1.y;
			m12 = row1.z;
			m21 = row2.y;
			m22 = row2.z;
		} else {
			col1.Set(a.x, b.x, c.x);
			r1 = result.x;
			m11 = row1.x;
			m21 = row2.x;
			if (col == 2) {
				col2.Set(a.z, b.z, c.z);
				r2 = result.z;
				m12 = row1.z;
				m22 = row2.z;
			} else {
				col2.Set(a.y, b.y, c.y);
				r2 = result.y;
				m12 = row1.y;
				m22 = row2.y;
			}
		}

		float inv = 1.0f / (m11 * m22 - m12 * m21);
		float x1 = (r1 * m22 - r2 * m21) * inv;
		float x2 = (r2 * m11 - r1 * m12) * inv;
		Vector3 solution;
		if (maxCofactorRow == 1)
			solution.Set(0.0f, x1, x2);
		else if (maxCofactorRow == 2)
			solution.Set(x1, 0.0f, x2);
		else
			solution.Set(x1, x2, 0.0f);

		normal.Cross(col1, col2);
		solution.SubtractScaled(normal, normal.DotProduct(solution) / ((normal.x * normal.x + normal.y * normal.y) + normal.z * normal.z));
		return solution;
	}

	// One independent row and one independent column.
	if (maxRow == 1)
		line.Set(a);
	else if (maxRow == 2)
		line.Set(b);
	else
		line.Set(c);
	result.Scale(line, line.Dot(v) / line.Mag2());

	float s;
	if (maxCol == 1) {
		line.Set(a.x, b.x, c.x);
		s = result.x;
	} else if (maxCol == 2) {
		line.Set(a.y, b.y, c.y);
		s = result.y;
	} else {
		line.Set(a.z, b.z, c.z);
		s = result.z;
	}
	result.Scale(line, s / line.Length2());
	return result;
}

// 0x00609410
void Matrix34::Transform4(const Vector3 *in, Vector4 *out, int count) const
{
	for (int i = count - 1; i >= 0; i--) {
		out[i].x = in[i].y * b.x + in[i].z * c.x + in[i].x * a.x + d.x;
		out[i].y = in[i].y * b.y + in[i].z * c.y + in[i].x * a.y + d.y;
		out[i].z = in[i].y * b.z + in[i].z * c.z + in[i].x * a.z + d.z;
		out[i].w = 0.0f;
	}
}

// 0x006094A0
void Matrix34::RotateX(float angle)
{
	Matrix34 m;
	m.MakeRotateX(angle);
	Dot3x3(m);
}

// 0x006094D0
void Matrix34::RotateY(float angle)
{
	Matrix34 m;
	m.MakeRotateY(angle);
	Dot3x3(m);
}

// 0x00609500
void Matrix34::RotateZ(float angle)
{
	Matrix34 m;
	m.MakeRotateZ(angle);
	Dot3x3(m);
}

// 0x00609530
void Matrix34::RotateUnitAxis(const Vector3 &axis, float angle)
{
	Matrix34 m;
	m.MakeRotateUnitAxis(axis, angle);
	Dot3x3(m);
}

// 0x00609560
void Matrix34::MakeRotate(const Vector3 &axis, float angle)
{
	if (angle == 0.0f) {
		Identity3x3();
		return;
	}

	if (axis.x == 0.0f) {
		if (axis.y == 0.0f) {
			if (axis.z > 0.0f)
				MakeRotateZ(angle);
			else
				MakeRotateZ(-angle);
			return;
		}
		if (axis.z == 0.0f) {
			if (axis.y > 0.0f)
				MakeRotateY(angle);
			else
				MakeRotateY(-angle);
			return;
		}
	} else if (axis.y == 0.0f && axis.z == 0.0f) {
		if (axis.x > 0.0f)
			MakeRotateX(angle);
		else
			MakeRotateX(-angle);
		return;
	}

	Vector3 unit;
	unit.Normalize(axis);
	MakeRotateUnitAxis(unit, angle);
}

// 0x006096C0
void Matrix34::FromEulers(const Vector3 &e, const char *order)
{
	if (order[0] == 'x') {
		if (order[1] == 'y' && order[2] == 'z') {
			FromEulersXYZ(e);
			return;
		} else if (order[1] == 'z' && order[2] == 'y') {
			FromEulersXZY(e);
			return;
		}
	} else if (order[0] == 'y') {
		if (order[1] == 'x' && order[2] == 'z') {
			FromEulersYXZ(e);
			return;
		} else if (order[1] == 'z' && order[2] == 'x') {
			FromEulersYZX(e);
			return;
		}
	} else if (order[0] == 'z') {
		if (order[1] == 'x' && order[2] == 'y') {
			FromEulersZXY(e);
			return;
		} else if (order[1] == 'y' && order[2] == 'x') {
			FromEulersZYX(e);
			return;
		}
	}
	Warningf("Matrix34::FromEulers()- Bad string '%s'", order);
}

// 0x00609790
void Matrix34::Inverse()
{
	Matrix34 m;
	m.Set(*this);
	Inverse(m);
}

// 0x00609800
void Matrix34::FastInverse()
{
	Matrix34 m;
	m.Set(*this);
	FastInverse(m);
}

// 0x00609870
void Matrix34::Rotate(const Vector3 &axis, float angle)
{
	Matrix34 m;
	m.MakeRotate(axis, angle);
	Dot3x3(m);
}

// 0x006098A0
void Matrix34::RotateFull(const Vector3 &axis, float angle)
{
	Matrix34 m;
	m.MakeRotate(axis, angle);
	m.d.Zero();
	Dot(m);
}
