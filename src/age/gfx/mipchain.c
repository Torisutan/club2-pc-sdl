#include "gfx/mipchain.h"
#include "gfx/copy.h"
#include "gfx/dx9pipe.h"
#include "core/new.h"
#include "data/resource.h"
#include <new.h>
#include <string.h>


// The Direct3D format for each gfxImageFormat.
static const D3DFORMAT TextureFormats[] = {              // 0x00675450
	D3DFMT_UNKNOWN, D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_A1R5G5B5, D3DFMT_X1R5G5B5, D3DFMT_P8, D3DFMT_P8, D3DFMT_D32, D3DFMT_D24X8,
	D3DFMT_D16, D3DFMT_DXT1, D3DFMT_L8, D3DFMT_A4L4, D3DFMT_A8L8, D3DFMT_A8, D3DFMT_DXT3, D3DFMT_DXT5
};

gfxMipChain *gfxMipChain::First;                         // 0x0085AE88

static void PlaceMipChain(datResource &resource);

static datResourceType MipChainType(MAKE_MAGIC('M', 'I', 'P', '0'), PlaceMipChain);

// 0x005F5180
gfxMipChain::gfxMipChain(int width, int height, gfxImage::gfxImageFormat type, int mipmaps, IDirect3DTexture9 *texture)
{
	RefCount = 1;
	Next = First;
	First = this;
	Texture = texture;
	Width = width;
	Height = height;
	Type = type;
	Mipmaps = mipmaps;
}

// 0x005F51C0
gfxMipChain::gfxMipChain(datResource &)
{
	RefCount = 1000000000;                               // never freed
}

// 0x005F51D0
gfxMipChain::~gfxMipChain()
{
	gfxMipChain **link = &First;
	while (*link && *link != this)
		link = &(*link)->Next;
	*link = Next;
	gfxReleaseResource(Texture);
}

// 0x005F5200
gfxMipChain *gfxMipChain::Create(int width, int height, gfxImage::gfxImageFormat type, int mipmaps)
{
	IDirect3DTexture9 *texture = 0;
	if (FAILED(gfxCreateTexture(width, height, mipmaps + 1, 0, TextureFormats[type], D3DPOOL_MANAGED, &texture)))
		return 0;
#line 333
	return NEW gfxMipChain(width, height, type, mipmaps, texture);
}

// 0x005F5280
gfxMipChain *gfxMipChain::Create(IDirect3DTexture9 *texture, int width, int height, gfxImage::gfxImageFormat type, int mipmaps)
{
#line 349
	return NEW gfxMipChain(width, height, type, mipmaps, texture);
}

// 0x005F52C0
void gfxCopyRGBA(unsigned char *dest, const unsigned char *source, int width)
{
	for (; width; width--) {
		dest[0] = source[2];
		dest[1] = source[1];
		dest[2] = source[0];
		dest[3] = source[3];
		dest += 4;
		source += 4;
	}
}

// 0x005F5300
void gfxCopyRGB(unsigned char *dest, const unsigned char *source, int width)
{
	for (; width; width--) {
		dest[0] = source[2];
		dest[1] = source[1];
		dest[2] = source[0];
		dest += 3;
		source += 3;
	}
}

// 0x005F5330
void gfxCopyRGBToRGBA(unsigned char *dest, const unsigned char *source, int width)
{
	for (; width; width--) {
		dest[0] = source[2];
		dest[1] = source[1];
		dest[2] = source[0];
		dest[3] = 255;
		dest += 4;
		source += 3;
	}
}

// 0x005F5370
void gfxCopy16(unsigned char *dest, const unsigned char *source, int width)
{
	memcpy(dest, source, width * 2);
}

// 0x005F53A0
void gfxCopy8(unsigned char *dest, const unsigned char *source, int width)
{
	memcpy(dest, source, width);
}

// 0x005F53C0
void gfxCopy4(unsigned char *dest, const unsigned char *source, int width)
{
	memcpy(dest, source, width >> 1);
}

// 0x005F53F0
void gfxMipChain::Load(gfxImage *image)
{
	int level = 0;
	while (image) {
		D3DLOCKED_RECT locked;
		if (FAILED(Texture->LockRect(level, &locked, 0, 0)))
			break;
		D3DSURFACE_DESC desc;
		Texture->GetLevelDesc(level, &desc);

		gfxCopyLine copy = 0;
		switch (desc.Format) {
		case D3DFMT_R8G8B8:
			copy = gfxCopyRGB;
			break;
		case D3DFMT_A8R8G8B8:
			copy = gfxCopyRGBA;
			break;
		case D3DFMT_X8R8G8B8:
			copy = gfxCopyRGBToRGBA;
			break;
		case D3DFMT_R5G6B5:
		case D3DFMT_X1R5G5B5:
		case D3DFMT_A1R5G5B5:
			copy = gfxCopy16;
			break;
		case D3DFMT_P8:
		case D3DFMT_DXT3:
		case D3DFMT_DXT5:
			copy = gfxCopy8;
			break;
		case D3DFMT_DXT1:
			copy = gfxCopy4;
			break;
		}

		int height = image->Height;
		const unsigned char *source = image->ImageData;
		unsigned char *dest = (unsigned char *)locked.pBits;
		// A line of a compressed texture is a line of blocks, 4 pixels high.
		bool compressed = (image->Type == gfxImage::DXT5) | (image->Type == gfxImage::DXT3) | (image->Type == gfxImage::DXT1);
		if (compressed)
			locked.Pitch >>= 2;
		for (int i = height; i; i--) {
			copy(dest, source, image->Width);
			dest += locked.Pitch;
			source += image->BytesPerRow;
		}
		Texture->UnlockRect(level);
		image = image->Next;
		if (++level > gfxLastMipmap)
			break;
	}
}

// 0x005F5550
static void PlaceMipChain(datResource &resource)
{
	new (resource.Data) gfxMipChain(resource);
}

// 0x005F5570
gfxMipChain *gfxMipChain::CreateRenderTarget(int width, int height, gfxImage::gfxImageFormat type)
{
	D3DFORMAT fallback, format;
	gfxImage::gfxImageFormat preferred;
	if (type == gfxImage::Depth32 || type == gfxImage::Depth16) {
		format = D3DFMT_D24S8;
		fallback = D3DFMT_D16;
		preferred = gfxImage::Depth32;
	} else {
		format = D3DFMT_A8R8G8B8;
		fallback = D3DFMT_R5G6B5;
		preferred = gfxImage::RGBA8888;
	}

#line 411
	gfxMipChain *chain = NEW gfxMipChain(width, height, type, 0, 0);
	HRESULT result;
	if (preferred != gfxImage::Depth16 && preferred != gfxImage::Depth32) {
		result = gfxCreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, type == preferred ? format : fallback, D3DPOOL_DEFAULT, &chain->Texture);
		if (FAILED(result))
			result = gfxCreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, type != preferred ? format : fallback, D3DPOOL_DEFAULT, &chain->Texture);
	} else {
		result = gfxCreateDepthStencilSurface(width, height, type == preferred ? format : fallback, D3DMULTISAMPLE_NONE,
			(IDirect3DSurface9 **)&chain->Texture);
		if (FAILED(result))
			result = gfxCreateDepthStencilSurface(width, height, type != preferred ? format : fallback, D3DMULTISAMPLE_NONE,
				(IDirect3DSurface9 **)&chain->Texture);
	}
	if (FAILED(result)) {
		delete chain;
		return 0;
	}
	return chain;
}
