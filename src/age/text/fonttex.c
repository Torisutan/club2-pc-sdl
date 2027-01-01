// The file name is in the exe, next to its allocations.
#include "text/fonttex.h"
#include "text/drawbuffer.h"
#include "text/format.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/callback.h"
#include "data/hash.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/string.h"
#include "gfx/image.h"
#include "gfx/pipeline.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "vector/vector3.h"
#include "vector/vector4.h"
#include <new.h>
#include <stdio.h>
#include <string.h>
#include "gfx/dx9pipe.h"
#include "gfx/rstate.h"
#include "vector/mathutil.h"
#include <malloc.h>


// #line gives an allocation its original line number, which the exe holds.

static const float FontVersion = 1.02f;

static int FontPhase;                                    // our name
txtFontTex *txtFontTex::FirstFont;
static HashTable FontHash(101);
static const char *DefaultFont = "arial12";              // our name
static bool ReleaseTextures = true;                      // our name

extern datCallbackArray ResetCallbacks;                  // our name

// 0x005DF520
txtGlyph::txtGlyph()
{
	Code = 0;
	Height = 0;
	Width = 0;
	Y = 0;
	X = 0;
	Spacing = 0;
	OffsetY = 0;
}

// 0x005DF540
void txtGlyph::Load(Stream *stream)
{
	stream->ReadInt(&Code, 1);
	stream->ReadByte(&X, 1);
	stream->ReadByte(&Y, 1);
	stream->ReadByte(&Width, 1);
	stream->ReadByte(&Height, 1);
	stream->ReadByte(&OffsetY, 1);
	stream->ReadByte(&Spacing, 1);
}

// 0x005DF5B0
void txtFontTex::SetName(const char *name)
{
	delete[] Name;
#line 578
	Name = StringDuplicate(name, __FILE__, __LINE__);
}


static const float TextOffsetX = 0.499f;

static const float TextOffsetY = 0.499f;

int txtFontTex::MissingMode;

int DefaultChar = '?';                                     // 0x006745A8, our name

