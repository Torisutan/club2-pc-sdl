// The file name follows gettex.obj in the Midtown Madness 2 linker map, which has gfxGetTexture and gfxPrepareImage. TexHash,
// gfxTexReduceSize and gfxDefaultPrepareImage are names from fireboyd78. The others are ours.
#include "gfx/image.h"
#include "gfx/mipchain.h"
#include "gfx/texture.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/hash.h"
#include "data/stream.h"
#include "data/string.h"
#include <string.h>


extern const char *TextureFolder;

// Pictures larger than this are made smaller. 0 allows every size.
int gfxTexReduceSize;
bool gfxNoTexHash;
HashTable TexHash(101);

// 0x005EEC50
gfxImage *gfxDefaultPrepareImage(gfxImage *image, const char *name, bool mipmaps)
{
	if (gfxTexReduceSize) {
		while (image->Width > gfxTexReduceSize || image->Height > gfxTexReduceSize) {
			if (image->Next) {
				delete[] image->ImageData;
				image = image->Next;
			}
			else
				image->Halve();
		}
	}
	return image;
}

gfxImage *(*gfxPrepareImage)(gfxImage *image, const char *name, bool mipmaps) = gfxDefaultPrepareImage;

// 0x005EECA0
void gfxPruneTextures()
{
	int count = TexHash.FUN_00612770(0) + TexHash.FUN_00612770(0);
	if (count)
		Displayf("Pruned %d NULL entries in texture hashtable", count);
}

// 0x005EECD0
void gfxResetTextureHash()
{
	TexHash.Init(101);
}

// 0x005EECF0
static inline bool IsDigit(int ch)
{
	return ch >= '0' && ch <= '9';
}


extern int CurrentHeap;

extern gfxImage *(*gfxLoadImage)(const char *name, bool mipmaps, bool quiet);

// 0x005EED10
gfxTexture *gfxGetTexture(const char *name, bool mipmaps, bool quiet)
{
	gfxTexture *texture = 0;
	int heap = CurrentHeap;
	CurrentHeap = gfxImageHeap;
	char file[128];
	char key[132];
	FUN_006149c0(file, name);
	strcpy(key, file);
	if (!gfxNoTexHash && TexHash.Access(key, (const void **)&texture)) {
		if (texture)
			texture->AddRef();
		CurrentHeap = heap;
		return texture;
	}

	EnterStringHeap();
	gfxImage *image = gfxLoadImage(file, mipmaps, quiet);
	LeaveStringHeap();
	if (image) {
		if (!image->Next)
			mipmaps = false;
		EnterStringHeap();
		image = gfxPrepareImage(image, file, mipmaps);
		LeaveStringHeap();
		texture = gfxTexture::Create(image, mipmaps);
		if (texture)
			texture->SetName(key);
		EnterStringHeap();
		image->Release();
		LeaveStringHeap();
	}
	if (!gfxNoTexHash)
		TexHash.Insert(key, texture);
	CurrentHeap = heap;
	return texture;
}

// 0x005EEEB0
void gfxReleaseTexture(gfxTexture *texture)
{
	if (texture)
		texture->Release();
}
