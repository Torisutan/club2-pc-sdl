// The file name is ours.
#include "gfx/material.h"


// 0x005FB310
void gfxMaterial::Reset()
{
	Diffuse.Set(1.0f, 1.0f, 1.0f, 1.0f);
	Ambient.Set(1.0f, 1.0f, 1.0f, 1.0f);
	Specular.Set(0.0f, 0.0f, 0.0f, 0.0f);
	Emissive.Set(0.0f, 0.0f, 0.0f, 0.0f);
	Power = 0.0f;
}
