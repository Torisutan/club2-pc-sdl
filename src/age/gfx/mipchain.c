#include "gfx/mipchain.h"
#include "gfx/glpipe.h"
#include "core/new.h"
#include <string.h>


// How OpenGL stores and reads each gfxImageFormat.
struct TextureFormat {
	GLenum Stored;
	GLenum Format;                                       // 0 if it is compressed
	GLenum Type;
};
static const TextureFormat TextureFormats[] = {          // 0x00675450
	{ 0, 0, 0 },
	{ GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE },
	{ GL_RGB8, GL_RGB, GL_UNSIGNED_BYTE },
	{ GL_RGB5_A1, GL_BGRA, GL_UNSIGNED_SHORT_1_5_5_5_REV },
	{ GL_RGB5, GL_BGRA, GL_UNSIGNED_SHORT_1_5_5_5_REV },
	{ GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8 },
	{ GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8 },
	{ GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8 },
	{ GL_COMPRESSED_RGBA_S3TC_DXT1_EXT, 0, 0 },
	{ GL_COMPRESSED_RGBA_S3TC_DXT3_EXT, 0, 0 },
	{ GL_COMPRESSED_RGBA_S3TC_DXT5_EXT, 0, 0 }
};

gfxMipChain *gfxMipChain::First;                         // 0x0085AE88

// 0x005F5180
gfxMipChain::gfxMipChain(int width, int height, gfxImage::gfxImageFormat type, int mipmaps, unsigned int texture)
{
	RefCount = 1;
	Next = First;
	First = this;
	Texture = texture;
	Width = (unsigned short)width;
	Height = (unsigned short)height;
	Type = type;
	Mipmaps = (unsigned char)mipmaps;
}

// 0x005F51D0
gfxMipChain::~gfxMipChain()
{
	gfxMipChain **link = &First;
	while (*link && *link != this)
		link = &(*link)->Next;
	*link = Next;
	gfxDeleteTexture(Texture);
}

static GLuint CreateTexture(int mipmaps)
{
	GLuint texture;
	glGenTextures(1, &texture);
	gfxBindTexture(0, GL_TEXTURE_2D, texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, mipmaps);
	return texture;
}

// 0x005F5200
gfxMipChain *gfxMipChain::Create(int width, int height, gfxImage::gfxImageFormat type, int mipmaps)
{
	return NEW gfxMipChain(width, height, type, mipmaps, CreateTexture(mipmaps));
}

// 0x005F5280
gfxMipChain *gfxMipChain::Create(unsigned int texture, int width, int height, gfxImage::gfxImageFormat type, int mipmaps)
{
	return NEW gfxMipChain(width, height, type, mipmaps, texture);
}

// 0x005F53F0
void gfxMipChain::Load(gfxImage *image)
{
	gfxBindTexture(0, GL_TEXTURE_2D, Texture);
	for (int level = 0; image && level <= gfxLastMipmap; level++) {
		const TextureFormat &format = TextureFormats[image->Type];
		if (format.Format)
			glTexImage2D(GL_TEXTURE_2D, level, format.Stored, image->Width, image->Height, 0, format.Format, format.Type, image->ImageData);
		else {
			// The image has less than a block for the smallest mipmaps.
			int blockSize = image->Type == gfxImage::DXT1 ? 8 : 16;
			int pitch = (image->Width + 3) / 4 * blockSize;
			int size = (image->Height + 3) / 4 * pitch;
			unsigned char *blocks = new unsigned char[size + 16];
			memset(blocks, 0, size);
			for (int i = 0; i < image->Height; i++)
				if (image->BytesPerRow)
					memcpy(blocks + i * (pitch / 4), image->ImageData + i * image->BytesPerRow, image->BytesPerRow);
			glCompressedTexImage2D(GL_TEXTURE_2D, level, format.Stored, image->Width, image->Height, 0, size, blocks);
			delete[] blocks;
		}
		image = image->Next;
	}
}

// 0x005F5570
gfxMipChain *gfxMipChain::CreateRenderTarget(int width, int height, gfxImage::gfxImageFormat type)
{
	gfxMipChain *chain = Create(width, height, type, 0);
	const TextureFormat &format = TextureFormats[type == gfxImage::Depth32 || type == gfxImage::Depth24 || type == gfxImage::Depth16 ?
		gfxImage::Depth32 : gfxImage::RGBA8888];
	glTexImage2D(GL_TEXTURE_2D, 0, format.Stored, width, height, 0, format.Format, format.Type, 0);
	return chain;
}
