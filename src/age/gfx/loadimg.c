// Names: loadimg.obj in the Midtown Madness 2 linker map. The exe has no name for this file.
#include "gfx/loadimg.h"
#include "gfx/image.h"
#include "gfx/texture.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include <string.h>
#include <windows.h>


const char *TextureFolder = "texture";                   // our name; loadbink.c uses it too
gfxImage *(*gfxLoadImage)(const char *name, bool mipmaps, bool quiet) = gfxLoadImageAll;	// 0x006754C4
bool g_Allow8BitImages;                                  // 0x0085B1A8
bool gfxAllow4BitImages;
bool gfxAllowGrayImages;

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

	int count = mipmaps && header.Width == header.Height ? 99 : 0;
	gfxImage *image = gfxImage::Create(header.Width, header.Height,
		header.Depth == 32 ? gfxImage::RGBA8888 : header.Depth == 24 ? gfxImage::RGB888 : gfxImage::PA8, count);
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
	} else if (header.Depth == 24) {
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
	} else {
		for (int i = 0; i < 256; i++) {
			int blue = stream->GetCh();
			int green = stream->GetCh();
			int red = stream->GetCh();
			unsigned char *entry = image->PaletteData + i * 4;
			entry[0] = red;
			entry[1] = green;
			entry[2] = blue;
			entry[3] = 255;
		}
		for (; height; height--) {
			stream->Read(dest, image->BytesPerRow);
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
		palette[i * 4 + 2] = stream->GetCh();
		palette[i * 4 + 1] = stream->GetCh();
		palette[i * 4] = stream->GetCh();
		palette[i * 4 + 3] = stream->GetCh();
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
		if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGB888, levels - 1);
			level = image;
			ReadPalette(stream, palette[0], 256);
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height; i++) {
					unsigned char color = stream->GetCh();
					level->ImageData[out++] = palette[color][0];
					level->ImageData[out++] = palette[color][1];
					level->ImageData[out++] = palette[color][2];
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			ReadPalette(stream, image->PaletteData, 256);
			do {
				stream->Read(level->ImageData, level->BytesPerRow * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexIA88:
		if (gfxAllowGrayImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::IA88, levels - 1);
			level = image;
			do {
				stream->Read(level->ImageData, level->BytesPerRow * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
			level = image;
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height; i++) {
					unsigned char alpha = stream->GetCh();
					unsigned char gray = stream->GetCh();
					level->ImageData[out++] = gray;
					level->ImageData[out++] = gray;
					level->ImageData[out++] = gray;
					level->ImageData[out++] = alpha;
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexIA44:
		if (gfxAllowGrayImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::IA44, levels - 1);
			level = image;
			do {
				stream->Read(level->ImageData, level->Width * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		} else if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
			level = image;
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height; i++) {
					unsigned char value = stream->GetCh();
					unsigned char gray = value & 15 | value << 4;
					level->ImageData[out++] = gray;
					level->ImageData[out++] = gray;
					level->ImageData[out++] = gray;
					level->ImageData[out++] = value >> 4 | value & 0xF0;
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			for (int i = 0; i < 256; i++) {
				unsigned char gray = i & 15 | i << 4;
				image->PaletteData[i * 4 + 2] = gray;
				image->PaletteData[i * 4 + 1] = gray;
				image->PaletteData[i * 4] = gray;
				image->PaletteData[i * 4 + 3] = i >> 4 | i & 0xF0;
			}
			do {
				stream->Read(level->ImageData, level->BytesPerRow * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexI8:
		if (gfxAllowGrayImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::I8, levels - 1);
			level = image;
			do {
				stream->Read(level->ImageData, level->Width * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		} else if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGB888, levels - 1);
			level = image;
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height; i++) {
					unsigned char gray = stream->GetCh();
					level->ImageData[out++] = gray;
					level->ImageData[out++] = gray;
					level->ImageData[out++] = gray;
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			for (int i = 0; i < 256; i++) {
				image->PaletteData[i * 4 + 2] = i;
				image->PaletteData[i * 4 + 1] = i;
				image->PaletteData[i * 4] = i;
				image->PaletteData[i * 4 + 3] = 255;
			}
			do {
				stream->Read(level->ImageData, level->Width * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexA8:
		if (gfxAllowGrayImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::A8, levels - 1);
			level = image;
			do {
				stream->Read(level->ImageData, level->Width * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		} else if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
			level = image;
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height; i++) {
					unsigned char alpha = stream->GetCh();
					level->ImageData[out++] = 255;
					level->ImageData[out++] = 255;
					level->ImageData[out++] = 255;
					level->ImageData[out++] = alpha;
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			for (int i = 0; i < 256; i++) {
				image->PaletteData[i * 4 + 2] = 255;
				image->PaletteData[i * 4 + 1] = 255;
				image->PaletteData[i * 4] = 255;
				image->PaletteData[i * 4 + 3] = i * 255 / 255;
			}
			do {
				stream->Read(level->ImageData, level->Width * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexPA8Alpha:
		if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
			level = image;
			ReadPalette(stream, palette[0], 256);
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height; i++) {
					unsigned char color = stream->GetCh();
					level->ImageData[out++] = palette[color][0];
					level->ImageData[out++] = palette[color][1];
					level->ImageData[out++] = palette[color][2];
					level->ImageData[out++] = palette[color][3];
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			ReadPalette(stream, image->PaletteData, 256);
			do {
				stream->Read(level->ImageData, level->Width * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexPA4:
		if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGB888, levels - 1);
			level = image;
			ReadPalette(stream, palette[0], 16);
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height / 2; i++) {
					unsigned char colors = stream->GetCh();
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
		} else if (!gfxAllow4BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			ReadPalette(stream, image->PaletteData, 16);
			for (int i = 16; i < 256; i++) {
				unsigned char *color = image->PaletteData + i * 4;
				color[0] = 0;
				color[1] = 0;
				color[2] = 0;
				color[3] = 255;
			}
			do {
				int size = level->Width * level->Height;
				unsigned char *dest = level->ImageData;
				for (; size > 1; size -= 2) {
					unsigned char colors = stream->GetCh();
					*dest++ = colors & 15;
					*dest++ = colors >> 4;
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA4, levels - 1);
			level = image;
			ReadPalette(stream, image->PaletteData, 16);
			do {
				stream->Read(level->ImageData, level->Width * level->Height / 2);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexPA4Alpha:
		if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
			level = image;
			ReadPalette(stream, palette[0], 16);
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height / 2; i++) {
					unsigned char colors = stream->GetCh();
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
		} else if (!gfxAllow4BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			ReadPalette(stream, image->PaletteData, 16);
			for (int i = 16; i < 256; i++) {
				unsigned char *color = image->PaletteData + i * 4;
				color[0] = 0;
				color[1] = 0;
				color[2] = 0;
				color[3] = 255;
			}
			do {
				int size = level->Width * level->Height;
				unsigned char *dest = level->ImageData;
				for (; size > 1; size -= 2) {
					unsigned char colors = stream->GetCh();
					*dest++ = colors & 15;
					*dest++ = colors >> 4;
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA4, levels - 1);
			level = image;
			ReadPalette(stream, image->PaletteData, 16);
			do {
				stream->Read(level->ImageData, level->Width * level->Height / 2);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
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
				*dest++ = pixel >> 10 & 31 | (pixel & 31) << 10 | pixel & 0x83E0;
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
	Stream *stream = ASSETP->Open(TextureFolder, name, "bmp", true, true);
	if (!stream)
		return 0;

	BITMAPFILEHEADER file;
	stream->ReadShort(&file.bfType, 1);
	stream->ReadInt(&file.bfSize, 1);
	stream->ReadShort(&file.bfReserved1, 1);
	stream->ReadShort(&file.bfReserved2, 1);
	stream->ReadInt(&file.bfOffBits, 1);
	if (file.bfType != 0x4D42) {
		Errorf("Bitmap '%s' isn't a valid bitmap: %x != %x.", name, file.bfType, 0x4D42);
		stream->Close();
		return 0;
	}

	BITMAPINFOHEADER info;
	stream->ReadInt(&info.biSize, 1);
	stream->ReadInt(&info.biWidth, 1);
	stream->ReadInt(&info.biHeight, 1);
	stream->ReadShort(&info.biPlanes, 1);
	stream->ReadShort(&info.biBitCount, 1);
	stream->ReadInt(&info.biCompression, 1);
	stream->ReadInt(&info.biSizeImage, 1);
	stream->ReadInt(&info.biXPelsPerMeter, 1);
	stream->ReadInt(&info.biYPelsPerMeter, 1);
	stream->ReadInt(&info.biClrUsed, 1);
	stream->ReadInt(&info.biClrImportant, 1);

	int entrySize = 4;
	if (info.biSize == sizeof(BITMAPCOREHEADER)) {
		BITMAPCOREHEADER core = *(BITMAPCOREHEADER *)&info;
		info.biWidth = core.bcWidth;
		info.biHeight = core.bcHeight;
		info.biBitCount = core.bcBitCount;
		entrySize = 3;
	}
	if (info.biWidth & 1)
		info.biWidth++;

	if (info.biBitCount != 8 && info.biBitCount != 24) {
		Errorf("Bitmap '%s' isn't 8bpp or 24bpp", name);
		stream->Close();
		return 0;
	}
	if (info.biCompression != BI_RGB) {
		Errorf("Don't support compression on bitmap '%s'", name);
		stream->Close();
		return 0;
	}

	gfxImage *image = gfxImage::Create(info.biWidth, info.biHeight, info.biBitCount == 8 ? gfxImage::PA8 : gfxImage::RGB888, 0);
	if (info.biBitCount == 8) {
		for (int i = 0; i < 256 * 4; i += 4) {
			unsigned char entry[4];
			stream->ReadByte(entry, entrySize);
			image->PaletteData[i] = entry[2];
			image->PaletteData[i + 1] = entry[1];
			image->PaletteData[i + 2] = entry[0];
			image->PaletteData[i + 3] = 255;
		}
		stream->Seek(file.bfOffBits);
		unsigned char *dest = image->ImageData;
		for (int j = image->Height; j; j--) {
			stream->ReadByte(dest, image->Width);
			dest += image->BytesPerRow;
		}
	} else {
		stream->Seek(file.bfOffBits);
		unsigned char *row = image->ImageData;
		for (int i = image->Height; i; i--) {
			unsigned char *dest = row;
			for (int j = image->Width; j; j--) {
				dest[2] = stream->FastGetCh();
				dest[1] = stream->FastGetCh();
				dest[0] = stream->FastGetCh();
				dest += 3;
			}
			row += image->BytesPerRow;
		}
	}
	stream->Close();

	if (mipmaps)
		image->GenerateMipmaps();
	image->SetOrder(gfxImage::BottomUp, true);
	return image;
}

// 0x005F7490
gfxImage *gfxLoadSprImage(const char *name, bool mipmaps)
{
	Stream *stream = ASSETP->Open(TextureFolder, name, "spr", true, true);
	if (stream) {
		if (stream->GetCh() == 'S' && stream->GetCh() == 'P' && stream->GetCh() == 'R') {
			unsigned short version, width, height, colors;
			stream->ReadShort(&version, 1);
			stream->ReadShort(&width, 1);
			stream->ReadShort(&height, 1);
			gfxImage *image = gfxImage::Create(width, height, gfxImage::PA8, 0);
			stream->ReadShort(&colors, 1);
			for (int i = 0; i < 256 * 4; i += 4) {
				unsigned char entry[3];
				stream->ReadByte(entry, 3);
				image->PaletteData[i] = entry[0];
				image->PaletteData[i + 1] = entry[1];
				image->PaletteData[i + 2] = entry[2];
				image->PaletteData[i + 3] = 255;
			}
			stream->ReadByte(image->ImageData, width * height);
			if (!g_Allow8BitImages)
				image->Reformat(gfxImage::RGB888, false);
			stream->Close();
			if (mipmaps)
				image->GenerateMipmaps();
			return image;
		}
		stream->Close();
	}
	return 0;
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
	if (!extension || !stricmp(extension, ".spr")) {
		image = gfxLoadSprImage(name, mipmaps);
		if (image)
			return image;
	}
	if (!quiet)
		Warningf("Texture '%s' not found.", name);
	return 0;
}
