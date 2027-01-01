// Slerp and Multiply are named in the Midtown Madness 2 linker map; the other names are ours.
#include "quaternion.h"
#include "matrix34.h"
#include "geometry.h"


// 0x0060CCD0
void Quaternion::Normalize()
{
	Scale(InvMag());
}

// 0x0060CD40
void Quaternion::Slerp(float t, const Quaternion &p, const Quaternion &q)
{
	float angle = p.Angle(q) * 0.5f;
	float sine = (float)sin(angle);
	if (sine != 0.0f) {
		float inv = 1.0f / sine;
		Quaternion from = p;

		float toAngle = t * angle;
		float s = (float)sin(angle - toAngle) * inv;
		float r = (float)sin(toAngle) * inv;
		x = from.x * s + q.x * r;
		y = from.y * s + q.y * r;
		z = from.z * s + q.z * r;
		w = from.w * s + q.w * r;
		Normalize();
	} else {
		Set(p);
	}
}

// 0x0060CE30
void Quaternion::FromRotation(const Vector3 &axis, float angle)
{
	angle *= 0.5f;
	Unrounded sine = sin(angle);
	Set(axis.x * (float)sine, axis.y * (float)sine, Mul(axis.z, sine), (float)cos(angle));
}

// 0x0060CE70
void Quaternion::FromMatrix34(const Matrix34 &m)
{
	float trace = m.a.x + m.b.y + m.c.z;
	float s;

	switch (FUN_0060fb20(trace, m.a.x, m.b.y, m.c.z)) {
	case 0:
		w = sqrtf(trace + 1.0f) * 0.5f;
		s = 0.25f / w;
		x = (m.b.z - m.c.y) * s;
		y = (m.c.x - m.a.z) * s;
		z = (m.a.y - m.b.x) * s;
		break;
	case 1:
		x = sqrtf(m.a.x + m.a.x - trace + 1.0f) * 0.5f;
		s = 0.25f / x;
		w = (m.b.z - m.c.y) * s;
		y = (m.b.x + m.a.y) * s;
		z = (m.c.x + m.a.z) * s;
		break;
	case 2:
		y = sqrtf(m.b.y + m.b.y - trace + 1.0f) * 0.5f;
		s = 0.25f / y;
		w = (m.c.x - m.a.z) * s;
		x = (m.b.x + m.a.y) * s;
		z = (m.c.y + m.b.z) * s;
		break;
	case 3:
		z = sqrtf(m.c.z + m.c.z - trace + 1.0f) * 0.5f;
		s = 0.25f / z;
		w = (m.a.y - m.b.x) * s;
		x = (m.c.x + m.a.z) * s;
		y = (m.c.y + m.b.z) * s;
		break;
	}
}

// 0x0060CFE0
void Quaternion::Multiply(const Quaternion &p, const Quaternion &q)
{
	w = p.w * q.w - p.x * q.x - p.y * q.y - p.z * q.z;
	x = p.x * q.w + p.w * q.x + p.y * q.z - p.z * q.y;
	y = p.y * q.w + p.z * q.x + p.w * q.y - p.x * q.z;
	z = p.z * q.w + p.w * q.z + p.x * q.y - p.y * q.x;
}

// 0x0060D070
void Quaternion::Multiply(const Quaternion &q)
{
	float tw = w * q.w - x * q.x - y * q.y - z * q.z;
	float tx = w * q.x + x * q.w + y * q.z - z * q.y;
	float ty = w * q.y + y * q.w + z * q.x - x * q.z;
	z = w * q.z + x * q.y + z * q.w - y * q.x;
	w = tw;
	x = tx;
	y = ty;
}

// 0x0060D100
void Quaternion::PreMultiply(const Quaternion &q)
{
	float tw = w * q.w - x * q.x - y * q.y - z * q.z;
	float tx = w * q.x + x * q.w + z * q.y - y * q.z;
	float ty = w * q.y + x * q.z + y * q.w - z * q.x;
	z = w * q.z + z * q.w + y * q.x - x * q.y;
	w = tw;
	x = tx;
	y = ty;
}

// 0x0060D190
void Quaternion::Transform(const Vector3 &v, Vector3 &out) const
{
	out.Set(x, y, z);
	out.Scale((v.x * x + v.y * y + v.z * z) * 2.0f);
	out.AddScaled(v, w * w * 2.0f - 1.0f);

	Vector3 cross;
	cross.Set(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
	out.AddScaled(cross, w * 2.0f);
}

// 0x0060D280
void Quaternion::InverseTransform(const Vector3 &v, Vector3 &out) const
{
	out.Set(x, y, z);
	out.Scale((v.x * x + v.y * y + v.z * z) * 2.0f);
	out.AddScaled(v, w * w * 2.0f - 1.0f);

	Vector3 cross;
	cross.Set(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
	out.SubtractScaled(cross, w * 2.0f);
}

// 0x0060D370
void Quaternion::Transform(Vector3 &v) const
{
	Vector3 t;
	t.Set(v);
	Transform(t, v);
}

// 0x0060D3A0
void Quaternion::InverseTransform(Vector3 &v) const
{
	Vector3 t;
	t.Set(v);
	InverseTransform(t, v);
}

// The length of the vector is the angle.
// 0x0060D3D0
void Quaternion::FromRotation(const Vector3 &rotation)
{
	Vector3 axis;
	axis.Set(rotation);
	float mag2 = axis.x * axis.x + (axis.z * axis.z + axis.y * axis.y);
	if (mag2 > 0.0f) {
		float mag = sqrtf(mag2);
		axis.Scale(1.0f / mag);
		FromRotation(axis, mag);
	} else {
		Identity();
	}
}
