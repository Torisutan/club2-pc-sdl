#ifndef VECTOR_VECTOR3_H
#define VECTOR_VECTOR3_H

#include <float.h>
#include "vector/mathutil.h"

class Matrix34;
class Vector2;

// The rows of a 3x3 matrix.
inline float Det3x3(float ax, float ay, float az, float bx, float by, float bz, float cx, float cy, float cz)
{
	return ay * bz * cx + az * bx * cy + ax * by * cz
		- ax * bz * cy - ay * bx * cz - az * by * cx;
}

inline float Mag2(float x, float y, float z)
{
	return x * x + y * y + z * z;
}

// Our name.
inline float DotProduct(float ax, float ay, float az, float bx, float by, float bz)
{
	return ax * bx + ay * by + az * bz;
}

class Vector3 {
public:
	float x, y, z;

	Vector3() {}
	Vector3(float X, float Y, float Z) : x(X), y(Y), z(Z) {}
	Vector3(const Vector3 &v) : x(v.x), y(v.y), z(v.z) {}
	Vector3 &operator=(const Vector3 &v) = default;

	// Operators: OpenMM2, code/midtown2/vector7/vector3.h (GPL-3.0). % is the cross product.
	Vector3 operator-() const { return Vector3(-x, -y, -z); }
	Vector3 operator+(const Vector3 &v) const { return Vector3(x + v.x, y + v.y, z + v.z); }
	Vector3 operator-(const Vector3 &v) const { return Vector3(x - v.x, y - v.y, z - v.z); }
	Vector3 operator*(float s) const { return Vector3(x * s, y * s, z * s); }
	Vector3 operator%(const Vector3 &v) const { return Vector3(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x); }
	void operator+=(const Vector3 &v) { x += v.x; y += v.y; z += v.z; }

	bool operator==(const Vector3 &v) const { return x == v.x && y == v.y && z == v.z; }

