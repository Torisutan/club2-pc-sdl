// The file name is ours.
#ifndef GFX_DRAW_H
#define GFX_DRAW_H

// Draws a rectangle of the screen with a rectangle of the texture, both in pixels, or without a texture if there is none. Our name.
void gfxDrawRect(int left, int top, int right, int bottom, int textureLeft, int textureTop, int textureRight, int textureBottom,
	unsigned int color, int, int, float z);

#include "gfx/font.h"

#endif
