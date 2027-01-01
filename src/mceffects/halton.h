// The class name and GetNum are in the exe, the other names are ours.
#ifndef MCEFFECTS_HALTON_H
#define MCEFFECTS_HALTON_H

class Vector2;
class Vector3;

// A Halton sequence: numbers from 0 to 1 that fill the range evenly.
class rtHalton {
public:
	rtHalton() { Init(1, 11); }

	// Starts at the number with this index. Base: a prime.
	void Init(int index, int base);                      // 0x00515100
	float GetNum();                                      // 0x00515160

private:
	float Value;                                         // +0x00
	float InvBase;                                       // +0x04
};

// Turns two numbers from 0 to 1 into a point of the unit circle. All points are equally likely.
void SampleDisk(float u, float v, Vector2 &point);       // 0x005151F0
// The same for a point of the unit sphere.
void SampleSphere(float u, float v, Vector3 &point);     // 0x00515220

// Random numbers after Park and Miller, mixed with a table ("ran1" of Numerical Recipes).
class rtRandom {
public:
	enum { NumShuffled = 32 };

	rtRandom();                                          // 0x00515270

private:
	int Seed;                                            // +0x00
	int Last;                                            // +0x04
	int Shuffled[NumShuffled];                           // +0x08
};

#endif