// 0x005DF5E0
void txtFontTex::Draw(float x, float y, const wchar_t *text, float scaleX, float scaleY, txtFormat *format, bool measureOnly, txtDrawBuffer *buffer)
{
	if (!HalfPixel && !buffer) {
		gfxSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		gfxSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		gfxSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
	}
	if (buffer)
		buffer->HalfPixel = HalfPixel;

	Vector4 position;
	position.x = x - (HalfPixel ? 0.5f : 0.0f);
	position.y = y - (HalfPixel ? 0.5f : 0.0f);
	position.z = 0.0f;
	position.w = 1.0f;
	unsigned int color = format ? format->Color : 0xffffffff;
	short first = 0;
	short count = wcslen(text);
	bool fixedWidth = false;
	short fixedSize = MaxWidth;
	if (format) {
		first = (unsigned short)format->First;
		short last = Min(format->Last, count - 1);
		if (last < first)
			return;
		fixedWidth = (format->Flags & txtFormat::FIXED_WIDTH) != 0;
		count = last - first + 1;
		if (format->FixedWidth)
			fixedSize = format->FixedWidth;
	}

	// The glyph and the texture of each character.
	short *glyphs = (short *)_alloca(count * sizeof(short));
	char *textures = (char *)_alloca(count);
	short i;
	for (i = 0; i < count; i++) {
		wchar_t c = text[first + i];
		glyphs[i] = -1;
		textures[i] = -1;
		if (c == '\n' || c == '\r' || c == '\b' || c == ' ' || c == 0xa0)
			continue;
		if (c < 256 && LastAscii > 0) {
			unsigned short index = AsciiGlyphs[c];
			if (Glyphs[index].Code == c) {
				glyphs[i] = index;
				for (char j = 0; j < NumTextures; j++)
					if (index < GlyphEnd[j]) {
						textures[i] = j;
						break;
					}
			}
		} else {
			unsigned short low = LastAscii;
			unsigned short high = NumGlyphs - 1;
			if (Glyphs[low].Code <= c && Glyphs[high].Code >= c) {
				while (low <= high) {
					unsigned short middle = ((high - low) >> 1) + low;
					int code = Glyphs[middle].Code;
					if (code < c) {
						low = middle + 1;
						if (low >= NumGlyphs)
							break;
					} else if (code > c) {
						high = middle - 1;
						if (high == 0xffff)
							break;
					} else {
						glyphs[i] = middle;
						for (char j = 0; j < NumTextures; j++)
							if (middle < GlyphEnd[j]) {
								textures[i] = j;
								break;
							}
						break;
					}
				}
			}
		}
		if (glyphs[i] == -1) {
			static char quoted[] = "'?'";
			const char *name;
			if (c > ' ' && c < 256) {
				quoted[1] = (char)c;
				name = quoted;
			} else
				name = "???";
			switch (MissingMode) {
			case 1:
			case 3:
				Warningf("Missing %s char 0x%04X (%d) in %s", name, c, c, Name);
				break;
			case 4:
				Quitf("Missing %s char 0x%04X (%d) in %s", name, c, c, Name);
				break;
			}
			if (MissingMode == 2 || MissingMode == 3) {
				wchar_t other = DefaultChar;
				if (LastAscii > 0) {
					unsigned short index = AsciiGlyphs[other];
					if (Glyphs[index].Code == other) {
						glyphs[i] = index;
						for (char j = 0; j < NumTextures; j++)
							if (index < GlyphEnd[j]) {
								textures[i] = j;
								break;
							}
					}
				}
			}
		}
	}

	// The place of each character, and the lines.
	struct Place {
		short X, Y;
	};
	float cursorX = TextOffsetX;
	float cursorY = TextOffsetY;
	Place *places = (Place *)_alloca(count * sizeof(Place));
	float fixedAdvance = fixedSize;
	short lineStarts[32];
	float lineY[32];
	lineY[0] = TextOffsetY;
	memset(lineStarts, 0, sizeof(lineStarts));
	memset(places, 0, count * sizeof(Place));
	short lastSpace = -1;
	short numLines = 1;
	if (format) {
		if (format->Flags & txtFormat::WORD_WRAP && (format->X < format->Left || format->X > format->Right))
			cursorX = format->Left + TextOffsetX;
		else
			cursorX = format->X + TextOffsetX;
		cursorY = format->Y + TextOffsetY;
		scaleX *= format->ScaleX;
		scaleY *= format->ScaleY;
	}
	for (i = 0; i < count; i++) {
		wchar_t c = text[first + i];
		if (glyphs[i] < 0) {
			if (c == '\n') {
				cursorX = format ? format->Left + TextOffsetX : TextOffsetX;
				cursorY += LineHeight;
				lineStarts[numLines] = i + 1;
				lineY[numLines] = cursorY;
				numLines++;
				lastSpace = -1;
			} else if (c == ' ') {
				cursorX += fixedWidth ? fixedSize : SpaceWidth;
				lastSpace = i;
			} else if (c == '\b')
				cursorX -= (fixedWidth ? fixedSize : SpaceWidth) / 4;
			else
				cursorX += fixedWidth ? fixedSize : SpaceWidth;
		} else {
			const txtGlyph &glyph = Glyphs[glyphs[i]];
			if (!fixedWidth) {
				float left = cursorX * scaleX;
				float top = (OffsetY + (float)glyph.OffsetY + cursorY) * scaleY;
				float width = glyph.Width * scaleX;
				float height = glyph.Height * scaleY;
				if (format) {
					if (format->Flags & txtFormat::WORD_WRAP && left + width >= format->Right) {
						if (lastSpace >= 0) {
							i = lastSpace;
							cursorX = format->Left + TextOffsetX;
							cursorY += LineHeight;
							lineStarts[numLines] = lastSpace + 1;
							lineY[numLines] = cursorY;
							numLines++;
							lastSpace = -1;
							glyphs[i] = -1;
							continue;
						}
						Warningf("txtFontTex::Draw() - not enough room for word wrapping");
						cursorX = format->Left + TextOffsetX;
						cursorY += LineHeight;
						lineStarts[numLines] = i;
						lineY[numLines] = cursorY;
						numLines++;
						lastSpace = -1;
						left = cursorX * scaleX;
						top = (OffsetY + (float)glyph.OffsetY + cursorY) * scaleY;
					}
					if (!(format->Flags & (txtFormat::CENTER | txtFormat::RIGHT)) && (left + width >= format->Right || top + height >= format->Bottom
						|| left < format->Left || format->Top > top))
						glyphs[i] = -1;
				}
				places[i].X = (short)(left * 16.0f);
				places[i].Y = (short)(top * 16.0f);
				cursorX += glyph.Spacing + Spacing + glyph.Width;
			} else {
				float border = (fixedSize - glyph.Spacing - glyph.Width) * 0.5f;
				float left = (border + cursorX) * scaleX;
				float top = (OffsetY + (float)glyph.OffsetY + cursorY) * scaleY;
				float width = glyph.Width * scaleX;
				float height = glyph.Height * scaleY;
				if (format) {
					if (format->Flags & txtFormat::WORD_WRAP && left + width >= format->Right) {
						if (lastSpace >= 0) {
							i = lastSpace;
							cursorX = format->Left + TextOffsetX;
							cursorY += LineHeight;
							lineStarts[numLines] = lastSpace + 1;
							lineY[numLines] = cursorY;
							numLines++;
							lastSpace = -1;
							glyphs[i] = -1;
							continue;
						}
						Warningf("txtFontTex::Draw() - not enough room for word wrapping");
						cursorX = format->Left + TextOffsetX;
						cursorY += LineHeight;
						lineStarts[numLines] = i;
						lineY[numLines] = cursorY;
						numLines++;
						lastSpace = -1;
						left = (border + cursorX) * scaleX;
						top = (OffsetY + (float)glyph.OffsetY + cursorY) * scaleY;
					}
					if (!(format->Flags & (txtFormat::CENTER | txtFormat::RIGHT)) && (left + width >= format->Right || top + height >= format->Bottom
						|| left - border * scaleX < format->Left || format->Top > top))
						glyphs[i] = -1;
				}
				places[i].X = (short)(left * 16.0f);
				places[i].Y = (short)(top * 16.0f);
				cursorX += fixedAdvance;
			}
		}
	}
	lineStarts[numLines] = count;

	if (format) {
		if (format->Flags & (txtFormat::CENTER | txtFormat::RIGHT)) {
			for (i = 0; i < numLines; i++) {
				short start = lineStarts[i];
				short end = lineStarts[i + 1] - 1;
				short right = 0;
				short j;
				if (end >= 0) {
					for (j = end; j >= start; j--)
						if (glyphs[j] >= 0) {
							if (fixedWidth)
								right = (short)((places[j].X >> 4) + fixedAdvance * scaleX);
							else {
								const txtGlyph &glyph = Glyphs[glyphs[j]];
								right = (short)((places[j].X >> 4) + (glyph.Spacing + glyph.Width) * scaleX);
							}
							break;
						}
					short offset = 0;
					if (format->Flags & txtFormat::RIGHT)
						offset = (format->Right - right) << 4;
					else if (format->Flags & txtFormat::CENTER)
						offset = (format->Right - right) << 3;
					for (j = start; j <= end; j++)
						places[j].X += offset;
				}
			}
		}
		format->Width = 0;
		format->Height = 0;
		short lastLine = -1;
		for (i = 0; i < numLines; i++) {
			short start = lineStarts[i];
			short end = lineStarts[i + 1] - 1;
			short right = 0;
			if (start <= end && end >= 0) {
				lastLine = i;
				for (short j = end; j >= start; j--)
					if (glyphs[j] >= 0) {
						const txtGlyph &glyph = Glyphs[glyphs[j]];
						right = (short)((places[j].X >> 4) + (glyph.Spacing + glyph.Width) * scaleX + 1.0f);
						break;
					}
				if (right > format->Width)
					format->Width = right;
			}
		}
		format->Height = (int)((Unknown1FC + lineY[lastLine] + OffsetY + 1.0f) * scaleY);
	}

	if (measureOnly)
		return;
	int numPasses = 1;
	if (Unknown204 || Unknown200 || Unknown208 || Unknown20C)
		numPasses = 2;
	for (short pass = 0; pass < numPasses; pass++)
		for (short texture = 0; texture < NumTextures; texture++) {
			short start = 0;
			while (start < count) {
				txtGlyphRect rects[128];
				txtGlyphTexels texels[128];
				short used = 0;
				short batch;
				short remaining = count - start;
				if (remaining > 128)
					batch = 128;
				else
					batch = remaining;
				for (i = 0; i < batch; i++) {
					short index = glyphs[start + i];
					if (index >= 0 && textures[start + i] == texture) {
						const txtGlyph &glyph = Glyphs[index];
						rects[used].X = places[start + i].X;
						rects[used].Y = places[start + i].Y;
						rects[used].Width = (short)(glyph.Width * scaleX * 16.0f);
						rects[used].Height = (short)(glyph.Height * scaleY * 16.0f);
						texels[used].X = glyph.X;
						texels[used].Y = glyph.Y;
						texels[used].Width = glyph.Width;
						texels[used].Height = glyph.Height;
						used++;
					}
				}
				if (used > 0) {
					gfxTexture *image = numPasses != 1 && pass != 1 ? ShadowTextures[texture] : Textures[texture];
					if (buffer)
						buffer->Add(image, rects, texels, used);
					else {
						gfxRenderState::SetTexture(image);
						if (format && format->BlendSet != 4)
							gfxRenderState::SetTexOp(0, format->BlendSet);
						gfxPipeline::BlitText(position, &rects[0].X, &texels[0].X, used, color, HalfPixel);
					}
				}
				start += batch;
			}
		}

	if (format) {
		if (format->Flags & txtFormat::NEW_LINE) {
			format->X = 0;
			format->Y = (int)cursorY + LineHeight;
		} else {
			format->X = (int)cursorX;
			format->Y = (int)cursorY;
		}
	}
	if (!HalfPixel && !buffer) {
		gfxSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
		gfxSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		gfxSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
	}
}

