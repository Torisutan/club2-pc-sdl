// Names: loadimg.obj in the Midtown Madness 2 linker map. The exe has no name for this file.
#include "gfx/loadimg.h"
#include "gfx/image.h"
#include "gfx/texture.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include <string.h>


const char *TextureFolder = "texture";                   // our name; loadbink.c uses it too
gfxImage *(*gfxLoadImage)(const char *name, bool mipmaps, bool quiet) = gfxLoadImageAll;	// 0x006754C4

// 0x005F5710
const char *gfxSetTextureFolder(const char *folder)
{
	const char *old = TextureFolder;
	TextureFolder = folder;
	return old;
}

// The file starts with this. Our names.
struct TargaHeader {
	unsigned char Info[8];
	unsigned short X, Y, Width, Height;
	unsigned char Depth;
	unsigned char Flags;
};

enum { TargaTopDown = 0x20 };

// 0x005F5B50
gfxImage *gfxLoadTargaImage(const char *name, bool mipmaps)
{
	Stream *stream = ASSETP->Open(TextureFolder, name, "tga", true, true);
	if (!stream)
		return 0;

	TargaHeader header;
	stream->ReadByte(header.Info, 8);
	stream->ReadShort(&header.X, 4);
	stream->ReadByte(&header.Depth, 2);

	if (header.Depth != 24 && header.Depth != 32) {
		Errorf("Targa '%s' isn't 24bpp or 32bpp", name);
		stream->Close();
		return 0;
	}

	int count = mipmaps && header.Width == header.Height ? 99 : 0;
	gfxImage *image = gfxImage::Create(header.Width, header.Height,
		header.Depth == 32 ? gfxImage::RGBA8888 : gfxImage::RGB888, count);
	int height = image->Height;
	int stride = image->BytesPerRow;
	unsigned char *dest = image->ImageData;
	if (header.Flags & TargaTopDown) {
		dest += image->BytesPerRow * (height - 1);
		stride = -stride;
	}

	if (header.Depth == 32) {
		for (; height; height--) {
			stream->Read(dest, image->BytesPerRow);
			for (int i = 0; i < image->BytesPerRow; i += 4) {
				unsigned char blue = dest[i], green = dest[i + 1], red = dest[i + 2];
				dest[i] = red;
				dest[i + 1] = green;
				dest[i + 2] = blue;
			}
			dest += stride;
		}
	} else {
		for (; height; height--) {
			stream->Read(dest, image->BytesPerRow);
			for (int i = 0; i < image->BytesPerRow; i += 3) {
				unsigned char blue = dest[i], green = dest[i + 1], red = dest[i + 2];
				dest[i] = red;
				dest[i + 1] = green;
				dest[i + 2] = blue;
			}
			dest += stride;
		}
	}
	stream->Close();

	if (mipmaps)
		image->GenerateMipmaps();
	image->SetOrder(gfxImage::BottomUp, true);
	return image;
}


enum {
	TexPA8 = 1,                  // 256 colours, alpha not used
	TexRGBA5551 = 6,
	TexI8 = 8,
	TexIA44 = 9,
	TexIA88 = 10,
	TexA8 = 11,
	TexPA8Alpha = 14,            // 256 colours with alpha
	TexPA4 = 15,                 // 16 colours, alpha not used
	TexPA4Alpha = 16,            // 16 colours with alpha
	TexRGB888 = 17,
	TexRGBA8888 = 18,
	TexDepth16 = 19,
	TexDepth24 = 20,
	TexDepth32 = 21,
	TexDXT1 = 22,
	TexDXT3 = 24,
	TexDXT5 = 26
};

struct TexHeader {
	unsigned short Width;
	unsigned short Height;
	unsigned short Type;
	unsigned short Mipmaps;
	unsigned short Unknown08;
	unsigned short TexEnvLow;
	unsigned short TexEnvHigh;
};

static void ReadPalette(Stream *stream, unsigned char *palette, int colors)
{
	for (int i = 0; i < colors; i++) {
		palette[i * 4 + 2] = (unsigned char)stream->GetCh();
		palette[i * 4 + 1] = (unsigned char)stream->GetCh();
		palette[i * 4] = (unsigned char)stream->GetCh();
		palette[i * 4 + 3] = (unsigned char)stream->GetCh();
	}
}

