// Names: gfxLight, Reset and Sun in the Midtown Madness 2 linker map. The members are those of D3DLIGHT9.
#ifndef GFX_LIGHT_H
#define GFX_LIGHT_H

#include "vector/vector3.h"
#include "vector/vector4.h"

class gfxLight {
public:
	enum { Point = 1, Spot, Directional };

	gfxLight() { Reset(); }

	void Reset();

	int Type;                                            // +0x00
	Vector4 Diffuse;                                     // +0x04
	Vector4 Specular;                                    // +0x14
	Vector4 Ambient;                                     // +0x24
	Vector3 Position;                                    // +0x34
	Vector3 Direction;                                   // +0x40
	float Range;                                         // +0x4C
	float Falloff;                                       // +0x50
	float Attenuation0, Attenuation1, Attenuation2;      // +0x54
	float Theta, Phi;                                    // +0x60, the angles of a spot light

	static gfxLight Sun;                                 // 0x00858608
};

#endif
