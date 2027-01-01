// The file is mipchain.c. The names are ours; Midtown Madness 2 has nothing like it.
#ifndef GFX_MIPCHAIN_H
#define GFX_MIPCHAIN_H

#include "gfx/image.h"

struct IDirect3DTexture9;
struct datResource;

// The pixels of a texture with its mipmaps. Several textures can use the same.
class gfxMipChain {
public:
	gfxMipChain(int width, int height, gfxImage::gfxImageFormat type, int mipmaps, IDirect3DTexture9 *texture);
	gfxMipChain(datResource &resource);
	~gfxMipChain();

	static gfxMipChain *Create(int width, int height, gfxImage::gfxImageFormat type, int mipmaps);
	static gfxMipChain *Create(IDirect3DTexture9 *texture, int width, int height, gfxImage::gfxImageFormat type, int mipmaps);
	static gfxMipChain *CreateRenderTarget(int width, int height, gfxImage::gfxImageFormat type);

	void Load(gfxImage *image);

	void AddRef() { RefCount++; }
	int Release()
	{
		if (--RefCount)
			return RefCount;
		delete this;
		return 0;
	}

	int RefCount;                                        // +0x00
	gfxMipChain *Next;                                   // +0x04
	IDirect3DTexture9 *Texture;                          // +0x08
	unsigned char Type;                                  // +0x0C
	unsigned char Mipmaps;                               // +0x0D
	unsigned short Width;                                // +0x0E
	unsigned short Height;                               // +0x10

	static gfxMipChain *First;
};

// The last mipmap that Load fills. 0x00675504.
extern int gfxLastMipmap;

#endif
