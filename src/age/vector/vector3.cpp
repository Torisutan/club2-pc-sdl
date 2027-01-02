// Names from the Midtown Madness 2 linker map.
#include "vector3.h"
#include "vector2.h"
#include "mathutil.h"
#include "core/output.h"
#include "vector/sumorder.h"


const Vector3 XAXIS(1.0f, 0.0f, 0.0f);                   // 0x006796B4
const Vector3 YAXIS(0.0f, 1.0f, 0.0f);                   // 0x006796C0
const Vector3 Vector3::One(1.0f, 1.0f, 1.0f);            // 0x006796D8
const Vector3 ORIGIN(0.0f, 0.0f, 0.0f);                  // 0x008600B0

// 0x006098F0
void Vector3::Print(const char *caption, bool newLine) const
{
	Printf("%s: %f,%f,%f", caption, x, y, z);
	if (newLine)
		Printf("\n");
}

// 0x00609930
bool Vector3::Approach(const Vector3 &goal, float rate, float seconds)
{
	bool x0 = ::Approach(x, goal.x, rate, seconds);
	bool y0 = ::Approach(y, goal.y, rate, seconds);
	bool z0 = ::Approach(z, goal.z, rate, seconds);
	return x0 && y0 && z0;
}

// 0x00609990
void Vector3::GetVector2(int axes, Vector2 &v) const
{
	switch (axes) {
	case 0:
		v.x = y;
		v.y = z;
		break;
	case 1:
		v.x = z;
		v.y = y;
		break;
	case 2:
		v.x = z;
		v.y = x;
		break;
	case 3:
		v.x = x;
		v.y = z;
		break;
	case 4:
		v.x = x;
		v.y = y;
		break;
	case 5:
		v.x = y;
		v.y = x;
		break;
	}
}

// 0x00609A20
void Vector3::RotateX(float angle)
{
	Unrounded sine = sin(angle);
	Unrounded cosine = cos(angle);
	float ty = Mul(y, cosine) - Mul(z, sine);
	z = z * (float)cosine + Mul(y, sine);
	y = ty;
}

// 0x00609A60
void Vector3::RotateY(float angle)
{
	Unrounded sine = sin(angle);
	Unrounded cosine = cos(angle);
	float tz = Mul(z, cosine) - Mul(x, sine);
	x = x * (float)cosine + Mul(z, sine);
	z = tz;
}

// 0x00609A90
void Vector3::RotateZ(float angle)
{
	Unrounded sine = sin(angle);
	Unrounded cosine = cos(angle);
	float tx = Mul(x, cosine) - Mul(y, sine);
	y = y * (float)cosine + Mul(x, sine);
	x = tx;
}

// 0x00609AC0
float Vector3::Angle(const Vector3 &v) const
{
	float mag = sqrtf(Length2() * v.Length2());
	if (mag == 0.0f)
		return 0.0f;

	float cosine = Dot132(*this, v) / mag;
	if (cosine > 0.9999999f)
		return 0.0f;
	if (cosine < -1.0f)
		return PI;
	return (float)Acos(cosine);
}

// 0x00609B80
void Vector3::FUN_00609b80(const Vector3 &v)
{
	float dot = DotProduct(v);
	if (dot <= 0.0f) {
		Add(v);
	} else {
		float mag2 = v.Length2();
		if (mag2 > dot)
			AddScaled(v, 1.0f - dot / mag2);
	}
}
