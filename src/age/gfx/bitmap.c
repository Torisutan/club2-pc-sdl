// Names: gfxBitmap in the Midtown Madness 2 linker map (texture.obj there).
#include "gfx/bitmap.h"
#include "gfx/image.h"
#include "core/new.h"
#include "core/output.h"
#include "data/callback.h"


extern datCallbackArray ResetCallbacks;                  // our name

gfxBitmap *gfxBitmap::sm_First;                          // 0x0085AE80

// 0x005F4E80
gfxBitmap::~gfxBitmap()
{
	delete[] Pixels;
	delete[] Name;

	gfxBitmap **link = &sm_First;
	while (*link && *link != this)
		link = &(*link)->Next;
	*link = Next;
}

// The copy has the colours multiplied by the alpha. Our name.
// 0x005F4ED0
static void CopyWithAlpha(unsigned char *dest, const unsigned char *source, int width)
{
	for (; width; width--) {
		dest[0] = (unsigned char)((source[3] * (float)source[0]) * (1.0f / 255.0f));
		dest[1] = (unsigned char)((source[3] * (float)source[1]) * (1.0f / 255.0f));
		dest[2] = (unsigned char)((source[3] * (float)source[2]) * (1.0f / 255.0f));
		dest[3] = 255;
		dest += 4;
		source += 4;
	}
}

// 0x005F4F80
void gfxBitmap::KillAll()
{
	while (sm_First)
		sm_First->Release();
}

// 0x005F4FC0
gfxBitmap::gfxBitmap(gfxImage *image, unsigned char *pixels)
{
	Pixels = pixels;
	Width = image->Width;
	Height = image->Height;
	Next = sm_First;
	if (!sm_First)
		ResetCallbacks.Add(datCallback(KillAll));
	sm_First = this;
	RefCount = 1;
	Name = 0;
}

// 0x005F5030
gfxBitmap *gfxBitmap::Create(gfxImage *image)
{
	if (image->Order == gfxImage::BottomUp) {
		image->Flip();
		image->SetOrder(gfxImage::TopDown, true);
	}

	if (image->Type != gfxImage::RGB888 && image->Type != gfxImage::RGBA8888)
		Quitf("Unsupported source image format");
	unsigned char *pixels = NEW unsigned char[image->Width * image->Height * 4];
	for (int i = 0; i < image->Height; i++) {
		const unsigned char *source = image->ImageData + i * image->BytesPerRow;
		unsigned char *dest = pixels + i * image->Width * 4;
		if (image->Type == gfxImage::RGBA8888)
			CopyWithAlpha(dest, source, image->Width);
		else {
			for (int j = 0; j < image->Width; j++) {
				dest[j * 4] = source[j * 3];
				dest[j * 4 + 1] = source[j * 3 + 1];
				dest[j * 4 + 2] = source[j * 3 + 2];
				dest[j * 4 + 3] = 255;
			}
		}
	}
	return NEW gfxBitmap(image, pixels);
}