	void Set(float s) { x = y = z = s; }
	void Set(float X, float Y, float Z) { x = X; y = Y; z = Z; }
	void Zero() { x = y = z = 0.0f; }
	float &operator[](int axis) { return (&x)[axis]; }
	void Set(const Vector3 &v) { x = v.x; y = v.y; z = v.z; }
	void Add(const Vector3 &v) { x += v.x; y += v.y; z += v.z; }
	void AddScalar(float s) { x += s; y += s; z += s; }	// our name
	void Add(const Vector3 &a, const Vector3 &b) { x = a.x + b.x; y = a.y + b.y; z = a.z + b.z; }
	void Average(const Vector3 &a, const Vector3 &b) { x = (a.x + b.x) * 0.5f; y = (a.y + b.y) * 0.5f; z = (a.z + b.z) * 0.5f; }
	void Subtract(const Vector3 &v) { x -= v.x; y -= v.y; z -= v.z; }
	void Subtract(const Vector3 &a, const Vector3 &b) { x = a.x - b.x; y = a.y - b.y; z = a.z - b.z; }
	void Negate() { x = -x; y = -y; z = -z; }
	void Negate(const Vector3 &v) { x = -v.x; y = -v.y; z = -v.z; }
	void Abs(const Vector3 &v) { x = fabsf(v.x); y = fabsf(v.y); z = fabsf(v.z); }
	void Scale(float s) { x *= s; y *= s; z *= s; }
	void Scale(const Vector3 &v, float s) { x = v.x * s; y = v.y * s; z = v.z * s; }
	void Multiply(const Vector3 &v) { x *= v.x; y *= v.y; z *= v.z; }
	void Multiply(const Vector3 &a, const Vector3 &b) { x = a.x * b.x; y = a.y * b.y; z = a.z * b.z; }
	void InvScale(float s) { Scale(1.0f / s); }
	void AddScaled(const Vector3 &v, float s) { x += v.x * s; y += v.y * s; z += v.z * s; }
	void AddScaled(const Vector3 &a, const Vector3 &b, float s) { x = a.x + b.x * s; y = a.y + b.y * s; z = a.z + b.z * s; }
	void SubtractScaled(const Vector3 &v, float s) { x -= v.x * s; y -= v.y * s; z -= v.z * s; }
	void SubtractScaled(const Vector3 &a, const Vector3 &b, float s) { x = a.x - b.x * s; y = a.y - b.y * s; z = a.z - b.z * s; }
	void Lerp(float t, const Vector3 &a, const Vector3 &b)	// not inlined at 0x0046E880
	{
		x = (b.x - a.x) * t + a.x;
		y = (b.y - a.y) * t + a.y;
		z = (b.z - a.z) * t + a.z;
	}
	void Cross(const Vector3 &a, const Vector3 &b)
	{
		x = a.y * b.z - a.z * b.y;
		y = a.z * b.x - a.x * b.z;
		z = a.x * b.y - a.y * b.x;
	}
	void Cross(const Vector3 &v)
	{
		float tx = y * v.z - z * v.y;
		float ty = z * v.x - x * v.z;
		z = x * v.y - y * v.x;
		x = tx;
		y = ty;
	}
	float FlatDot(const Vector3 &v) const { return x * v.x + z * v.z; }	// our name
	float CrossY(const Vector3 &v) const { return z * v.x - x * v.z; }
	float CrossZ(const Vector3 &v) const { return x * v.y - y * v.x; }
	void Dot(const Vector3 &v, const Matrix34 &m);
	void Dot(const Matrix34 &m);
	void Dot3x3(const Vector3 &v, const Matrix34 &m);
	void Dot3x3(const Matrix34 &m); // not inlined at 0x004D7EF0
	void Dot3x3Transpose(const Vector3 &v, const Matrix34 &m);
	void Dot3x3Transpose(const Matrix34 &m);
	void DotTranspose(const Vector3 &v, const Matrix34 &m);
	float Dot(const Vector3 &v) const { return z * v.z + y * v.y + x * v.x; }
	// Our name. The exe has dot products in two orders, so there was a second method. The copies of Matrix34::UnTransform use this one.
	float DotProduct(const Vector3 &v) const { return ::DotProduct(x, y, z, v.x, v.y, v.z); }
	float Mag2() const { return z * z + y * y + x * x; }
	// Our names. The same for squares: the exe has them in both orders too.
	float Length2() const { return ::DotProduct(x, y, z, x, y, z); }
	float Length() const { return sqrtf(Length2()); }
	float Mag() const { return sqrtf(Mag2()); }
	float Dist2(const Vector3 &v) const	// not inlined at 0x0046E850
	{
		float dx = x - v.x;
		float dy = y - v.y;
		float dz = z - v.z;
		return dz * dz + dy * dy + dx * dx;
	}
	float Dist(const Vector3 &v) const
	{
		float dx = x - v.x;
		float dy = y - v.y;
		float dz = z - v.z;
		return sqrtf(dz * dz + dy * dy + dx * dx);
	}
	float FlatDist2(const Vector3 &v) const
	{
		float dx = x - v.x;
		float dz = z - v.z;
		return dx * dx + dz * dz;
	}
	float FlatDist(const Vector3 &v) const { return sqrtf(FlatDist2(v)); }
	float InvLength() const { float length2 = Length2(); return length2 != 0.0f ? 1.0f / sqrtf(length2) : 0.0f; }	// our name
	float InvMag() const { float mag2 = Mag2(); return mag2 != 0.0f ? 1.0f / sqrtf(mag2) : 0.0f; }
	void Normalize() { Scale(InvLength()); }
	void Normalize(const Vector3 &v) { Scale(v, v.InvLength()); }
	bool IsZero() const	// not inlined at 0x004D7E70
	{
		if (x == 0.0f && y == 0.0f && z == 0.0f)
			return true;
		return false;
	}
	bool IsNonZero() const
	{
		if (x != 0.0f || y != 0.0f || z != 0.0f)
			return true;
		return false;
	}
	// Our name. FLT_MAX stands for infinity. The exe has a copy that is not inlined at 0x0058E700.
	void Invert(const Vector3 &v)
	{
		x = v.x != 0.0f ? 1.0f / v.x : FLT_MAX;
		y = v.y != 0.0f ? 1.0f / v.y : FLT_MAX;
		z = v.z != 0.0f ? 1.0f / v.z : FLT_MAX;
	}

	// Our name, not inlined at 0x00580950.
	void Clamp(float low, float high)	// not inlined at 0x00580950
	{
		x = ::Clamp(x, low, high);
		y = ::Clamp(y, low, high);
		z = ::Clamp(z, low, high);
	}

	// The next two have our names.
	void Divide(const Vector3 &v) { x /= v.x; y /= v.y; z /= v.z; }
	void TakeMax(const Vector3 &v)
	{
		if (v.x > x)
			x = v.x;
		if (v.y > y)
			y = v.y;
		if (v.z > z)
			z = v.z;
	}

	bool Approach(const Vector3 &goal, float rate, float seconds);
	void GetVector2(int axes, Vector2 &v) const;
	void RotateX(float angle);
	void RotateY(float angle);
	void RotateZ(float angle);
	float Angle(const Vector3 &v) const;
	void FUN_00609b80(const Vector3 &v);
	void Print(const char *caption, bool newLine) const;

	static const Vector3 One;	// 1, 1, 1. Our name.
};

// The names are ours.
extern const Vector3 ORIGIN;	// 0, 0, 0
extern const Vector3 XAXIS;	// 0x006796B4
extern const Vector3 YAXIS;

#endif
