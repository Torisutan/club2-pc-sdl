#ifndef VECTOR_MATHUTIL_H
#define VECTOR_MATHUTIL_H

#include <math.h>

// The file name is ours, and so are all names but Approach.

#define PI 3.1415927f
#define MPH 0.44704f	// in m/s

inline float Min(float a, float b)
{
	return a < b ? a : b;
}

inline float Max(float a, float b)
{
	return a > b ? a : b;
}

inline int Min(int a, int b)
{
	return a < b ? a : b;
}

inline int Max(int a, int b)
{
	return a > b ? a : b;
}

inline float Min(float a, float b, float c)
{
	if (a < b)
		return c < a ? c : a;
	return c < b ? c : b;
}

inline float Max(float a, float b, float c)
{
	if (a > b)
		return c > a ? c : a;
	return c > b ? c : b;
}

inline float Clamp(float a, float low, float high)
{
	return a < low ? low : a > high ? high : a;
}

inline int Clamp(int a, int low, int high)
{
	return a < low ? low : a > high ? high : a;
}

// The exe has a copy that is not inlined at 0x004214F0.
inline float Abs(float a)
{
	return a < 0.0f ? -a : a;
}

// The result of a function of the C library that is not rounded before it is used: what is made of it is rounded once. Our name.
typedef double Unrounded;

// The library of the original works these out from rounded steps; that of today gives another last bit. Our names.
inline Unrounded Asin(float x)
{
	return atan2(x, sqrtf((1.0f + x) * (1.0f - x)));
}

inline Unrounded Acos(float x)
{
	return atan2(sqrtf((1.0f + x) * (1.0f - x)), x);
}

// 1 - cos(x), rounded as from a cosine of 64 bits: of a small angle little else is left. Our name.
inline float OneMinusCos(float x)
{
	double cosine = cos(x);
	if (cosine < 0.5)
		return (float)(1.0 - cosine);
	double half = sin(x * 0.5);
	return (float)ldexp(floor(ldexp(2.0 * half * half, 64) + 0.5), -64);
}

inline Unrounded Exp(float x)
{
	return pow(2.0, (float)(x * 1.4426950408889634));
}

inline float Mul(Unrounded a, Unrounded b)
{
	return (float)(a * b);
}

inline float Lerp(float t, float a, float b)
{
	return a + (b - a) * t;
}

inline float Sign(float a)
{
	return a > 0.0f ? 1.0f : a < 0.0f ? -1.0f : 0.0f;
}

// Compares the sign bits. Our name.
inline bool SameSign(float a, float b)
{
	return ((*(int *)&a ^ *(int *)&b) & 0x80000000) == 0;
}

inline float Mag(float x, float y)
{
	return sqrtf(x * x + y * y);
}

// Brings value back between low and high, like an angle. The exe has a copy that is not inlined at 0x004263E0.
inline float Wrap(float value, float low, float high)
{
	if (high < low)
		return value;
	if (high == low)
		return low;
	if (value < low)
		return high - fmodf(low - value, high - low);
	if (value > high)
		return fmodf(value - high, high - low) + low;
	return value;
}

// Moves value towards goal. Returns whether it got there. The exe has a copy that is not inlined at 0x0046A310.
inline bool Approach(float &value, float goal, float rate, float seconds)
{
	if (value < goal) {
		value += rate * seconds;
		if (value > goal)
			value = goal;
	} else if (value > goal) {
		value -= rate * seconds;
		if (value < goal)
			value = goal;
	}
	return value == goal;
}

// From 0 to 1 while t goes from 0 to 1. The exe has copies that are not inlined: EaseInOut at 0x00438310,
// EaseOut at 0x004484B0 and EaseIn at 0x00460650.
inline float EaseInOut(float t)
{
	return t > 0.0f ? t < 1.0f ? OneMinusCos(t * PI) * 0.5f : 1.0f : 0.0f;
}

inline Unrounded EaseOut(float t)
{
	return t > 0.0f ? t < 1.0f ? (Unrounded)sin(t * (PI / 2)) : 1.0f : 0.0f;
}

inline float EaseIn(float t)
{
	return t > 0.0f ? t < 1.0f ? OneMinusCos(t * (PI / 2)) : 1.0f : 0.0f;
}

// From 0 to 1 and back while t goes from 0 to 1. Not inlined at 0x00445590.
inline float EaseInOutAndBack(float t)
{
	return t > 0.0f && t < 1.0f ? (1.0f - (float)cos(t * (2 * PI))) * 0.5f : 0.0f;
}

// Where a is between low and high, from 0 to 1. The exe has a copy that is not inlined at 0x0046E810.
inline float Ramp(float a, float low, float high)
{
	return a <= low ? 0.0f : a >= high ? 1.0f : (a - low) / (high - low);
}

#endif
