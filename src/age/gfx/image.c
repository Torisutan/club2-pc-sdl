// Names: the Midtown Madness 2 linker map (image.obj). The order of the functions is the same.
#include "gfx/image.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"


extern int CurrentHeap;

unsigned char gfxImage::sm_bppByType[] = { 0, 32, 24, 16, 16, 8, 4, 32, 24, 16, 4, 8, 8, 16, 8, 8, 8 };	// 0x00675038
gfxImage *gfxImage::sm_Font;                             // 0x0085AE78
int gfxImageHeap = 1;                                    // 0x00675530

// Our names.
bool LowFont = true;                                     // 0x00675448
bool NarrowFont = true;
extern const unsigned char FontBits[127][8];

// 0x005F3E70
gfxImage::~gfxImage()
{
	delete[] ImageData;
	if (!Next)
		delete[] PaletteData;
	if (Next) {
		Next->Release();
		Next = 0;
	}
}

// 0x005F3EB0
gfxImage *gfxImage::Create(int width, int height, gfxImageFormat type, int mipmaps)
{
	int heap = CurrentHeap;
	CurrentHeap = gfxImageHeap;
#line 53
	gfxImage *image = NEW gfxImage;
	image->Width = width;
	image->Height = height;
	image->BytesPerRow = width * sm_bppByType[type] >> 3;
	image->Type = type;
#line 58
	image->ImageData = NEW unsigned char[image->BytesPerRow * height];
	image->TexEnv = 0;

#line 62
	image->PaletteData = type == PA4 || type == PA8 ? NEW unsigned char[(type == PA4 ? 16 : 256) * 4] : 0;
	if (mipmaps && width > 1 && height > 1) {
		image->Next = Create(width >> 1, height >> 1, type, mipmaps - 1);
		if (image->Next && image->PaletteData) {
			delete[] image->PaletteData;
			image->PaletteData = image->Next->PaletteData;
		}
	}
	CurrentHeap = heap;
	return image;
}

// 0x005F3FC0
void gfxImage::SetOrder(unsigned char order, bool mipmaps)
{
	Order = order;
	if (mipmaps && Next)
		Next->SetOrder(order, mipmaps);
}

// 0x005F3FE0
gfxImage *gfxImage::GetFont(int &width, int &height)
{
	if (!sm_Font) {
		if (datArgParser::Get("goblind") || datArgParser::Get("smallfont"))
			LowFont = NarrowFont = true;
		if (datArgParser::Get("bigfont"))
			LowFont = NarrowFont = false;
		if (datArgParser::Get("nothinfont"))
			NarrowFont = false;
		else if (datArgParser::Get("thinfont"))
			NarrowFont = true;

		height = LowFont ? 8 : 16;
		width = NarrowFont ? 8 : 16;
		sm_Font = Create(width * 16, height * 8, RGBA5551, 0);
		for (int i = 0; i < 127; i++) {
			unsigned short *dest = (unsigned short *)(sm_Font->ImageData + ((i >> 4) << (LowFont ? 3 : 4)) * sm_Font->BytesPerRow) +
				((i & 15) << (NarrowFont ? 3 : 4));
			const unsigned char *bits = FontBits[i];
			for (int j = 0; j < 8; j++, bits++) {
				dest[0] = *bits & 0x80 ? 0xFFFF : 0;
				dest[1] = *bits & 0x40 ? 0xFFFF : 0;
				dest[2] = *bits & 0x20 ? 0xFFFF : 0;
				dest[3] = *bits & 0x10 ? 0xFFFF : 0;
				dest[4] = *bits & 0x08 ? 0xFFFF : 0;
				dest[5] = *bits & 0x04 ? 0xFFFF : 0;
				dest[6] = *bits & 0x02 ? 0xFFFF : 0;
				dest[7] = *bits & 0x01 ? 0xFFFF : 0;
				if (!NarrowFont) {
					dest[15] = dest[14] = dest[7];
					dest[13] = dest[12] = dest[6];
					dest[11] = dest[10] = dest[5];
					dest[9] = dest[8] = dest[4];
					dest[7] = dest[6] = dest[3];
					dest[5] = dest[4] = dest[2];
					dest[3] = dest[2] = dest[1];
					dest[1] = dest[0];
				}
				if (!LowFont) {
					const unsigned short *source = dest;
					dest = (unsigned short *)((char *)dest + sm_Font->BytesPerRow);
					for (int k = 0; k < (NarrowFont ? 8 : 16); k++)
						dest[k] = source[k];
				}
				dest = (unsigned short *)((char *)dest + sm_Font->BytesPerRow);
			}
		}
	}
	return sm_Font;
}

