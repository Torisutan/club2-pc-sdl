// The file name is ours.
#include "vector3.h"


// Packs -1..1 into 16 bits.
// 0x0060D470
unsigned short FUN_0060d470(float value)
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
int FUN_0060d4a0(float angle)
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
int FUN_0060d4d0(float angle)
{
	int i = (int)(512.0f - 512.0f * (angle * (1.0f / PI)));
	if (i < 0)
		return 0;
	if (i > 0x3ff)
		return 0x3ff;
	return i;
}

// 0x0060D500
int FUN_0060d500(const Vector3 &angles)
{
	return ((FUN_0060d4d0(angles.z) << 11 | FUN_0060d4a0(angles.y)) << 11) | FUN_0060d4a0(angles.x);
}
