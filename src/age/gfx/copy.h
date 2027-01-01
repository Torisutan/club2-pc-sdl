// Copies one line of a picture to a texture or surface. Our names; the functions are in mipchain.c, which bitmap.c shares one with.
#ifndef GFX_COPY_H
#define GFX_COPY_H

typedef void (*gfxCopyLine)(unsigned char *dest, const unsigned char *source, int width);

void gfxCopyRGBA(unsigned char *dest, const unsigned char *source, int width);
void gfxCopyRGB(unsigned char *dest, const unsigned char *source, int width);
void gfxCopyRGBToRGBA(unsigned char *dest, const unsigned char *source, int width);
void gfxCopy16(unsigned char *dest, const unsigned char *source, int width);
void gfxCopy8(unsigned char *dest, const unsigned char *source, int width);
void gfxCopy4(unsigned char *dest, const unsigned char *source, int width);

#endif
