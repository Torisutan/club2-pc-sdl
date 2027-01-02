// Names: gfxBitmap in the Midtown Madness 2 linker map. Release and the members except sm_First are ours.
#ifndef GFX_BITMAP_H
#define GFX_BITMAP_H

class gfxImage;

// A picture that can be copied to the screen.
class gfxBitmap {
public:
	static gfxBitmap *Create(gfxImage *image);
	static void KillAll();

	int Release()
	{
		if (--RefCount)
			return RefCount;
		delete this;
		return 0;
	}

	unsigned char *Pixels;                               // +0x00, RGBA with the first line on top
	unsigned short Width;                                // +0x04
	unsigned short Height;                               // +0x06

private:
	gfxBitmap(gfxImage *image, unsigned char *pixels);
	~gfxBitmap();

	int RefCount;                                        // +0x08
	gfxBitmap *Next;                                     // +0x0C
	char *Name;                                          // +0x10

	static gfxBitmap *sm_First;
};

#endif
