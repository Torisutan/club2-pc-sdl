// The file name is ours.
#include "gfx/loadimg.h"
#include "gfx/image.h"
#include "data/stream.h"


// The fields of BITMAPFILEHEADER and BITMAPINFOHEADER.
struct BmpHeader {
	unsigned short Type;
	unsigned int Size;
	unsigned short Reserved1;
	unsigned short Reserved2;
	unsigned int OffBits;
	unsigned int InfoSize;
	int Width;
	int Height;
	unsigned short Planes;
	unsigned short BitCount;
	unsigned int Compression;
	unsigned int SizeImage;
	int XPelsPerMeter;
	int YPelsPerMeter;
	unsigned int ClrUsed;
	unsigned int ClrImportant;
};

// 0x005F5720
void gfxWriteBmpHeader(Stream *stream, int width, int height)
{
	BmpHeader header;
	header.Type = 0x4D42;
	header.Size = width * height * 3 + 54;
	header.Reserved1 = 0;
	header.Reserved2 = 0;
	header.OffBits = 54;
	header.InfoSize = 40;
	header.Width = width;
	header.Height = height;
	header.Planes = 1;
	header.BitCount = 24;
	header.Compression = 0;
	header.SizeImage = 0;
	header.XPelsPerMeter = width;
	header.YPelsPerMeter = height;
	header.ClrUsed = 0x1000000;
	header.ClrImportant = 0;

	stream->WriteShort(&header.Type, 1);
	stream->WriteInt(&header.Size, 1);
	stream->WriteShort(&header.Reserved1, 1);
	stream->WriteShort(&header.Reserved2, 1);
	stream->WriteInt(&header.OffBits, 1);
	stream->WriteInt(&header.InfoSize, 1);
	stream->WriteInt(&header.Width, 1);
	stream->WriteInt(&header.Height, 1);
	stream->WriteShort(&header.Planes, 1);
	stream->WriteShort(&header.BitCount, 1);
	stream->WriteInt(&header.Compression, 1);
	stream->WriteInt(&header.SizeImage, 1);
	stream->WriteInt(&header.XPelsPerMeter, 1);
	stream->WriteInt(&header.YPelsPerMeter, 1);
	stream->WriteInt(&header.ClrUsed, 1);
	stream->WriteInt(&header.ClrImportant, 1);
}

// 0x005F5880
void gfxWriteBmpPixels(Stream *stream, const gfxImage *image)
{
	int width = image->Width;
	int height = image->Height;
	int type = image->Type;
	if (type == gfxImage::RGBA8888) {
		for (int y = 0; y < height; y++) {
			int padding = 0;
			for (int x = 0; x < width; x++) {
				const unsigned char *pixel = image->ImageData + (y * width + x) * 4;
				stream->FastPutCh(pixel[2]);
				stream->FastPutCh(pixel[1]);
				stream->FastPutCh(pixel[0]);
				if (--padding < 0)
					padding = 3;
			}
			for (; padding > 0; padding--)
				stream->FastPutCh(0);
		}
	} else if (type == gfxImage::RGB888) {
		unsigned char zero = 0;
		for (int y = 0; y < height; y++) {
			int padding = 0;
			for (int x = 0; x < width; x++) {
				const unsigned char *pixel = image->ImageData + (y * width + x) * 3;
				stream->Write(&pixel[2], 1);
				stream->Write(&pixel[1], 1);
				stream->Write(&pixel[0], 1);
				if (--padding < 0)
					padding = 3;
			}
			for (; padding > 0; padding--)
				stream->Write(&zero, 1);
		}
	} else if (type == gfxImage::RGB555 || type == gfxImage::RGBA5551) {
		for (int y = 0; y < height; y++) {
			for (int x = 0; x < width; x++) {
				int offset = (y * width + x) * 2;
				unsigned short pixel = (unsigned short)(image->ImageData[offset + 1] << 8 | image->ImageData[offset]);
				unsigned char color[3];
				unsigned char blue = pixel & 0x1F;
				unsigned char green = pixel >> 5 & 0x3F;
				unsigned char red = pixel >> 11;
				color[0] = (unsigned char)(blue << 3 | blue >> 2);
				color[1] = (unsigned char)(green << 2 | green >> 4);
				color[2] = (unsigned char)(red << 3 | red >> 2);
				stream->Write(color, 3);
			}
		}
	}
}
