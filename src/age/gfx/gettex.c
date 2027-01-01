// The file name follows gettex.obj in the Midtown Madness 2 linker map, which has gfxGetTexture and gfxPrepareImage. TexHash,
// gfxTexReduceSize and gfxDefaultPrepareImage are names from fireboyd78. The others are ours.
#include "gfx/image.h"
#include "gfx/mipchain.h"
#include "gfx/texpal.h"
#include "gfx/texture.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/hash.h"
#include "data/resource.h"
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

gfxTexture *gfxLoadPalettizedTexture(const char *name, bool mipmaps, bool quiet);

// 0x005EED10
gfxTexture *gfxGetTexture(const char *name, bool mipmaps, bool quiet)
{
	gfxTexture *texture = 0;
	texture = (gfxTexture *)FUN_00614ef0(name, MAKE_MAGIC('T', 'E', 'X', '0'));
	if (texture)
		return texture;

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

	texture = gfxLoadPalettizedTexture(file, mipmaps, true);
	if (!texture) {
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
		if (!texture)
			texture = 0;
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

// A palette in a file of its own makes another texture with the pixels of <texture>: <texture>-<4 digits>.pal, for the frames of a movie
// after the first, or <texture>-<any character>.pal.
// 0x005EEED0
gfxTexture *gfxLoadPalettizedTexture(const char *name, bool mipmaps, bool quiet)
{
	Stream *stream = 0;
	unsigned char version = 0;
	unsigned short count = 0;
	gfxTexturePalette *palette = (gfxTexturePalette *)FUN_00614ef0(name, MAKE_MAGIC('P', 'A', 'L', '0'));
	if (!palette) {
		stream = ASSETP->Open(TextureFolder, name, "pal", quiet, true);
		if (!stream)
			return 0;
		int magic;
		stream->Read(&magic, 4);
		if (magic != MAKE_MAGIC('R', 'I', 'F', 'F')) {
			Errorf("%s - not a RIFF PAL file", name);
			stream->Close();
			return 0;
		}
		stream->Read(&magic, 4);
		stream->Read(&magic, 4);
		if (magic != MAKE_MAGIC('P', 'A', 'L', ' ')) {
			Errorf("%s - not a PAL file (form not PAL)", name);
			stream->Close();
			return 0;
		}
		stream->Read(&magic, 4);
		if (magic != MAKE_MAGIC('d', 'a', 't', 'a')) {
			Errorf("%s - not a PAL file (no data chunk)", name);
			stream->Close();
			return 0;
		}
		stream->ReadInt(&magic, 1);
		stream->Read(&version, 1);
		stream->Read(&version, 1);
		stream->Read(&count, 2);
	}

	char base[256];
	strcpy(base, name);
	int length = strlen(base);
	if (length > 5 && base[length - 5] == '-' && IsDigit(base[length - 4]) && IsDigit(base[length - 3]) && IsDigit(base[length - 2])
		&& IsDigit(base[length - 1]) && base[length - 1] != '1')
		base[length - 5] = 0;
	else if (length > 2 && base[length - 2] == '-')
		base[length - 2] = 0;
	else
		Errorf("Improper palette filename - %s", base);

	gfxTexture *texture = gfxGetTexture(base, mipmaps, quiet);
	if (texture) {
		if (texture->Palette) {
			if (!palette) {
				palette = gfxTexturePalette::Create(32, texture->Palette->Colors);
				for (int i = 0; i < count; i++) {
					int red = stream->GetCh();
					int green = stream->GetCh();
					int blue = stream->GetCh();
					int alpha = stream->GetCh();
					if (version == 3)
						alpha = i || red || green || blue ? 255 : 0;
					gfxPaletteColor color;
					color.Red = red;
					color.Green = green;
					color.Blue = blue;
					color.Alpha = alpha;
					palette->SetColor(i, color);
				}
			}
			palette->Update();
			gfxTexture *original = texture;
			gfxMipChain *mipChain = original->MipChain;
			texture = gfxTexture::CreateFromMipChain(mipChain, palette);
			texture->SetName(name);
			TexHash.Insert(name, texture);
			palette->Release();
			original->Release();
		}
		else
			texture->AddRef();
	}
	else
		texture = 0;                                     // the exe has this assignment, and the same one in gfxGetTexture
	if (stream)
		stream->Close();
	return texture;
}
