// The file name is texpal.c; the names are ours.
#ifndef GFX_TEXPAL_H
#define GFX_TEXPAL_H

#include <windows.h>
#undef GetClassName	// it would rename the virtual functions of the classes that follow

struct datResource;

// The same layout as PALETTEENTRY.
struct gfxPaletteColor {
	unsigned char Red, Green, Blue, Alpha;
};

// The palette of a texture, in one of the slots of Direct3D.
class gfxTexturePalette {
public:
	gfxTexturePalette();
	gfxTexturePalette(datResource &resource);
	~gfxTexturePalette();

	static gfxTexturePalette *Create(int bitsPerPixel, int colors);

	void AddRef() { RefCount++; }
	int Release()
	{
		if (--RefCount)
			return RefCount;
		delete this;
		return 0;
	}

	void SetColor(int index, gfxPaletteColor color);
	void SetColors(const gfxPaletteColor *colors);
	void Update();                                       // hands the colours to Direct3D

	unsigned short RefCount;                             // +0x00
	unsigned short Colors;                               // +0x02
	int Slot;                                            // +0x04
	PALETTEENTRY Entries[256];                           // +0x08
};

#endif
