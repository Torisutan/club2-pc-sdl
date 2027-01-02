#ifndef VECTOR_QUATERNION_H
#define VECTOR_QUATERNION_H

#include "vector/vector3.h"

class Matrix34;

inline float Mag2(float x, float y, float z, float w)
{
	return x * x + y * y + z * z + w * w;
}

class Quaternion {
public:
	float x, y, z, w;

	void Set(float X, float Y, float Z, float W) { x = X; y = Y; z = Z; w = W; }
	void Set(const Quaternion &q) { x = q.x; y = q.y; z = q.z; w = q.w; }
	void Zero() { Set(0.0f, 0.0f, 0.0f, 0.0f); }
	void Identity() { Set(0.0f, 0.0f, 0.0f, 1.0f); }
	void Conjugate(const Quaternion &q) { x = -q.x; y = -q.y; z = -q.z; w = q.w; }
	void Conjugate() { x = -x; y = -y; z = -z; }
	void Scale(float s) { x *= s; y *= s; z *= s; w *= s; }
	float Mag2() const { return ::Mag2(x, y, z, w); }
	float InvMag() const { float mag2 = Mag2(); return mag2 != 0.0f ? 1.0f / sqrtf(mag2) : 0.0f; }

	void Negate() { x = -x; y = -y; z = -z; w = -w; }
	float Dot(const Quaternion &q) const { return z * q.z + y * q.y + x * q.x + w * q.w; }
	float Angle(const Quaternion &q) const	// not inlined at 0x00468720
	{
		float cosine = Dot(q);
		if (cosine <= -1.0f || cosine >= 1.0f)
			return 0.0f;
		return 2.0f * (float)Acos(fabsf(cosine));
	}
	float GetAngle() const	// our name, not inlined at 0x0059A5D0
	{
		if (w > -1.0f) {
			if (w < 1.0f)
				return 2.0f * (float)Acos(w);
			return 0.0f;
		}
		return PI;
	}
	void FromUnitAxisAngle(const Vector3 &axis, float angle)	// our name
	{
		angle *= 0.5f;
		Unrounded sine = sin(angle);
		x = Mul(axis.x, sine);
		y = Mul(axis.y, sine);
		z = Mul(axis.z, sine);
		w = (float)cos(angle);
	}
	void MakeClosest(const Quaternion &q) { if (Dot(q) < 0.0f) Negate(); }	// our name, not inlined at 0x00596A80
	void Normalize();
	void Slerp(float t, const Quaternion &p, const Quaternion &q);
	void FromRotation(const Vector3 &axis, float angle);
	void FromMatrix34(const Matrix34 &m);
	void Multiply(const Quaternion &p, const Quaternion &q);
	void Multiply(const Quaternion &q);
	void PreMultiply(const Quaternion &q);
	void Transform(const Vector3 &v, Vector3 &out) const;
	void InverseTransform(const Vector3 &v, Vector3 &out) const;
	void Transform(Vector3 &v) const;
	void InverseTransform(Vector3 &v) const;
	void FromRotation(const Vector3 &rotation);
};

#endif
