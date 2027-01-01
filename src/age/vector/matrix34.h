#ifndef VECTOR_MATRIX34_H
#define VECTOR_MATRIX34_H

#include "vector/vector3.h"

class Quaternion;
class Vector4;

// A 3x3 matrix with the axes as rows, and a position.
class Matrix34 {
public:
	Vector3 a, b, c, d;

	Matrix34() {}
	Matrix34(float ax, float ay, float az, float bx, float by, float bz, float cx, float cy, float cz, float dx, float dy, float dz)
		: a(ax, ay, az), b(bx, by, bz), c(cx, cy, cz), d(dx, dy, dz) {}	// for M34_IDENTITY
	Matrix34 &operator=(const Matrix34 &m) { Set(m); return *this; }

	void Set(const Matrix34 &m) { a.Set(m.a); b.Set(m.b); c.Set(m.c); d.Set(m.d); }
	void Set3x3(const Matrix34 &m) { a.Set(m.a); b.Set(m.b); c.Set(m.c); }	// not inlined at 0x0040ADC0
	void Identity3x3()
	{
		a.Set(1.0f, 0.0f, 0.0f);
		b.Set(0.0f, 1.0f, 0.0f);
		c.Set(0.0f, 0.0f, 1.0f);
	}
	void Identity() { Identity3x3(); d.Zero(); }
	void Zero3x3() { a.Zero(); b.Zero(); c.Zero(); }
	void Zero() { a.Zero(); b.Zero(); c.Zero(); d.Zero(); }

	void Add(const Matrix34 &m) { a.Add(m.a); b.Add(m.b); c.Add(m.c); d.Add(m.d); }	// not inlined at 0x00594660
	void Subtract(const Matrix34 &m);
	void Subtract(const Matrix34 &m, const Matrix34 &n);
	void FUN_00606470(const Matrix34 &m);
	void Add3x3(const Matrix34 &m, const Matrix34 &n);	// 0x006064D0
	void Subtract3x3(const Matrix34 &m, const Matrix34 &n);
	void AddScaled(const Matrix34 &m, float s);
	void Dot(const Matrix34 &m);
	void Dot(const Matrix34 &m, const Matrix34 &n);
	void DotTranspose(const Matrix34 &m);
	void DotTranspose(const Matrix34 &m, const Matrix34 &n);
	void Dot3x3(const Matrix34 &m);
	void Dot3x3(const Matrix34 &m, const Matrix34 &n);
	void Dot3x3Transpose(const Matrix34 &m);
	void Dot3x3Transpose(const Matrix34 &m, const Matrix34 &n);
	void FUN_00607050(float angle);
	void MakeRotateX(float angle);
	void MakeRotateY(float angle);
	void MakeRotateZ(float angle);
	void MakeRotateUnitAxis(const Vector3 &axis, float angle);
	void FUN_00607280(float limit);
	Vector3 GetEulers(const char *order) const;
	void FromEulersXYZ(const Vector3 &e);
	void FromEulersXZY(const Vector3 &e);
	void FromEulersYXZ(const Vector3 &e);
	void FromEulersYZX(const Vector3 &e);
	void FromEulersZYX(const Vector3 &e);
	void FromEulersZXY(const Vector3 &e);
	void FromQuaternion(const Quaternion &q);
	void Scale(float s);
	void Scale(float x, float y, float z);
	void ScaleFull(float s);
	void MakeScale(float x, float y, float z);
	bool Inverse(const Matrix34 &m);
	bool Inverse3x3(const Matrix34 &m);
	void FastInverse(const Matrix34 &m);
	void Transpose();
	void Transpose(const Matrix34 &m);
	void LookAt(const Vector3 &from, const Vector3 &to);
	void LookAt(const Vector3 &to);
	void PolarView(float distance, float azimuth, float incline, float twist);
	void Dot3x3CrossProdMtx(const Vector3 &v);
	void Dot3x3CrossProdTranspose(const Vector3 &v);
	void Normalize();
	float Determinant3x3() const;
	void Print(const char *caption) const;
	// Transform and Transform3x3 are the names of later versions of the engine. They are not inlined at 0x0046E8F0 and 0x00473D60.
	void Transform(const Vector3 &in, Vector3 &out) const;
	void Transform(Vector3 &v) const;	// not inlined at 0x0046E950
	void Transform3x3(const Vector3 &in, Vector3 &out) const;
	void Transform3x3(Vector3 &v) const;	// not inlined at 0x00473DC0
	void UnTransform(const Vector3 &in, Vector3 &out) const;	// also a later name, not inlined at 0x0057EC90
	void UnTransform(Vector3 &v) const;	// not inlined at 0x005A4220
	void UnTransform3x3(const Vector3 &in, Vector3 &out) const;
	void Transform4(const Vector3 *in, Vector4 *out, int count) const;
	void RotateX(float angle);
	void RotateY(float angle);
	void RotateZ(float angle);
	void RotateUnitAxis(const Vector3 &axis, float angle);
	void MakeRotate(const Vector3 &axis, float angle);
	void FromEulers(const Vector3 &e, const char *order);
	void Inverse();
	Vector3 SolveSVD(const Vector3 &v) const;	// 0x00608930
	void FastInverse();
	void Rotate(const Vector3 &axis, float angle);
	void RotateFull(const Vector3 &axis, float angle);
};

