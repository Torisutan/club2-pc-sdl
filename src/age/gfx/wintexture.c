// The file name is in the exe. Names: gfxTexture, Create, Load, SetName, SetTexEnv, KillAll and sm_First in the Midtown Madness 2 linker
// map (wintexture.obj). The others are ours.
#include "gfx/texture.h"
#include "gfx/mipchain.h"
#include "core/new.h"
#include "data/hash.h"
#include "data/string.h"
#include "vector/mathutil.h"


extern int CurrentHeap;
extern HashTable TexHash;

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
	Unknown00 = 0;
	sm_First = this;
}

// 0x005F9FA0
gfxTexture *gfxTexture::CreateFromMipChain(gfxMipChain *mipChain)
{
	gfxTexture *texture = NEW gfxTexture(mipChain);
	texture->Width = mipChain->Width;
	texture->Height = mipChain->Height;
	int type = mipChain->Type;
	unsigned int texEnv;
	if (type == gfxImage::RGBA8888 || type == gfxImage::RGBA5551)
		texEnv = gfxTexEnvSmooth | gfxTexEnvAlpha;
	else
		texEnv = gfxTexEnvSmooth;
	texture->TexEnv = texEnv;
	if (mipChain->Mipmaps && gfxUseMipmaps)
		texture->TexEnv |= gfxTexEnvMipmaps;
	return texture;
}

// 0x005FA030
void gfxTexture::Load(gfxImage *image)
{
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
	Name = StringDuplicate(name, __FILE__, __LINE__);
}

// 0x005FA0B0
gfxTexture::~gfxTexture()
{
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
		gfxTexture *texture = NEW gfxTexture(mipChain);
		texture->Width = (unsigned short)width;
		texture->Height = (unsigned short)height;
		unsigned int texEnv;
		if (type == gfxImage::RGBA8888 || type == gfxImage::RGBA5551)
			texEnv = gfxTexEnvSmooth | gfxTexEnvAlpha;
		else
			texEnv = gfxTexEnvSmooth;
		texture->TexEnv = texEnv;
		if (mipmaps && gfxUseMipmaps)
			texture->TexEnv |= gfxTexEnvMipmaps;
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
		texture = NEW gfxTexture(mipChain);
		mipChain->Release();
		texture->Width = (unsigned short)width;
		texture->Height = (unsigned short)height;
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
