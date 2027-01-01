#ifndef VECTOR_VECTOR4_H
#define VECTOR_VECTOR4_H

#include "vector/vector3.h"

class Matrix44;

class Vector4 {
public:
	float x, y, z, w;

	Vector4() {}
	Vector4(float X, float Y, float Z, float W) : x(X), y(Y), z(Z), w(W) {}
	Vector4(const Vector4 &v) : x(v.x), y(v.y), z(v.z), w(v.w) {}

	void Set(float X, float Y, float Z, float W) { x = X; y = Y; z = Z; w = W; }
	void Set(const Vector4 &v) { x = v.x; y = v.y; z = v.z; w = v.w; }
	void Set(const Vector3 &v, float W) { x = v.x; y = v.y; z = v.z; w = W; }
	void Set(float s) { x = y = z = w = s; }
	void Zero() { x = y = z = w = 0.0f; }
	bool IsEqual(const Vector4 &v) const { return x == v.x && y == v.y && z == v.z && w == v.w; }
	void Add(const Vector4 &v) { x += v.x; y += v.y; z += v.z; w += v.w; }
	void Add(const Vector4 &a, const Vector4 &b) { x = a.x + b.x; y = a.y + b.y; z = a.z + b.z; w = a.w + b.w; }
	void Scale(float s) { x *= s; y *= s; z *= s; w *= s; }
	void Multiply(const Vector4 &v) { x *= v.x; y *= v.y; z *= v.z; w *= v.w; }
	void Scale(const Vector4 &v, float s) { x = v.x * s; y = v.y * s; z = v.z * s; w = v.w * s; }
	void Lerp(float t, const Vector4 &a, const Vector4 &b)
	{
		x = (b.x - a.x) * t + a.x;
		y = (b.y - a.y) * t + a.y;
		z = (b.z - a.z) * t + a.z;
		w = (b.w - a.w) * t + a.w;
	}
	float Dot(const Vector4 &v) const { return x * v.x + y * v.y + z * v.z + w * v.w; }
	void SubtractScaled(const Vector4 &v, float s) { x -= v.x * s; y -= v.y * s; z -= v.z * s; w -= v.w * s; }
	float Mag3Squared() const { return Mag2(x, y, z); }	// without w, our name
	// These three use only x, y and z, and set w to 1. Our names. The exe has a copy of Normalize3 that is not inlined at 0x00457330.
	float InvMag3() const { float mag2 = Mag2(x, y, z); return mag2 != 0.0f ? 1.0f / sqrtf(mag2) : 0.0f; }
	void Scale3(float s) { x *= s; y *= s; z *= s; w = 1.0f; }
	void Normalize3() { Scale3(InvMag3()); }
	void Cross3(const Vector4 &a, const Vector4 &b)
	{
		float tx = a.y * b.z - a.z * b.y;
		float ty = a.z * b.x - a.x * b.z;
		z = a.x * b.y - a.y * b.x;
		x = tx;
		y = ty;
		w = 1.0f;
	}
	Vector4 &Dot(const Vector4 &v, const Matrix44 &m);
	// A plane: the normal in x, y, z and its product with a point on the plane in w.
	void ComputePlane(const Vector3 &a, const Vector3 &b, const Vector3 &c);
	void ComputePlane(const Vector3 &point, const Vector3 &normal);
};

extern const Vector4 ORIGIN4;	// 0x008600BC, all 0. Our name.

#endif
