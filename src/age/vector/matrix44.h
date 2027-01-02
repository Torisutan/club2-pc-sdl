#ifndef VECTOR_MATRIX44_H
#define VECTOR_MATRIX44_H

#include "vector/vector4.h"

class Matrix34;

// A 4x4 matrix with the axes as rows.
class Matrix44 {
public:
	Vector4 a, b, c, d;

	Matrix44() {}
	Matrix44(const Matrix44 &m) = default;
	Matrix44(float ax, float ay, float az, float aw, float bx, float by, float bz, float bw, float cx, float cy, float cz, float cw,
		float dx, float dy, float dz, float dw)
		: a(ax, ay, az, aw), b(bx, by, bz, bw), c(cx, cy, cz, cw), d(dx, dy, dz, dw) {}	// for M44_IDENTITY
	// The exe has a copy that is not inlined at 0x00457670.
	Matrix44 &operator=(const Matrix44 &m) { a.Set(m.a); b.Set(m.b); c.Set(m.c); d.Set(m.d); return *this; }

	void Identity();
	void Zero();
	void MakeScale(float x, float y, float z)	// our name
	{
		a.Set(x, 0.0f, 0.0f, 0.0f);
		b.Set(0.0f, y, 0.0f, 0.0f);
		c.Set(0.0f, 0.0f, z, 0.0f);
		d.Set(0.0f, 0.0f, 0.0f, 1.0f);
	}
	void MakeTranslate(float x, float y, float z)	// our name
	{
		a.Set(1.0f, 0.0f, 0.0f, 0.0f);
		b.Set(0.0f, 1.0f, 0.0f, 0.0f);
		c.Set(0.0f, 0.0f, 1.0f, 0.0f);
		d.Set(x, y, z, 1.0f);
	}
	void Set(const Matrix44 &m);
	// Our name. The exe has a copy that is not inlined at 0x00504DD0.
	void Transform(const Vector4 &in, Vector4 &out) const
	{
		out.x = a.x * in.x + b.x * in.y + c.x * in.z + d.x * in.w;
		out.y = a.y * in.x + b.y * in.y + c.y * in.z + d.y * in.w;
		out.z = a.z * in.x + b.z * in.y + c.z * in.z + d.z * in.w;
		out.w = a.w * in.x + b.w * in.y + c.w * in.z + d.w * in.w;
	}
	void Transpose();
	void FromMatrix34(const Matrix34 &m);
	void ToMatrix34(Matrix34 &m) const;
	Matrix44 &Dot(const Matrix44 &m);
	Matrix44 &Dot(const Matrix44 &m, const Matrix44 &n);
	void FastInverse(const Matrix44 &m);
	float Determinant() const;
	void Inverse();
	// The least squares solution of x * this = v. Our name, after the one in Matrix34.
	Vector4 SolveSVD(const Vector4 &v) const;
	Matrix44 &MakeRotX(float angle);
	Matrix44 &MakeRotY(float angle);
};

extern const Matrix44 M44_IDENTITY;                      // 0x006796F0, our name

#endif
