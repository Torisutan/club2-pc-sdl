// The names are ours. OpenMM2 has no equivalent.
#ifndef MCAI_STEERSPHERE_H
#define MCAI_STEERSPHERE_H

#include "vector/vector2.h"

// Where to drive through: a place on the ground with a direction and the room to each side.
class aiSteerPlace {
public:
	aiSteerPlace()
	{
		Center.Zero();
		Direction.Set(1.0f, 0.0f);
		LeftRadius = 0.0f;
		RightRadius = 0.0f;
	}
	~aiSteerPlace() {}

	void Clear()
	{
		Center.Zero();
		Direction.Set(1.0f, 0.0f);
		LeftRadius = 0.0f;
		RightRadius = 0.0f;
	}
	void Set(const Vector2 &center, float radius)
	{
		Center = center;
		Direction.Set(1.0f, 0.0f);
		LeftRadius = radius;
		RightRadius = radius;
	}

	void Set(const Vector2 &center, const Vector2 &direction, float leftRadius, float rightRadius)
	{
		Center.Set(center);
		Direction.Set(direction);
		LeftRadius = leftRadius;
		RightRadius = rightRadius;
	}

	Vector2 Center;                                      // +0x00, x and z
	Vector2 Direction;                                   // +0x08
	float LeftRadius;                                    // +0x10
	float RightRadius;                                   // +0x14
};

// A speed in one byte, in m/s. Less than 0 is no speed.
inline char PackSpeed(float speed)
{
	if (speed >= 0.0f) {
		int value = (int)speed;
		return (char)(value < 127 ? value : 127);
	}
	return -1;
}

// One of the places that an opponent drives through.
class aiSteerSphere {
public:
	aiSteerSphere() { Clear(); }

	void Clear();
	void Set(const aiSteerPlace &place, float speed, bool unknown19, unsigned char type);
	void Set(const Vector2 &center, float radius, float speed, bool unknown19, int type);
	void Copy(const aiSteerSphere &sphere);

	aiSteerPlace GetPlace() const { return Place; }
	float GetSpeed() const { return Speed >= 0 ? (float)Speed : -1.0f; }
	bool GetUnknown19() const { return Unknown19 != 0; }
	bool GetUnknown1B() const { return Unknown1B != 0; }

	aiSteerPlace Place;                                  // +0x00
	char Speed;                                          // +0x18
	char Unknown19;                                      // +0x19
	unsigned char Type;                                  // +0x1A, 1 on a road, 2 on a shortcut, 3 on an intersection
	char Unknown1B;                                      // +0x1B
};

#endif