// 0x005F5DD0
gfxImage *gfxLoadTexImage(const char *name, bool mipmaps)
{
	Stream *stream = ASSETP->Open(TextureFolder, name, "tex", true, true);
	if (!stream)
		return 0;

	gfxImage *image = 0;
	gfxImage *level;
	TexHeader header;
	unsigned char palette[256][4];
	stream->Read(&header, sizeof(header));
	int levels = mipmaps ? header.Mipmaps : 1;

	switch (header.Type) {
	case TexPA8:
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGB888, levels - 1);
		level = image;
		ReadPalette(stream, palette[0], 256);
		do {
			int out = 0;
			for (int i = 0; i < level->Width * level->Height; i++) {
				unsigned char color = (unsigned char)stream->GetCh();
				level->ImageData[out++] = palette[color][0];
				level->ImageData[out++] = palette[color][1];
				level->ImageData[out++] = palette[color][2];
			}
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	case TexIA88:
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
		level = image;
		do {
			int out = 0;
			for (int i = 0; i < level->Width * level->Height; i++) {
				unsigned char alpha = (unsigned char)stream->GetCh();
				unsigned char gray = (unsigned char)stream->GetCh();
				level->ImageData[out++] = gray;
				level->ImageData[out++] = gray;
				level->ImageData[out++] = gray;
				level->ImageData[out++] = alpha;
			}
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	case TexIA44:
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
		level = image;
		do {
			int out = 0;
			for (int i = 0; i < level->Width * level->Height; i++) {
				unsigned char value = (unsigned char)stream->GetCh();
				unsigned char gray = (unsigned char)((value & 15) | value << 4);
				level->ImageData[out++] = gray;
				level->ImageData[out++] = gray;
				level->ImageData[out++] = gray;
				level->ImageData[out++] = value >> 4 | (value & 0xF0);
			}
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	case TexI8:
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGB888, levels - 1);
		level = image;
		do {
			int out = 0;
			for (int i = 0; i < level->Width * level->Height; i++) {
				unsigned char gray = (unsigned char)stream->GetCh();
				level->ImageData[out++] = gray;
				level->ImageData[out++] = gray;
				level->ImageData[out++] = gray;
			}
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	case TexA8:
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
		level = image;
		do {
			int out = 0;
			for (int i = 0; i < level->Width * level->Height; i++) {
				unsigned char alpha = (unsigned char)stream->GetCh();
				level->ImageData[out++] = 255;
				level->ImageData[out++] = 255;
				level->ImageData[out++] = 255;
				level->ImageData[out++] = alpha;
			}
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	case TexPA8Alpha:
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
		level = image;
		ReadPalette(stream, palette[0], 256);
		do {
			int out = 0;
			for (int i = 0; i < level->Width * level->Height; i++) {
				unsigned char color = (unsigned char)stream->GetCh();
				level->ImageData[out++] = palette[color][0];
				level->ImageData[out++] = palette[color][1];
				level->ImageData[out++] = palette[color][2];
				level->ImageData[out++] = palette[color][3];
			}
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	case TexPA4:
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGB888, levels - 1);
		level = image;
		ReadPalette(stream, palette[0], 16);
		do {
			int out = 0;
			for (int i = 0; i < level->Width * level->Height / 2; i++) {
				unsigned char colors = (unsigned char)stream->GetCh();
				int index = colors & 15;
				level->ImageData[out++] = palette[index][0];
				level->ImageData[out++] = palette[index][1];
				level->ImageData[out++] = palette[index][2];
				index = colors >> 4;
				level->ImageData[out++] = palette[index][0];
				level->ImageData[out++] = palette[index][1];
				level->ImageData[out++] = palette[index][2];
			}
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	case TexPA4Alpha:
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
		level = image;
		ReadPalette(stream, palette[0], 16);
		do {
			int out = 0;
			for (int i = 0; i < level->Width * level->Height / 2; i++) {
				unsigned char colors = (unsigned char)stream->GetCh();
				int index = colors & 15;
				level->ImageData[out++] = palette[index][0];
				level->ImageData[out++] = palette[index][1];
				level->ImageData[out++] = palette[index][2];
				level->ImageData[out++] = palette[index][3];
				index = colors >> 4;
				level->ImageData[out++] = palette[index][0];
				level->ImageData[out++] = palette[index][1];
				level->ImageData[out++] = palette[index][2];
				level->ImageData[out++] = palette[index][3];
			}
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	case TexRGB888: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGB888, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexRGBA8888: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexRGBA5551: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA5551, levels - 1);
		level = image;
		do {
			int size = level->BytesPerRow * level->Height;
			unsigned short *dest = (unsigned short *)level->ImageData;
			for (; size > 0; size -= 2) {
				stream->Read(dest, 2);
				// Red and blue change places.
				unsigned short pixel = *dest;
				*dest++ = (unsigned short)((pixel >> 10 & 31) | (pixel & 31) << 10 | (pixel & 0x83E0));
			}
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexDepth32: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::Depth32, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexDepth24: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::Depth24, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexDepth16: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::Depth16, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexDXT1: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::DXT1, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexDXT3: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::DXT3, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexDXT5: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::DXT5, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	default:
		Errorf("'%s' uses an unsupported .tex type: %d", name, header.Type);
		break;
	}
	stream->Close();

	if (image) {
		image->TexEnv = header.TexEnvHigh << 16 | header.TexEnvLow;
		for (level = image; level; level = level->Next)
			level->TexEnv = image->TexEnv;
	}
	image->SetOrder(gfxImage::BottomUp, true);
	return image;
}

// 0x005F7130
gfxImage *gfxLoadBmpImage(const char *name, bool mipmaps)
{
	enum { OldHeaderSize = 12 };                         // that of OS/2, with 16 bits for width and height

	Stream *stream = ASSETP->Open(TextureFolder, name, "bmp", true, true);
	if (!stream)
		return 0;

	unsigned short magic;
	int fileSize, reserved, dataOffset;
	stream->ReadShort(&magic, 1);
	stream->ReadInt(&fileSize, 1);
	stream->ReadInt(&reserved, 1);
	stream->ReadInt(&dataOffset, 1);
	if (magic != 0x4D42) {
		Errorf("Bitmap '%s' isn't a valid bitmap: %x != %x.", name, magic, 0x4D42);
		stream->Close();
		return 0;
	}

	int headerSize, width, height, compression = 0;
	unsigned short planes, bitCount;
	stream->ReadInt(&headerSize, 1);
	if (headerSize == OldHeaderSize) {
		unsigned short size[2];
		stream->ReadShort(size, 2);
		width = size[0];
		height = size[1];
		stream->ReadShort(&planes, 1);
		stream->ReadShort(&bitCount, 1);
	} else {
		stream->ReadInt(&width, 1);
		stream->ReadInt(&height, 1);
		stream->ReadShort(&planes, 1);
		stream->ReadShort(&bitCount, 1);
		stream->ReadInt(&compression, 1);
	}
	if (width & 1)
		width++;

	if (bitCount != 24) {
		Errorf("Bitmap '%s' isn't 24bpp", name);
		stream->Close();
		return 0;
	}
	if (compression) {
		Errorf("Don't support compression on bitmap '%s'", name);
		stream->Close();
		return 0;
	}

	gfxImage *image = gfxImage::Create(width, height, gfxImage::RGB888, 0);
	stream->Seek(dataOffset);
	unsigned char *row = image->ImageData;
	for (int i = image->Height; i; i--) {
		unsigned char *dest = row;
		for (int j = image->Width; j; j--) {
			dest[2] = (unsigned char)stream->FastGetCh();
			dest[1] = (unsigned char)stream->FastGetCh();
			dest[0] = (unsigned char)stream->FastGetCh();
			dest += 3;
		}
		row += image->BytesPerRow;
	}
	stream->Close();

	if (mipmaps)
		image->GenerateMipmaps();
	image->SetOrder(gfxImage::BottomUp, true);
	return image;
}

// 0x005F75E0
gfxImage *gfxLoadImageAll(const char *name, bool mipmaps, bool quiet)
{
	gfxImage *image;
	const char *extension = strrchr(name, '.');
	if (!extension || !stricmp(extension, ".tex")) {
		image = gfxLoadTexImage(name, mipmaps);
		if (image)
			return image;
	}
	if (!extension || !stricmp(extension, ".tga")) {
		image = gfxLoadTargaImage(name, mipmaps);
		if (image)
			return image;
	}
	if (extension && !stricmp(extension, ".ipu")) {
		char targa[256];
		strcpy(targa, name);
		strcpy(strrchr(targa, '.'), ".tga");
		image = gfxLoadTargaImage(targa, mipmaps);
		if (image)
			return image;
	}
	if (!extension || !stricmp(extension, ".bmp")) {
		image = gfxLoadBmpImage(name, mipmaps);
		if (image)
			return image;
	}
	if (!quiet)
		Warningf("Texture '%s' not found.", name);
	return 0;
}
