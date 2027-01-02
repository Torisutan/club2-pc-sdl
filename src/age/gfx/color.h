// The file name and PackColor are ours.
#ifndef GFX_COLOR_H
#define GFX_COLOR_H

#include "vector/vector4.h"

// A part outside of 0 to 1 wraps around, as the blinking of hudDamage::Draw needs. Therefore through int: straight to a byte it would be undefined.

// Makes a 32 bit color, with the alpha in the highest byte. The exe has a copy that is not inlined at 0x0044F8B0.
inline unsigned int PackColor(const Vector4 &color)
{
	return (((unsigned char)(int)(color.w * 255.0f) << 8 | (unsigned char)(int)(color.x * 255.0f)) << 8 | (unsigned char)(int)(color.y * 255.0f)) << 8 |
		(unsigned char)(int)(color.z * 255.0f);
}

// The same with an alpha of 1. The exe has a copy that is not inlined at 0x0045C9F0.
inline unsigned int PackColor(const Vector3 &color)
{
	return ((0xffffff00 | (unsigned char)(int)(color.x * 255.0f)) << 8 | (unsigned char)(int)(color.y * 255.0f)) << 8 | (unsigned char)(int)(color.z * 255.0f);
}

// The exe has a copy that is not inlined at 0x00420C20.
inline unsigned int PackColor(float red, float green, float blue)
{
	return ((0xffffff00 | (unsigned char)(int)(red * 255.0f)) << 8 | (unsigned char)(int)(green * 255.0f)) << 8 | (unsigned char)(int)(blue * 255.0f);
}

// Each is 0 to 255.
inline unsigned int PackColor(int red, int green, int blue, int alpha)
{
	return ((alpha << 8 | red) << 8 | green) << 8 | blue;
}

// The same with parts from 0 to 255. Our name. The exe has a copy that is not inlined at 0x00442E20.
inline unsigned int PackColor255(const Vector4 &color)
{
	return PackColor((unsigned char)(int)color.x, (unsigned char)(int)color.y, (unsigned char)(int)color.z, (unsigned char)(int)color.w);
}

// Each is 0 to 1. The exe has a copy that is not inlined at 0x004016F0. It goes through the one above:
// where the nesting is deep the compiler calls it for that reason.
inline unsigned int PackColor(float red, float green, float blue, float alpha)
{
	return PackColor((unsigned char)(int)(red * 255.0f), (unsigned char)(int)(green * 255.0f), (unsigned char)(int)(blue * 255.0f), (unsigned char)(int)(alpha * 255.0f));
}

#endif
