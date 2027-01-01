#ifndef VECTOR_VECTOR2_H
#define VECTOR_VECTOR2_H

#include <math.h>

class Vector2 {
public:
	float x, y;

	Vector2() {}
	Vector2(float X, float Y) : x(X), y(Y) {}

	void Set(float X, float Y) { x = X; y = Y; }
	void Set(const Vector2 &v) { x = v.x; y = v.y; }
	void Zero() { x = y = 0.0f; }
	void Subtract(const Vector2 &v) { x -= v.x; y -= v.y; }
	void Subtract(const Vector2 &a, const Vector2 &b) { x = a.x - b.x; y = a.y - b.y; }
	void Average(const Vector2 &a, const Vector2 &b) { x = (a.x + b.x) * 0.5f; y = (a.y + b.y) * 0.5f; }
	float Dist2(const Vector2 &v) const
	{
		float dx = x - v.x;
		float dy = y - v.y;
		return dx * dx + dy * dy;
	}
	float Dist(const Vector2 &v) const { return sqrtf(Dist2(v)); }
	void Scale(float s) { x *= s; y *= s; }
	void Scale(const Vector2 &v, float s) { x = v.x * s; y = v.y * s; }
	void Add(const Vector2 &v) { x += v.x; y += v.y; }
	void Add(const Vector2 &a, const Vector2 &b) { x = a.x + b.x; y = a.y + b.y; }
	void AddScaled(const Vector2 &v, float s) { x += v.x * s; y += v.y * s; }
	void AddScaled(const Vector2 &a, const Vector2 &b, float s) { x = a.x + b.x * s; y = a.y + b.y * s; }
	float Dot(const Vector2 &v) const { return x * v.x + y * v.y; }
	float Mag2() const { return x * x + y * y; }
	float Mag() const { return sqrtf(Mag2()); }
	// 0 for no vector.
	float InvMag() const
	{
		float mag2 = Mag2();
		return mag2 != 0.0f ? 1.0f / sqrtf(mag2) : 0.0f;
	}
	void Normalize() { Scale(InvMag()); }                // the exe has a copy that is not inlined at 0x0040BC00
	void Lerp(float t, const Vector2 &a, const Vector2 &b)
	{
		x = (b.x - a.x) * t + a.x;
		y = (b.y - a.y) * t + a.y;
	}
	void Print(const char *caption) const;
};

#endif
