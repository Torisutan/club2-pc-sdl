// Names: gfxBitmap in the Midtown Madness 2 linker map (texture.obj there).
#include "gfx/bitmap.h"
#include "gfx/copy.h"
#include "gfx/dx9pipe.h"
#include "gfx/image.h"
#include "core/new.h"
#include "core/output.h"
#include "data/callback.h"


extern datCallbackArray ResetCallbacks;                  // our name

gfxBitmap *gfxBitmap::sm_First;                          // 0x0085AE80

// 0x005F4E80
gfxBitmap::~gfxBitmap()
{
	Surface->Release();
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
		dest[0] = (unsigned char)((source[3] * (float)source[2]) * (1.0f / 255.0f));
		dest[1] = (unsigned char)((source[3] * (float)source[1]) * (1.0f / 255.0f));
		dest[2] = (unsigned char)((source[3] * (float)source[0]) * (1.0f / 255.0f));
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
gfxBitmap::gfxBitmap(gfxImage *image, IDirect3DSurface9 *surface)
{
	Surface = surface;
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

	IDirect3DSurface9 *backBuffer = 0;
	lpD3DDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer);
	D3DSURFACE_DESC desc;
	backBuffer->GetDesc(&desc);

	gfxCopyLine copy = 0;
	if (desc.Format >= D3DFMT_A8R8G8B8 && desc.Format <= D3DFMT_X8R8G8B8) {
		if (image->Type == gfxImage::RGB888)
			copy = gfxCopyRGBToRGBA;
		else if (image->Type == gfxImage::RGBA8888)
			copy = CopyWithAlpha;
		else
			Quitf("Unsupported source image format");
	} else {
		Quitf("Unsupported backbuffer format - please try 32bpp mode.");
	}

	unsigned short height = image->Height;
	unsigned short width = image->Width;
	IDirect3DSurface9 *surface = 0;
	if (SUCCEEDED(lpD3DDevice->CreateOffscreenPlainSurface(width, height, desc.Format, D3DPOOL_SYSTEMMEM, &surface, 0))) {
		D3DLOCKED_RECT locked;
		if (SUCCEEDED(surface->LockRect(&locked, 0, D3DLOCK_NOSYSLOCK))) {
			const unsigned char *source = image->ImageData;
			for (int i = image->Height; i; i--) {
				copy((unsigned char *)locked.pBits, source, image->Width);
				locked.pBits = (unsigned char *)locked.pBits + locked.Pitch;
				source += image->BytesPerRow;
			}
			surface->UnlockRect();
		}
	}
	backBuffer->Release();
#line 167
	return NEW gfxBitmap(image, surface);
}
