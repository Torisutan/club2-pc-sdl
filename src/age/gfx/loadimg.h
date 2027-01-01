// Names: loadimg.obj in the Midtown Madness 2 linker map, except the ones marked as ours.
#ifndef GFX_LOADIMG_H
#define GFX_LOADIMG_H

class Stream;
class gfxImage;

// These look in the texture folder. With mipmaps they make them if the file has none. 0 if there is no such file.
gfxImage *gfxLoadTargaImage(const char *name, bool mipmaps);
gfxImage *gfxLoadTexImage(const char *name, bool mipmaps);
gfxImage *gfxLoadBmpImage(const char *name, bool mipmaps);
gfxImage *gfxLoadSprImage(const char *name, bool mipmaps);

// Takes the format from the extension, or tries one after the other. quiet: no warning if there is none.
gfxImage *gfxLoadImageAll(const char *name, bool mipmaps, bool quiet);

// The two halves of a .bmp file. Our names.
void gfxWriteBmpHeader(Stream *stream, int width, int height);
void gfxWriteBmpPixels(Stream *stream, const gfxImage *image);

extern bool g_Allow8BitImages;                           // 0x0085B1A8
extern bool gfxAllow4BitImages;                          // 0x0085B1A9, our name
extern bool gfxAllowGrayImages;                          // 0x0085B1AA, our name

#endif
