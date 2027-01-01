// rtHalton::GetNum is named in the exe, the file name and the other names are ours.
#include "mceffects/halton.h"

#include "core/output.h"
#include "vector/vector2.h"
#include "vector/vector3.h"


// 0x00515100
void rtHalton::Init(int index, int base)
{
	float digit = InvBase = 1.0f / (float)base;
	Value = 0.0f;
	while (index > 0) {
		Value += (float)(index % base) * digit;
		index /= base;
		digit *= InvBase;
	}
}

// 0x00515160
float rtHalton::GetNum()
{
	float rest = 0.9999999f - Value;
	if (rest <= 0.0f) {
		Errorf("rtHalton::GetNum()- Numerical problem");
		rest = 0.1f;
	}
	if (InvBase < rest) {
		Value += InvBase;
	} else {
		float last, digit = InvBase;
		do {
			last = digit;
			digit *= InvBase;
		} while (digit >= rest);
		Value += last + digit - 1.0f;
	}
	return Value;
}

// 0x005151F0
void SampleDisk(float u, float v, Vector2 &point)
{
	float angle = u * (PI * 2.0f);
	float radius = sqrtf(v);
	point.x = cosf(angle) * radius;
	point.y = sinf(angle) * radius;
}

// 0x00515220
void SampleSphere(float u, float v, Vector3 &point)
{
	float angle = u * (PI * 2.0f);
	float radius = sqrtf((1.0f - v) * v);
	point.x = cosf(angle) * radius * 2.0f;
	point.y = 1.0f - v * 2.0f;
	point.z = sinf(angle) * radius * 2.0f;
}

// 0x00515270
rtRandom::rtRandom()
{
	Seed = 1;
	Last = 0;
	for (int i = NumShuffled + 7; i >= 0; i--) {
		int k = Seed / 127773;
		Seed = 16807 * (Seed - k * 127773) - 2836 * k;
		if (Seed < 0)
			Seed += 0x7fffffff;
		if (i < NumShuffled)
			Shuffled[i] = Seed;
	}
	Last = Shuffled[0];
}
