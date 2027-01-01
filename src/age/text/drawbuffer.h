// The file name is in the exe. All names here are ours.
#ifndef TEXT_DRAWBUFFER_H
#define TEXT_DRAWBUFFER_H

class gfxTexture;

// The place of a character on the screen, in 1/16 pixels.
struct txtGlyphRect {
	short X, Y, Width, Height;
};

// The place of a character in its texture, in pixels.
struct txtGlyphTexels {
	unsigned char X, Y, Width, Height;
};

// Characters with the same texture.
struct txtDrawBatch {
	txtDrawBatch() { Next = 0; Texture = 0; Rects = 0; Texels = 0; Count = 0; }
	~txtDrawBatch() { delete[] Rects; delete[] Texels; }

	txtDrawBatch *Next;
	gfxTexture *Texture;
	txtGlyphRect *Rects;
	txtGlyphTexels *Texels;
	int Count;
};

// Keeps what txtFontTex::Draw would draw, to draw it several times.
class txtDrawBuffer {
public:
	txtDrawBuffer();
	~txtDrawBuffer();

	void Add(gfxTexture *texture, const txtGlyphRect *rects, const txtGlyphTexels *texels, int count);
	void Draw(float x, float y, unsigned int color);

	txtDrawBatch *First;
	bool HalfPixel;                      // copied from the font: draw half a pixel to the left and up
};

#endif