// 0x005E0550
void txtFontTex::SetHalfPixel(bool halfPixel)
{
	HalfPixel = halfPixel;
	for (int i = 0; i < NumTextures; i++) {
		if (halfPixel) {
			if (Textures[i])
				Textures[i]->SetTexEnv(Textures[i]->TexEnv | 0x40000);
			if (ShadowTextures[i])
				ShadowTextures[i]->SetTexEnv(Textures[i]->TexEnv | 0x40000);
		} else {
			if (Textures[i])
				Textures[i]->SetTexEnv(Textures[i]->TexEnv & ~0x40000);
			if (ShadowTextures[i])
				ShadowTextures[i]->SetTexEnv(Textures[i]->TexEnv & ~0x40000);
		}
	}
}

// 0x005E05F0
void txtPrintFonts()
{
	for (txtFontTex *font = txtFontTex::FirstFont; font; font = font->Next)
		Displayf("Font '%s' refcount=%d", font->Name, font->RefCount);
	if (!txtFontTex::FirstFont)
		Displayf("Font list is empty");
}

// 0x005E0640
void txtFontTex::Init(int numGlyphs, const char *name)
{
	for (int i = 0; i < MaxTextures; i++) {
		if (ReleaseTextures) {
			if (Textures[i])
				gfxReleaseTexture(Textures[i]);
			if (ShadowTextures[i])
				gfxReleaseTexture(ShadowTextures[i]);
		}
		if (Images[i])
			Images[i]->Release();
		if (ShadowImages[i])
			ShadowImages[i]->Release();
		Textures[i] = 0;
		ShadowTextures[i] = 0;
		Images[i] = 0;
		ShadowImages[i] = 0;
	}
	NumTextures = 0;
	Unknown184 = 0;
	delete[] Name;
#line 319
	Name = StringDuplicate(name, __FILE__, __LINE__);
	if (Glyphs)
		delete[] Glyphs;
	if (numGlyphs)
#line 328
		Glyphs = NEW txtGlyph[numGlyphs];
	else
		Glyphs = 0;
	NumGlyphs = numGlyphs;
	memset(AsciiGlyphs, 0, sizeof(AsciiGlyphs));
	LastAscii = 0;
}

