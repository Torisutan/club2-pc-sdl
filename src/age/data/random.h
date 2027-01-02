#ifndef DATA_RANDOM_H
#define DATA_RANDOM_H

// irand and frand are names from the Midtown Madness 2 linker map, where they are global functions. The class, Random and
// the file name are ours.
class datRandom {
public:
	datRandom(int seed = 1) : Seed(seed) {}

	void SetSeed(int seed) { Seed = seed; }

	// 0 to 32767
	int irand()
	{
		Seed = (int)((unsigned int)Seed * 214013 + 2531011);
		return (Seed >> 16) & 0x7fff;
	}
	// 0 to count - 1
	int irand(int count) { return irand() % count; }
	// min to max
	int irand(int min, int max) { return irand() % (max - min + 1) + min; }
	// 0 to 1. The compiler's own copy is at 0x0043B510.
	float frand() { return irand() * (1.0f / 32768.0f); }
	// The compiler's own copy is at 0x0043B580.
	float frand(float min, float max) { return irand() * (max - min) * (1.0f / 32768.0f) + min; }
	// Half of range to both sides of 0. The compiler's own copy is at 0x0043B540.
	float frand(float range) { return (frand() - 0.5f) * range; }

private:
	int Seed;
};

extern datRandom Random;       // 0x0067967C, used by the car physics
extern datRandom LocalRandom;  // 0x00679680, used by the sounds, for instance

inline int irand()
{
	return Random.irand();
}

#endif
