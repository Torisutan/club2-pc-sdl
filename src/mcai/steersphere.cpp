#include "mcai/steersphere.h"


// 0x004B5030
void aiSteerSphere::Set(const aiSteerPlace &place, float speed, bool unknown19, unsigned char type)
{
	Place = place;
	Unknown19 = unknown19;
	Type = type;
	Speed = PackSpeed(speed);
	Unknown1B = 0;
}

// 0x004B5090
void aiSteerSphere::Set(const Vector2 &center, float radius, float speed, bool unknown19, int type)
{
	Place.Set(center, radius);
	Unknown19 = unknown19;
	Type = (unsigned char)type;
	Speed = PackSpeed(speed);
	Unknown1B = 0;
}

// 0x004B5110
void aiSteerSphere::Copy(const aiSteerSphere &sphere)
{
	Place = sphere.Place;
	Speed = PackSpeed(sphere.GetSpeed());
	Unknown19 = sphere.GetUnknown19();
	Type = sphere.Type;
	Unknown1B = sphere.GetUnknown1B();
}

// 0x004B5180
void aiSteerSphere::Clear()
{
	Place.Clear();
	Speed = -1;
	Unknown19 = 0;
	Type = 0;
	Unknown1B = 0;
}