// 0x005E07B0
bool txtFontTex::Load(const char *name, bool verbose)
{
	Init(0, "default");
	delete[] Name;
#line 346
	Name = StringDuplicate(name, __FILE__, __LINE__);

	char file[256];
	sprintf(file, "%s.fonttex", name);
	Stream *stream = Stream::Open(file, true);
	if (!stream) {
		char path[256];
		ASSETP->FullPath(path, sizeof(path), "fonts", name, "fonttex");
		stream = Stream::Open(path, true);
		if (!stream) {
			char fullPath[256];
			strcpy(fullPath, datAssetManager::GetPath());
			strcat(fullPath, path);
			stream = Stream::Open(fullPath, true);
		}
	}
	if (!stream) {
		Errorf("Failed to load font %s", name);
		return false;
	}
	if (verbose)
		Displayf("Loading font '%s'...", name);

	float version = 0.0f;
	stream->ReadFloat(&version, 1);
	if (version != 1.0f && version != 1.01f && version != 1.02f)
		Warningf("Version number on file '%s' is %0.2f; expected %0.2f", name, version, FontVersion);
	stream->ReadInt(&LineHeight, 1);
	stream->ReadInt(&Spacing, 1);
	stream->ReadInt(&SpaceWidth, 1);
	if (version >= 1.01f)
		stream->ReadInt(&MaxWidth, 1);
	else
		MaxWidth = SpaceWidth * 2;
	if (version >= 1.02f) {
		stream->ReadInt(&OffsetY, 1);
		stream->ReadInt(&Unknown1FC, 1);
		stream->ReadInt(&Unknown200, 1);
		stream->ReadInt(&Unknown204, 1);
		stream->ReadInt(&Unknown208, 1);
		stream->ReadInt(&Unknown20C, 1);
	}

	stream->ReadInt(&NumGlyphs, 1);
#line 431
	Glyphs = NEW txtGlyph[NumGlyphs];
	int i;
	for (i = 0; i < NumGlyphs; i++)
		Glyphs[i].Load(stream);
	stream->ReadInt(&NumTextures, 1);
	stream->ReadInt(GlyphEnd, NumTextures);
	stream->Close();

	const char *oldFolder = gfxSetTextureFolder("fonts");
	for (i = 0; i < NumTextures; i++) {
		sprintf(file, "%s_%02d", name, i);
		Textures[i] = gfxGetTexture(file, true, false);
		if (Unknown204 || Unknown200 || Unknown208 || Unknown20C) {
			strcat(file, "s");
			ShadowTextures[i] = gfxGetTexture(file, true, false);
		}
	}
	SetHalfPixel(HalfPixel);
	gfxSetTextureFolder(oldFolder);

	int maxWidth = 0;
	for (i = 0; i < NumGlyphs; i++) {
		int width = Glyphs[i].Spacing + Glyphs[i].Width;
		if (width > maxWidth)
			maxWidth = width;
	}
	MaxWidth = maxWidth;

	LastAscii = 0;
	for (i = 0; i < NumGlyphs && Glyphs[i].Code <= 255; i++) {
		LastAscii = i;
		AsciiGlyphs[Glyphs[i].Code] = i;
	}
	return true;
}

