// The file name is ours.
#include "vector3.h"


// Packs -1..1 into 16 bits.
// 0x0060D470
unsigned short PackFraction16(float value)
{
	int i = (int)(value * 32768.0f + 32768.5f);
	if (i < 0)
		return 0;
	if (i > 0xffff)
		return 0xffff;
	return (unsigned short)i;
}

// Packs an angle into 11 bits.
// 0x0060D4A0
int PackAngle11(float angle)
{
	int i = (int)(1024.0f - 1024.0f * (angle * (1.0f / PI)));
	if (i < 0)
		return 0;
	if (i > 0x7ff)
		return 0x7ff;
	return i;
}

// Packs an angle into 10 bits.
// 0x0060D4D0
int PackAngle10(float angle)
{
	int i = (int)(512.0f - 512.0f * (angle * (1.0f / PI)));
	if (i < 0)
		return 0;
	if (i > 0x3ff)
		return 0x3ff;
	return i;
}

// 0x0060D500
int PackAngles(const Vector3 &angles)
{
	return ((PackAngle10(angles.z) << 11 | PackAngle11(angles.y)) << 11) | PackAngle11(angles.x);
}
