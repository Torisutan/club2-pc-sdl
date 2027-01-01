// Names: txtFontTex, Draw and txtFreeFontTex are in messages of the exe or in the community list; the others are ours.
#ifndef TEXT_FONTTEX_H
#define TEXT_FONTTEX_H

#include <wchar.h>

class gfxImage;
class gfxTexture;
class Stream;
class txtDrawBuffer;
class Vector3;
struct datResource;
struct txtFormat;

// One character of a font.
struct txtGlyph {
	txtGlyph();
	void Load(Stream *stream);

	int Code;                                            // +0x00
	unsigned char X, Y;                                  // +0x04, place in the texture
	unsigned char Width, Height;                         // +0x06
	signed char OffsetY;                                 // +0x08
	signed char Spacing;                                 // +0x09
};

// A font whose characters are in textures.
class txtFontTex {
public:
	enum { MaxTextures = 24 };

	static int MissingMode;                              // our name, what Draw does if the font lacks a character

	txtFontTex();
	txtFontTex(datResource &resource);
	~txtFontTex();

	bool Load(const char *name, bool verbose);
	void Kill();
	void SetName(const char *name);
	void SetHalfPixel(bool halfPixel);

	void Draw(float x, float y, const wchar_t *text, float scaleX, float scaleY, txtFormat *format, bool measureOnly, txtDrawBuffer *buffer);
	void Draw(int x, int y, const wchar_t *text, float scaleX, float scaleY, txtFormat *format, bool measureOnly, txtDrawBuffer *buffer)
	{
		Draw((float)x, (float)y, text, scaleX, scaleY, format, measureOnly, buffer);
	}
	// The exe has copies that are not inlined, 0x0044F910 and 0x0044F940.
	void Draw(float x, float y, const wchar_t *text, txtFormat *format, bool measureOnly, txtDrawBuffer *buffer)
	{
		Draw(x, y, text, 1.0f, 1.0f, format, measureOnly, buffer);
	}
	void Draw(int x, int y, const wchar_t *text, txtFormat *format, bool measureOnly, txtDrawBuffer *buffer)
	{
		Draw((float)x, (float)y, text, 1.0f, 1.0f, format, measureOnly, buffer);
	}
	void Draw3D(const Vector3 &position, const wchar_t *text, bool perspective, float scaleX, float scaleY, txtFormat *format, bool measureOnly,
		txtDrawBuffer *buffer);
	void Measure(int &width, int &height, const wchar_t *text, float scaleX, float scaleY, const txtFormat *format);

	// These are our names.
	const txtGlyph &GetGlyph(int glyph) const { return Glyphs[glyph]; }
	int GetNumGlyphs() const { return NumGlyphs; }
	unsigned short GetAsciiGlyph(int code) const { return AsciiGlyphs[code]; }
	unsigned short GetLastAscii() const { return LastAscii; }
	int GetSpacing() const { return Spacing; }
	int GetSpaceWidth() const { return SpaceWidth; }

private:
	friend txtFontTex *txtGetFontTex(const char *name, bool verbose);
	friend void txtFreeFontTex(txtFontTex *font);
	friend void txtFreeAllFontTex();
	friend void txtPrintFonts();

	void Init(int numGlyphs, const char *name);

	gfxTexture *Textures[MaxTextures];                   // +0x000
	gfxImage *Images[MaxTextures];                       // +0x060
	gfxTexture *ShadowTextures[MaxTextures];             // +0x0C0
	gfxImage *ShadowImages[MaxTextures];                 // +0x120
	int NumTextures;                                     // +0x180
	int Unknown184;                                      // +0x184
	int GlyphEnd[MaxTextures];                           // +0x188, the first glyph that is not in this texture or one before it
	int LineHeight;                                      // +0x1E8
	int Spacing;                                         // +0x1EC, between characters
	int SpaceWidth;                                      // +0x1F0
	int MaxWidth;                                        // +0x1F4
	int OffsetY;                                         // +0x1F8
	int Unknown1FC;                                      // +0x1FC
	int Unknown200;                                      // +0x200, the font has shadow textures if one of these four is not 0
	int Unknown204;                                      // +0x204
	int Unknown208;                                      // +0x208
	int Unknown20C;                                      // +0x20C
	int Unknown210[4];                                   // +0x210
	bool HalfPixel;                                      // +0x220, draw half a pixel to the left and up
	txtGlyph *Glyphs;                                    // +0x224, sorted by code
	int NumGlyphs;                                       // +0x228
	unsigned char AsciiGlyphs[256];                      // +0x22C, the glyph of each code below 256
	unsigned short LastAscii;                            // +0x32C, the last glyph with such a code
	const char *Name;                                    // +0x330
	txtFontTex *Next;                                    // +0x334
	int RefCount;                                        // +0x338

	static txtFontTex *FirstFont;
};

txtFontTex *txtGetFontTex(const char *name, bool verbose);
void txtFreeFontTex(txtFontTex *font);
void txtFreeAllFontTex();

// Prints the loaded fonts and how often each is in use.
void txtPrintFonts();

#endif