// 0x005E0C30
void txtFontTex::Kill()
{
	for (int i = 0; i < MaxTextures; i++) {
		if (ReleaseTextures) {
			if (Textures[i])
				gfxReleaseTexture(Textures[i]);
			if (ShadowTextures[i])
				gfxReleaseTexture(ShadowTextures[i]);
		}
		if (Images[i])
			Images[i]->Release();
		if (ShadowImages[i])
			ShadowImages[i]->Release();
		Textures[i] = 0;
		ShadowTextures[i] = 0;
		Images[i] = 0;
		ShadowImages[i] = 0;
	}
	delete[] Name;
	Name = 0;
	delete[] Glyphs;
	Glyphs = 0;
	NumTextures = 0;
	Unknown184 = 0;
	NumGlyphs = 0;
}

// Draws a text at a point of the world.
// 0x005E0D10
void txtFontTex::Draw3D(const Vector3 &position, const wchar_t *text, bool perspective, float scaleX, float scaleY, txtFormat *format,
	bool measureOnly, txtDrawBuffer *buffer)
{
	Vector4 screen;
	gfxPipeline::m_Viewport->Project(screen, Vector4(position.x, position.y, position.z, 1.0f));
	if (screen.w <= 0.0f || screen.w >= 1.0f)
		return;
	if (screen.x <= 0.0f || screen.x >= 4095.0f || screen.y <= 0.0f || screen.y >= 4095.0f || screen.z <= 0.0f)
		return;
	if (perspective) {
		scaleX *= screen.w;
		scaleY *= screen.w;
	}
	Draw(screen.x, screen.y, text, scaleX, scaleY, format, measureOnly, buffer);
}

// 0x005E0E30
void txtFontTex::Measure(int &width, int &height, const wchar_t *text, float scaleX, float scaleY, const txtFormat *format)
{
	txtFormat measured;
	if (format)
		measured = *format;
	Draw(0.0f, 0.0f, text, scaleX, scaleY, &measured, true, 0);
	width = measured.Width;
	height = measured.Height;
}

