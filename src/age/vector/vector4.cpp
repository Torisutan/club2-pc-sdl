// Name: ComputePlane in OpenMM2, code/midtown2/vector7/vector4.h (GPL-3.0).
#include "vector/vector4.h"
#include "vector/vector3.h"


const Vector4 ORIGIN4(0.0f, 0.0f, 0.0f, 0.0f);           // 0x008600BC

// 0x00611B60
void Vector4::ComputePlane(const Vector3 &a, const Vector3 &b, const Vector3 &c)
{
	Vector3 ab, ac, normal;
	ab.Subtract(b, a);
	ac.Subtract(c, a);
	normal.Cross(ab, ac);
	normal.Normalize();
	Set(normal.x, normal.y, normal.z, a.DotProduct(normal));
}

// 0x00611C20
void Vector4::ComputePlane(const Vector3 &point, const Vector3 &normal)
{
	x = normal.x;
	y = normal.y;
	z = normal.z;
	w = 0.0f;
	w = x * point.x + y * point.y + z * point.z;
}
