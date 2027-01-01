// The file name and all names are ours.
#ifndef GFX_SPRITES_H
#define GFX_SPRITES_H

#include "vector/vector3.h"

// Pictures that always face the camera, for particles.
struct gfxSprite {
	enum { Format = 0x62 };                              // D3DFVF_XYZ | D3DFVF_PSIZE | D3DFVF_DIFFUSE

	Vector3 Position;
	float Size;
	unsigned int Color;
};

// What picture of the texture a sprite shows, and how it is turned.
struct gfxSpriteFrame {
	unsigned char Angle;                                 // 256 for a full turn
	signed char Frame;
};

void gfxBeginSprites();
// The texture has gridSize * gridSize pictures, 1, 2, 4 or 8. With 0 frames is not used and Direct3D draws them as points.
void gfxDrawSprites(int gridSize, const gfxSprite *sprites, const gfxSpriteFrame *frames, int count);
void gfxEndSprites();

#endif