// 0x005F42B0
void gfxImage::Halve()
{
	int height = Height;
	int stride = BytesPerRow;
	Width >>= 1;
	Height >>= 1;
	int size = sm_bppByType[Type] >> 3;
	BytesPerRow = Width * size;
	const unsigned char *source = ImageData;
	unsigned char *dest = ImageData;
	while (height) {
		for (int i = 0; i < Width; i++)
			for (int j = 0; j < size; j++)
				dest[i * size + j] = source[i * 2 * size + j];
		height -= 2;
		dest += BytesPerRow;
		source += stride * 2;
	}
	if (Next) {
		if (Next->Width > 1 && Next->Height > 1) {
			Next->Halve();
		} else {
			delete Next->ImageData;
			Next = 0;
		}
	}
}

// 0x005F43B0
void gfxImage::GenerateMipmaps()
{
	if (Type == PA4 || Type == PA8) {
		Errorf("gfxImage::GenerateMipmaps - Can't autogenerate palettized texture mipmaps yet.");
		return;
	}
	if (Type == DXT1) {
		Errorf("gfxImage::GenerateMipmaps - Can't autogenerate comp texture mipmaps yet.");
		return;
	}
	if (Next) {
		int size = sm_bppByType[Type] >> 3;
		int width = Next->Width;
		int height = Next->Height;
		unsigned char *source = ImageData;
		unsigned char *dest = Next->ImageData;
		for (; height; height--) {
			for (int j = 0; j < width; j++)
				for (int k = 0; k < size; k++)
					dest[j * size + k] = (source[j * 2 * size + k] + source[(j * 2 + 1) * size + k] + source[BytesPerRow + j * 2 * size + k] +
						source[BytesPerRow + (j * 2 + 1) * size + k]) >> 2;
			dest += BytesPerRow >> 1;
			source += BytesPerRow * 2;
		}
		Next->GenerateMipmaps();
	}
}

// 0x005F4500
void gfxImage::Scale(int width, int height)
{
	if (Type != RGB888 && Type != RGBA8888 && Type != Depth16) {
		Errorf("gfxImage::Scale - Only 24 bit and 32 bit images are handled.");
		return;
	}

	unsigned int y = 0;
	int stepX = ((Width << 15) - 0x8000) / (width - 1) - 1;
	int stepY = ((Height << 15) - 0x8000) / (height - 1) - 1;
	int bytesPerRow = width * sm_bppByType[Type] >> 3;
#line 496
	unsigned char *data = NEW unsigned char[bytesPerRow * height];
	unsigned char *dest = data;
	Width = width;
	Height = height;
	for (; height; height--) {
		const unsigned char *upper = ImageData + (y >> 15) * BytesPerRow;
		const unsigned char *lower = upper + BytesPerRow;
		unsigned int bottom = y & 0x7FFF;
		unsigned int top = 0x8000 - bottom;
		unsigned int x = 0;
		if (Type == RGB888) {
			for (int i = width; i; i--) {
				unsigned int column = x >> 15;
				unsigned int right = x & 0x7FFF;
				unsigned int left = 0x8000 - right;
				unsigned int topLeft = left * top >> 15;
				unsigned int topRight = right * top >> 15;
				unsigned int bottomRight = right * bottom >> 15;
				unsigned int bottomLeft = left * bottom >> 15;
				unsigned int red = (upper[column * 3] * topLeft + upper[column * 3 + 3] * topRight +
					lower[column * 3] * bottomLeft + lower[column * 3 + 3] * bottomRight) >> 15;
				unsigned int green = (upper[column * 3 + 1] * topLeft + upper[column * 3 + 4] * topRight +
					lower[column * 3 + 1] * bottomLeft + lower[column * 3 + 4] * bottomRight) >> 15;
				unsigned int blue = (upper[column * 3 + 2] * topLeft + upper[column * 3 + 5] * topRight +
					lower[column * 3 + 2] * bottomLeft + lower[column * 3 + 5] * bottomRight) >> 15;
				dest[0] = red;
				dest[1] = green;
				dest[2] = blue;
				dest += 3;
				x += stepX;
			}
		} else if (Type == RGBA8888) {
			for (int i = width; i; i--) {
				unsigned int column = x >> 15;
				unsigned int right = x & 0x7FFF;
				unsigned int left = 0x8000 - right;
				unsigned int topLeft = left * top >> 15;
				unsigned int topRight = right * top >> 15;
				unsigned int bottomRight = right * bottom >> 15;
				unsigned int bottomLeft = left * bottom >> 15;
				unsigned int red = (upper[column * 4] * topLeft + upper[column * 4 + 4] * topRight +
					lower[column * 4] * bottomLeft + lower[column * 4 + 4] * bottomRight) >> 15;
				unsigned int green = (upper[column * 4 + 1] * topLeft + upper[column * 4 + 5] * topRight +
					lower[column * 4 + 1] * bottomLeft + lower[column * 4 + 5] * bottomRight) >> 15;
				unsigned int blue = (upper[column * 4 + 2] * topLeft + upper[column * 4 + 6] * topRight +
					lower[column * 4 + 2] * bottomLeft + lower[column * 4 + 6] * bottomRight) >> 15;
				unsigned int alpha = (upper[column * 4 + 3] * topLeft + upper[column * 4 + 7] * topRight +
					lower[column * 4 + 3] * bottomLeft + lower[column * 4 + 7] * bottomRight) >> 15;
				dest[0] = red;
				dest[1] = green;
				dest[2] = blue;
				dest[3] = alpha;
				dest += 4;
				x += stepX;
			}
		} else if (Type == Depth16) {
			for (int i = width; i; i--) {
				unsigned int column = x >> 15;
				unsigned int right = x & 0x7FFF;
				unsigned int left = 0x8000 - right;
				const unsigned short *a = (const unsigned short *)upper;
				const unsigned short *b = (const unsigned short *)lower;
				*(unsigned short *)dest = (a[column] * (left * top >> 15) + a[column + 1] * (right * top >> 15) + b[column] * (left * bottom >> 15) +
					b[column + 1] * (right * bottom >> 15)) >> 15;
				dest += 2;
				x += stepX;
			}
		}
		y += stepY;
	}
	delete[] ImageData;
	ImageData = data;
	BytesPerRow = bytesPerRow;
}

