// Name: gfxMaterial in the Midtown Madness 2 linker map. The members are those of D3DMATERIAL9.
#ifndef GFX_MATERIAL_H
#define GFX_MATERIAL_H

#include "vector/vector4.h"

class gfxMaterial {
public:
	gfxMaterial() { Reset(); }

	void Reset();

	static gfxMaterial FlatWhite;                        // 0x00858500

	Vector4 Diffuse;                                     // +0x00
	Vector4 Ambient;                                     // +0x10
	Vector4 Specular;                                    // +0x20
	Vector4 Emissive;                                    // +0x30
	float Power;                                         // +0x40
};

#endif
