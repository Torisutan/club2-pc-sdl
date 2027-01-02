// The file name is that of font.obj in the Midtown Madness 2 linker map. For the names see font.h.
#include "gfx/font.h"
#include "gfx/image.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "data/callback.h"
#include "vector/vector4.h"


extern datCallbackArray ResetCallbacks;

gfxFontInfo SYSFONT = { 1, 127, 1, 8, 8, 16, 8, 0 };

static gfxTexture *FontTexture;
static int FontWidth;
static int FontHeight;


// 0x005F9AE0
void gfxDrawFont(const Vector4 &position, const char *text, const gfxFontInfo &font, unsigned int color)
{
	enum { MaxLength = 256 };
	unsigned char texels[MaxLength][4];
	unsigned short places[MaxLength][2];
	int x = 0;
	int y = 0;
	int count = 0;
	int state = 0;										// 1 after ESC, 2 after the [
	int number = 0;
	for (; *text; text += font.CharSize) {
		unsigned short wide = font.CharSize == 1 ? *text : *(const unsigned short *)text;
		int ch = wide;
		if (ch == '\n') {
			x = 0;
			y += font.CellHeight;
		}
		else if (ch == 27)
			state = 1;
		else if (state == 1) {
			if (ch == '[') {
				state = 2;
				number = 0;
			}
			else
				state = 0;
		}
		else if (state == 2) {
			if (ch == 'm') {
				switch (number) {
				case 30:
					color = 0xFF000000;
					break;
				case 31:
					color = 0xFFD20000;
					break;
				case 32:
					color = 0xFF00D200;
					break;
				case 33:
					color = 0xFFD2D200;
					break;
				case 34:
					color = 0xFF0000D2;
					break;
				case 35:
					color = 0xFFD200D2;
					break;
				case 36:
					color = 0xFF00D2D2;
					break;
				case 37:
					color = 0xFFD2D2D2;
					break;
				}
				state = 0;
			}
			else if (ch >= '0' && ch <= '9')
				number = number * 10 + ch - '0';
			else
				state = 0;
		}
		else if (ch >= font.First && ch <= font.Last && count < MaxLength) {
			ch -= font.First;
			places[count][0] = (unsigned short)x;
			places[count][1] = (unsigned short)y;
			texels[count][0] = (unsigned char)(ch % font.Columns * font.CellWidth);
			texels[count][1] = (unsigned char)(ch / font.Columns * font.CellHeight);
			texels[count][2] = font.Width + (font.ExtraWidths ? font.ExtraWidths[ch] : 0);
			texels[count][3] = font.CellHeight;
			x += texels[count][2];
			count++;
		}
	}
	if (count)
		gfxPipeline::Blit2D(position, places[0], texels[0], count, color);
}

// 0x005F9D60
void gfxDrawFont(int x, int y, const char *text, const gfxFontInfo &font, unsigned int color)
{
	gfxDrawFont(Vector4(x, y, 0.0f, 1.0f), text, font, color);
}

// 0x005F9DA0
static void ReleaseFont()
{
	FontTexture->Release();
	FontTexture = 0;
	FontWidth = 0;
	FontHeight = 0;
	gfxImage::FreeFont();
}

// 0x005F9DE0
static void CreateFont()
{
	FontTexture = gfxTexture::Create(gfxImage::GetFont(FontWidth, FontHeight), false);
	FontTexture->SetTexEnv(FontTexture->TexEnv & ~gfxTexEnvSmooth);
	SYSFONT.CellHeight = (unsigned char)FontHeight;
	SYSFONT.Width = SYSFONT.CellWidth = (unsigned char)FontWidth;
	ResetCallbacks.Add(datCallback(gfxReleaseFont));		// once for each time it was made
}

// 0x005F9E50
void gfxCreateFont()
{
	if (!FontTexture)
		CreateFont();
}

// 0x005F9E60
void gfxReleaseFont()
{
	if (FontTexture)
		ReleaseFont();
}

// 0x005F9E70
void gfxDrawFont(int x, int y, const char *text, unsigned int color)
{
	if (!FontTexture)
		CreateFont();
	gfxRenderState::SetTexture(FontTexture);
	gfxDrawFont(x, y, text, SYSFONT, color);
	gfxRenderState::SetTexture(0);
}