// 0x005F4A00
void gfxImage::Flip()
{
	for (int i = 0; i < Height >> 1; i++) {
		unsigned char *top = ImageData + i * BytesPerRow;
		unsigned char *bottom = ImageData + (Height - 1 - i) * BytesPerRow;
		for (int j = 0; j < BytesPerRow; j++) {
			unsigned char value = top[j];
			top[j] = bottom[j];
			bottom[j] = value;
		}
	}
}

// 0x005F4A60
void gfxImage::Reformat(gfxImageFormat type, bool useAlpha)
{
	if (Type == type)
		return;

	unsigned int count = Width * Height;
#line 662
	unsigned char *data = type == RGB888 ? NEW unsigned char[count * 3] : NEW unsigned char[count * 4];
	unsigned char *source = ImageData;
	unsigned char *dest = data;
	if (type == RGB888)
		BytesPerRow = Width * 3;
	else
		BytesPerRow = Width * 4;
	const unsigned char *color;
	unsigned char alpha;
	if (Type == PA4) {
		count >>= 1;
		if (type == RGB888) {
			if (!count) {
				color = PaletteData + (*source & 15) * 4;
				alpha = useAlpha ? color[3] : 255;
				*dest++ = color[0] * alpha / 255;
				*dest++ = color[1] * alpha / 255;
				*dest++ = color[2] * alpha / 255;
			} else do {
				color = PaletteData + (*source & 15) * 4;
				alpha = useAlpha ? color[3] : 255;
				*dest++ = color[0] * alpha / 255;
				*dest++ = color[1] * alpha / 255;
				*dest++ = color[2] * alpha / 255;
				color = PaletteData + (*source++ >> 4) * 4;
				alpha = useAlpha ? color[3] : 255;
				*dest++ = color[0] * alpha / 255;
				*dest++ = color[1] * alpha / 255;
				*dest++ = color[2] * alpha / 255;
			} while (--count);
		} else {
			if (!count) {
				color = PaletteData + (*source & 15) * 4;
				*dest++ = color[0];
				*dest++ = color[1];
				*dest++ = color[2];
				*dest++ = color[3];
			} else do {
				color = PaletteData + (*source & 15) * 4;
				*dest++ = color[0];
				*dest++ = color[1];
				*dest++ = color[2];
				*dest++ = color[3];
				color = PaletteData + (*source++ >> 4) * 4;
				*dest++ = color[0];
				*dest++ = color[1];
				*dest++ = color[2];
				*dest++ = color[3];
			} while (--count);
		}
	} else if (Type == PA8) {
		if (type == RGB888) {
			do {
				color = PaletteData + *source++ * 4;
				alpha = useAlpha ? color[3] : 255;
				*dest++ = color[0] * alpha / 255;
				*dest++ = color[1] * alpha / 255;
				*dest++ = color[2] * alpha / 255;
			} while (--count);
		} else {
			do {
				color = PaletteData + *source++ * 4;
				*dest++ = color[0];
				*dest++ = color[1];
				*dest++ = color[2];
				*dest++ = color[3];
			} while (--count);
		}
	}
	Type = type;
	delete[] ImageData;
	ImageData = data;
	if (Next) {
		Next->Reformat(type, false);
	} else {
		delete[] PaletteData;
		PaletteData = 0;
	}
}

// 0x005F4E40
void gfxImage::FreeFont()
{
	if (!sm_Font->Release())
		sm_Font = 0;
}
