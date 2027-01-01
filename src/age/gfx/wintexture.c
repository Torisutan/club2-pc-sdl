// The file name is in the exe. Names: gfxTexture, Create, Load, SetName, SetTexEnv, KillAll and sm_First in the Midtown Madness 2 linker
// map (wintexture.obj). The others are ours.
#include "gfx/texture.h"
#include "gfx/mipchain.h"
#include "gfx/texpal.h"
#include "core/new.h"
#include "data/hash.h"
#include "data/resource.h"
#include "data/string.h"
#include "vector/mathutil.h"
#include <new.h>


// #line gives an allocation its original line number, which the exe holds.

extern int CurrentHeap;
extern HashTable TexHash;

static void PlaceTexture(datResource &resource);

static datResourceType TextureType(MAKE_MAGIC('T', 'E', 'X', '0'), PlaceTexture);

// Textures with mipmaps are drawn with them. Our name.
bool gfxUseMipmaps = true;								// 0x006754FC
int gfxLastMipmap = 8;									// 0x00675504

gfxTexture *gfxTexture::sm_First;

// 0x005F9EC0
gfxTexture::gfxTexture(gfxMipChain *mipChain)
{
	Name = 0;
	RefCount = 1;
	Next = sm_First;
	MipChain = mipChain;
	MipChain->AddRef();
	Palette = 0;
	Unknown00 = 0;
	sm_First = this;
}

// 0x005F9EF0
gfxTexture::gfxTexture(datResource &resource)
{
	Name = 0;
	RefCount = 1000000000;                               // never freed
	Next = 0;
	MipChain = (gfxMipChain *)resource.Translate((int)MipChain, MAKE_MAGIC('M', 'I', 'P', '0'));
	if (Palette)
		Palette = (gfxTexturePalette *)resource.Translate((int)Palette, MAKE_MAGIC('P', 'A', 'L', '0'));
}


// 0x005F9FA0
gfxTexture *gfxTexture::CreateFromMipChain(gfxMipChain *mipChain, gfxTexturePalette *palette)
{
#line 150
	gfxTexture *texture = NEW gfxTexture(mipChain);
	texture->Width = mipChain->Width;
	texture->Height = mipChain->Height;
	int type = mipChain->Type;
	unsigned int texEnv;
	if (type == gfxImage::RGBA8888 || type == gfxImage::RGBA5551 || type == gfxImage::PA4 || type == gfxImage::PA8)
		texEnv = gfxTexEnvSmooth | gfxTexEnvAlpha;
	else
		texEnv = gfxTexEnvSmooth;
	texture->TexEnv = texEnv;
	if (mipChain->Mipmaps && gfxUseMipmaps)
		texture->TexEnv |= gfxTexEnvMipmaps;
	if (palette) {
		texture->Palette = palette;
		palette->AddRef();
	}
	return texture;
}

// 0x005FA030
void gfxTexture::Load(gfxImage *image)
{
	if (Palette)
		Palette->SetColors((const gfxPaletteColor *)image->PaletteData);
	MipChain->Load(image);
}

// LINK merged it with other functions like it.
// 0x004E5470
void gfxTexture::SetTexEnv(unsigned int texEnv)
{
	TexEnv = texEnv;
}

// 0x005FA060
void gfxTexture::SetName(const char *name)
{
	delete[] Name;
#line 257
	Name = StringDuplicate(name, __FILE__, __LINE__);
}

// 0x005FA090
static void PlaceTexture(datResource &resource)
{
	new (resource.Data) gfxTexture(resource);
}

// 0x005FA0B0
gfxTexture::~gfxTexture()
{
	if (Palette)
		Palette->Release();
	MipChain->Release();
	if (Name)
		TexHash.Delete(Name);
	delete[] Name;
	gfxTexture **link = &sm_First;
	while (*link && *link != this)
		link = &(*link)->Next;
	*link = Next;
}


// 0x005FA140
gfxTexture *gfxTexture::Create(int width, int height, gfxImage::gfxImageFormat type, int mipmaps)
{
	mipmaps = Min(mipmaps, gfxLastMipmap);
	gfxMipChain *mipChain = gfxMipChain::Create(width, height, type, mipmaps);
	if (mipChain) {
#line 112
		gfxTexture *texture = NEW gfxTexture(mipChain);
		texture->Width = width;
		texture->Height = height;
		unsigned int texEnv;
		if (type == gfxImage::RGBA8888 || type == gfxImage::RGBA5551 || type == gfxImage::PA4 || type == gfxImage::PA8 || type == gfxImage::IA44
			|| type == gfxImage::IA88 || type == gfxImage::A8)
			texEnv = gfxTexEnvSmooth | gfxTexEnvAlpha;
		else
			texEnv = gfxTexEnvSmooth;
		texture->TexEnv = texEnv;
		if (mipmaps && gfxUseMipmaps)
			texture->TexEnv |= gfxTexEnvMipmaps;
		if (type == gfxImage::PA4 || type == gfxImage::PA8)
			texture->Palette = gfxTexturePalette::Create(32, type == gfxImage::PA8 ? 256 : 16);
		mipChain->Release();
		return texture;
	}
	return 0;
}


// 0x005FA250
gfxTexture *gfxTexture::Create(gfxImage *image, bool mipmaps)
{
	int count = 0;
	if (mipmaps) {
		for (gfxImage *next = image->Next; next; next = next->Next)
			count++;
	}
	gfxTexture *texture = Create(image->GetWidth(), image->GetHeight(), (gfxImage::gfxImageFormat)image->Type, count);
	if (texture) {
		texture->Load(image);
		texture->SetTexEnv(texture->TexEnv | image->GetTexEnv());
	}
	return texture;
}

// 0x005FA2B0
gfxTexture *gfxCreateRenderTarget(int width, int height, unsigned int flags, int)
{
	int heap = CurrentHeap;
	CurrentHeap = gfxImageHeap;
	gfxImage::gfxImageFormat type;
	if (flags & gfxTargetDepth)
		type = flags & gfxTarget16 ? gfxImage::Depth16 : flags & gfxTarget32 ? gfxImage::Depth32 : gfxImage::Depth24;
	else
		type = flags & gfxTarget16 ? gfxImage::RGBA5551 : flags & gfxTarget32 ? gfxImage::RGBA8888 : gfxImage::RGB888;
	gfxMipChain *mipChain = gfxMipChain::CreateRenderTarget(width, height, type);
	gfxTexture *texture = 0;
	if (mipChain) {
#line 226
		texture = NEW gfxTexture(mipChain);
		mipChain->Release();
		texture->Width = width;
		texture->Height = height;
		texture->TexEnv = gfxTexEnvSmooth | gfxTexEnvAlpha | gfxTexEnvClamp;
	}
	CurrentHeap = heap;
	return texture;
}

// 0x005FA380
void gfxTexture::KillAll()
{
	while (sm_First)
		sm_First->Release();
}
