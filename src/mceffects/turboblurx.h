// The file name is in the exe; the other names are ours.
#ifndef MCEFFECTS_TURBOBLURX_H
#define MCEFFECTS_TURBOBLURX_H

#include "core/new.h"

// The blur at the sides of a view when the car is fast.
class mcTurboBlur {
public:
	mcTurboBlur();                                       // 0x00512F00
	~mcTurboBlur();                                      // empty

#line 22 "..\\mceffects/turboblurx.h"
	static void Create() { Instance = NEW mcTurboBlur; }
	static void Destroy()
	{
		delete Instance;
		Instance = 0;
	}

	static void Draw(int view);                          // 0x00512F20

	float Amounts[8];                                    // +0x00, for each view
	float Unknown20;                                     // +0x20
	unsigned char Unknown24;                             // +0x24, a bit for each view

	static mcTurboBlur *Instance;
};

extern bool AlwaysTurboBlur;                             // 0x006C241C, a cheat: does not wait for bits of Unknown24

#endif
