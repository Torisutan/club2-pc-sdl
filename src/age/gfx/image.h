// Names: gfxImage and gfxLoadTargaImage in the Midtown Madness 2 linker map; the members up to PaletteData are in OpenMM2,
// code/midtown2/gfx/gfximage.h (GPL-3.0). The names of the formats, Order, SetOrder, Release and gfxImageHeap are ours.
#ifndef GFX_IMAGE_H
#define GFX_IMAGE_H

// A picture in memory, with its mipmaps as a list.
class gfxImage {
public:
	enum gfxImageFormat {
		Unknown,
		RGBA8888,
		RGB888,
		RGBA5551,
		RGB555,
		PA8,                   // 256 colours
		PA4,                   // 16 colours
		Depth32,
		Depth24,
		Depth16,
		DXT1,
		I8,
		IA44,
		IA88,
		A8,
		DXT3,
		DXT5
	};

	// The order of the lines.
	enum { BottomUp = 1, TopDown = 2 };

	static gfxImage *Create(int width, int height, gfxImageFormat type, int mipmaps);
	static gfxImage *GetFont(int &width, int &height);
	static void FreeFont();

	int Release()
	{
		if (--RefCount)
			return RefCount;
		delete this;
		return 0;
	}

	// Our names.
	unsigned short GetWidth() const { return Width; }
	unsigned short GetHeight() const { return Height; }
	unsigned int GetTexEnv() const { return TexEnv; }

	void SetOrder(unsigned char order, bool mipmaps);
	void Halve();
	void GenerateMipmaps();
	void Scale(int width, int height);
	void Flip();
	void Reformat(gfxImageFormat type, bool useAlpha);

	unsigned short Width;                                // +0x00
	unsigned short Height;                               // +0x02
	unsigned short BytesPerRow;                          // +0x04
	unsigned char Type;                                  // +0x06
	unsigned char Order;                                 // +0x07
	unsigned int TexEnv;                                 // +0x08
	unsigned char *ImageData;                            // +0x0C
	unsigned char *PaletteData;                          // +0x10, 4 bytes for each colour: red, green, blue, alpha
	int RefCount;                                        // +0x14
	gfxImage *Next;                                      // +0x18

	static unsigned char sm_bppByType[];
	static gfxImage *sm_Font;

private:
	gfxImage()
	{
		Next = 0;
		Order = BottomUp;
		RefCount = 1;
	}
	~gfxImage();
};

// The heap for images and textures.
extern int gfxImageHeap;

#include "gfx/loadimg.h"

// Makes the loader of pictures read Bink movies too. Our name.
void gfxInstallBinkLoader();

#endif