// 0x005E0EA0
txtFontTex::txtFontTex(datResource &resource)
{
	RefCount = 10000000;
	int i;
	for (i = 0; i < NumTextures; i++)
		Textures[i] = (gfxTexture *)resource.Translate((int)Textures[i], MAKE_MAGIC('T', 'E', 'X', '0'));
	for (i = 0; i < NumTextures; i++)
		ShadowTextures[i] = (gfxTexture *)resource.Translate((int)ShadowTextures[i], MAKE_MAGIC('T', 'E', 'X', '0'));
	resource.Place(Glyphs);
	resource.Place(Name);
}

// 0x005E0FA0
static void PlaceFontTex(datResource &resource)
{
	if (resource.Data)
		new (resource.Data) txtFontTex(resource);
}

static datResourceType FontTexType(MAKE_MAGIC('F', 'N', 'T', '0'), PlaceFontTex);

// 0x005E0FC0
txtFontTex::~txtFontTex()
{
	Kill();
	if (this == FirstFont) {
		FirstFont = FirstFont->Next;
	} else {
		for (txtFontTex *font = FirstFont; font; font = font->Next)
			if (font->Next == this) {
				font->Next = font->Next->Next;
				break;
			}
	}
	delete[] Name;
}

// 0x005E1040
void txtFreeFontTex(txtFontTex *font)
{
	if (!font)
		return;
	if (font->RefCount == 1) {
		if (font->Name)
			FontHash.Delete(font->Name);
		if (txtFontTex::FirstFont == font) {
			txtFontTex::FirstFont = font->Next;
			delete font;
			return;
		}
		for (txtFontTex *previous = txtFontTex::FirstFont; previous; previous = previous->Next)
			if (previous->Next == font) {
				previous->Next = font->Next;
				delete font;
				return;
			}
		Abortf("txtFreeFontTex() - font not found in font list");
	}
	font->RefCount--;
}

// 0x005E10D0
void txtFreeAllFontTex()
{
	while (txtFontTex::FirstFont)
		txtFreeFontTex(txtFontTex::FirstFont);
	FontHash.Kill();
}

// 0x005E1100
txtFontTex::txtFontTex()
{
	if (!FirstFont)
		ResetCallbacks.Add(datCallback(txtFreeAllFontTex));
	Next = FirstFont;
	FirstFont = this;
	Name = 0;
	RefCount = 1;
	Unknown184 = 0;
	NumTextures = 0;
	for (int i = 0; i < MaxTextures; i++) {
		Textures[i] = 0;
		Images[i] = 0;
		ShadowImages[i] = 0;
		ShadowTextures[i] = 0;
	}
	LineHeight = 32;
	Spacing = 1;
	SpaceWidth = 32;
	MaxWidth = 32;
	OffsetY = Unknown1FC = 0;
	Unknown200 = Unknown204 = Unknown208 = Unknown20C = 0;
	Unknown210[0] = Unknown210[1] = Unknown210[2] = Unknown210[3] = 0;
	HalfPixel = false;
	Glyphs = 0;
	NumGlyphs = 0;
	memset(AsciiGlyphs, 0, sizeof(*AsciiGlyphs));		// the original bug: clears only the first entry
	LastAscii = 0;
}

inline char ToLower(char c)
{
	if (c >= 'A' && c <= 'Z')
		return c + ('a' - 'A');
	return c;
}

// 0x005E1210
txtFontTex *txtGetFontTex(const char *name, bool verbose)
{
	char file[80];
	if (!name) {
		strncpy(file, DefaultFont, sizeof(file));
	} else {
		for (int i = 0; i < (int)sizeof(file); i++) {
			file[i] = ToLower(name[i]);
			if (!name[i])
				break;
		}
	}

	txtFontTex *font = (txtFontTex *)FUN_00614ef0(file, MAKE_MAGIC('F', 'N', 'T', '0'));
	if (font)
		return font;

	font = (txtFontTex *)FontHash.Access(file);
	if (font) {
		font->RefCount++;
		return font;
	}

#line 87
	font = NEW txtFontTex;
	char phase[32];
	if (FontPhase)
		sprintf(phase, "-phase=%d", FontPhase);
	else
		phase[0] = 0;

	if (!font->Load(file, verbose)) {
		if (!DefaultFont)
			return 0;
		if (!font->Load(DefaultFont, verbose)) {
			Errorf("Failed to load default font (%s)", DefaultFont);
			delete font;
			return 0;
		}
		font->SetName(file);
	}
	FontHash.Insert(file, font);
	return font;
}
