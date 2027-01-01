// Names: gfxFontInfo, SYSFONT and the functions in the Midtown Madness 2 linker map (font.obj), except the ones marked as ours. The
// names of the members are ours.
#ifndef GFX_FONT_H
#define GFX_FONT_H

class Vector4;

// Where the characters are in the texture of a font.
struct gfxFontInfo {
	unsigned char First, Last;                           // the characters it has
	unsigned char CharSize;                              // +0x02, bytes of a character of a text: 1 or 2
	unsigned char CellWidth, CellHeight;                 // +0x03
	unsigned char Columns;                               // +0x05
	unsigned char Width;                                 // +0x06
	const unsigned char *ExtraWidths;                    // +0x08, for each character, added to Width. May be 0
};

// The current texture is that of the font. The text can change the color with the escape sequences of a terminal: ESC [ 30 m to
// ESC [ 37 m.
void gfxDrawFont(const Vector4 &position, const char *text, const gfxFontInfo &font, unsigned int color);
void gfxDrawFont(int x, int y, const char *text, const gfxFontInfo &font, unsigned int color);

// The same with the plain font.
void gfxDrawFont(int x, int y, const char *text, unsigned int color);

// Loads the plain font. gfxDrawFont does it too if it has to.
void gfxCreateFont();
void gfxReleaseFont();

#endif