inline void Vector3::Dot(const Vector3 &v, const Matrix34 &m)
{
	x = v.x * m.a.x + v.y * m.b.x + v.z * m.c.x + m.d.x;
	y = v.x * m.a.y + v.y * m.b.y + v.z * m.c.y + m.d.y;
	z = v.x * m.a.z + v.y * m.b.z + v.z * m.c.z + m.d.z;
}

inline void Vector3::Dot(const Matrix34 &m)
{
	float tx = x * m.a.x + y * m.b.x + z * m.c.x + m.d.x;
	float ty = x * m.a.y + y * m.b.y + z * m.c.y + m.d.y;
	z = x * m.a.z + y * m.b.z + z * m.c.z + m.d.z;
	x = tx;
	y = ty;
}

inline void Matrix34::Transform(const Vector3 &in, Vector3 &out) const
{
	out.x = in.x * a.x + in.y * b.x + in.z * c.x + d.x;
	out.y = in.x * a.y + in.y * b.y + in.z * c.y + d.y;
	out.z = in.x * a.z + in.y * b.z + in.z * c.z + d.z;
}

inline void Matrix34::Transform(Vector3 &v) const
{
	float x = v.x * a.x + v.y * b.x + v.z * c.x + d.x;
	float y = v.x * a.y + v.y * b.y + v.z * c.y + d.y;
	v.z = v.x * a.z + v.y * b.z + v.z * c.z + d.z;
	v.x = x;
	v.y = y;
}

inline void Matrix34::UnTransform(const Vector3 &in, Vector3 &out) const
{
	Vector3 v;
	v.Subtract(in, d);
	out.x = v.DotProduct(a);
	out.y = v.DotProduct(b);
	out.z = v.DotProduct(c);
}

inline void Matrix34::UnTransform(Vector3 &v) const
{
	Vector3 u(v);
	u.Subtract(d);
	v.x = u.DotProduct(a);
	v.y = u.DotProduct(b);
	v.z = u.DotProduct(c);
}

inline void Matrix34::Transform3x3(const Vector3 &in, Vector3 &out) const
{
	out.x = in.x * a.x + in.y * b.x + in.z * c.x;
	out.y = in.x * a.y + in.y * b.y + in.z * c.y;
	out.z = in.x * a.z + in.y * b.z + in.z * c.z;
}

inline void Matrix34::Transform3x3(Vector3 &v) const
{
	float x = v.x * a.x + v.y * b.x + v.z * c.x;
	float y = v.x * a.y + v.y * b.y + v.z * c.y;
	v.z = v.x * a.z + v.y * b.z + v.z * c.z;
	v.x = x;
	v.y = y;
}

inline void Matrix34::UnTransform3x3(const Vector3 &in, Vector3 &out) const
{
	out.x = in.Dot(a);
	out.y = in.Dot(b);
	out.z = in.Dot(c);
}

inline void Vector3::Dot3x3(const Matrix34 &m)
{
	float tx = x * m.a.x + y * m.b.x + z * m.c.x;
	float ty = x * m.a.y + y * m.b.y + z * m.c.y;
	z = x * m.a.z + y * m.b.z + z * m.c.z;
	x = tx;
	y = ty;
}

inline void Vector3::Dot3x3(const Vector3 &v, const Matrix34 &m)
{
	x = v.x * m.a.x + v.y * m.b.x + v.z * m.c.x;
	y = v.x * m.a.y + v.y * m.b.y + v.z * m.c.y;
	z = v.x * m.a.z + v.y * m.b.z + v.z * m.c.z;
}

inline void Vector3::Dot3x3Transpose(const Vector3 &v, const Matrix34 &m)
{
	x = v.x * m.a.x + v.y * m.a.y + v.z * m.a.z;
	y = v.x * m.b.x + v.y * m.b.y + v.z * m.b.z;
	z = v.x * m.c.x + v.y * m.c.y + v.z * m.c.z;
}

inline void Vector3::Dot3x3Transpose(const Matrix34 &m)
{
	float tx = x * m.a.x + y * m.a.y + z * m.a.z;
	float ty = x * m.b.x + y * m.b.y + z * m.b.z;
	z = x * m.c.x + y * m.c.y + z * m.c.z;
	x = tx;
	y = ty;
}

inline void Vector3::DotTranspose(const Vector3 &v, const Matrix34 &m)
{
	float tx = v.x - m.d.x;
	float ty = v.y - m.d.y;
	float tz = v.z - m.d.z;
	x = tx * m.a.x + ty * m.a.y + tz * m.a.z;
	y = tx * m.b.x + ty * m.b.y + tz * m.b.z;
	z = tx * m.c.x + ty * m.c.y + tz * m.c.z;
}

extern const Matrix34 M34_IDENTITY;                      // 0x00679684, our name

#endif
