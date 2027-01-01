// Names: gfxTexture and gfxGetTexture in the Midtown Madness 2 linker map. The others are ours.
#ifndef GFX_TEXTURE_H
#define GFX_TEXTURE_H

#include "gfx/image.h"

struct datResource;
class gfxMipChain;
class gfxTexturePalette;

// How a texture is drawn. Our names.
enum {
	gfxTexEnvClamp = 0x10001,                            // does not repeat
	gfxTexEnvTwoSided = 0x20,
	gfxTexEnvAlpha = 0x20000,
	gfxTexEnvSmooth = 0x40000,                           // linear filter
	gfxTexEnvMipmaps = 0x80000
};

class gfxTexture {
public:
	gfxTexture(gfxMipChain *mipChain);
	gfxTexture(datResource &resource);
	~gfxTexture();

	static gfxTexture *Create(int width, int height, gfxImage::gfxImageFormat type, int mipmaps);

	static gfxTexture *Create(gfxImage *image, bool mipmaps);
	static gfxTexture *CreateFromMipChain(gfxMipChain *mipChain, gfxTexturePalette *palette);	// 0x005F9FA0, our name

	void AddRef() { RefCount++; }                        // our name
	int Release()                                        // our name
	{
		if (--RefCount)
			return RefCount;
		delete this;
		return 0;
	}

	int Unknown00;
	char *Name;                                          // +0x04
	unsigned short Width;                                // +0x08
	unsigned short Height;                               // +0x0A
	unsigned int TexEnv;                                 // +0x0C
	gfxTexturePalette *Palette;                          // +0x10, our name
	gfxMipChain *MipChain;                               // +0x14, our name
	int RefCount;                                        // +0x18
	gfxTexture *Next;                                    // +0x1C

	void SetName(const char *name);                      // 0x005FA060
	void SetTexEnv(unsigned int texEnv);                 // 0x004E5470, merged by LINK with others like it
	void Load(gfxImage *image);

	static void KillAll();

private:
	static gfxTexture *sm_First;                         // 0x0085B210
};

gfxTexture *gfxGetTexture(const char *name, bool mipmaps, bool quiet);
gfxTexture *gfxLoadPalettizedTexture(const char *name, bool mipmaps, bool quiet);	// 0x005EEED0, from a resource file
void gfxReleaseTexture(gfxTexture *texture);

// A texture to draw on. The flags choose the format. The last parameter is not used. Our names.
enum { gfxTarget16 = 2, gfxTarget32 = 4, gfxTargetDepth = 0x10 };
gfxTexture *gfxCreateRenderTarget(int width, int height, unsigned int flags, int);	// 0x005FA2B0

// Where gfxGetTexture looks for files. Returns the old folder. Our name.
const char *gfxSetTextureFolder(const char *folder);

// Removes the textures that are gone from the table of names.
void gfxPruneTextures();
void gfxResetTextureHash();

#endif
