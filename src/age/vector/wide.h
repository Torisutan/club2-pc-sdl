#ifndef VECTOR_WIDE_H
#define VECTOR_WIDE_H

#include "vector/vector3.h"

// A result as the retail program keeps it in a register of the x87: with the 24 bits of a float, but not limited to its exponents. Below
// 1.2e-38 a float has fewer bits, so what is rounded to it at each step comes out differently from what is rounded once, when it is stored.
// For the calculations where that shows: bodies that come to rest. The names are ours.
class Wide {
public:
	Wide(float value) : Value(value) {}

	Wide operator*(Wide b) const { return Wide(Value * b.Value); }
	Wide operator+(Wide b) const { return Wide(Value + b.Value); }
	Wide operator-() const { return Wide(-Value); }
	bool operator<(Wide b) const { return Value < b.Value; }
	bool operator>(Wide b) const { return Value > b.Value; }
	Wide Abs() const { return Wide(fabs(Value)); }
	float Store() const { return (float)Value; }

private:
	explicit Wide(double value)
	{
		// The factor is a power of 2: it moves small numbers to where a float has all its bits.
		const double scale = 1.6069380442589903e60;	// 2 to the power of 200
		if (fabs(value) < 1.1754943508222875e-38)
			Value = (float)(value * scale) * (1.0 / scale);
		else
			Value = (float)value;
	}

	double Value;
};

inline Wide WideDot(const Vector3 &a, const Vector3 &b)
{
	return Wide(a.z) * b.z + Wide(a.y) * b.y + Wide(a.x) * b.x;
}

inline void WideAdd(Vector3 &v, const Vector3 &a)
{
	v.Set((Wide(v.x) + a.x).Store(), (Wide(v.y) + a.y).Store(), (Wide(v.z) + a.z).Store());
}

inline void WideScale(Vector3 &v, const Vector3 &a, Wide s)
{
	v.Set((s * a.x).Store(), (s * a.y).Store(), (s * a.z).Store());
}

inline void WideAddScaled(Vector3 &v, const Vector3 &a, Wide s)
{
	v.Set((s * a.x + v.x).Store(), (s * a.y + v.y).Store(), (s * a.z + v.z).Store());
}

#endif
