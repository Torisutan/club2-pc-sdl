// The file name and the names are ours.
#ifndef GFX_PALMODE_H
#define GFX_PALMODE_H

extern bool gfxPalMode;                                  // 0x0085AE8C
extern float gfxSecondsPerRefresh;                       // 0x006754A8

// Sets the refresh rate: 50 Hz with the option -pal, 60 Hz otherwise.
void gfxInitRefreshRate();

#endif
