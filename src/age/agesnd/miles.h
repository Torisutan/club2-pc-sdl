// The part of the Miles Sound System's mss.h that the sound of the videos needs. The function names are those in the exe's import table;
// the type names are from memory of the library's own header.
#ifndef AGESND_MILES_H
#define AGESND_MILES_H

typedef struct _DIG_DRIVER *HDIGDRIVER;
typedef struct _MDI_DRIVER *HMDIDRIVER;
typedef struct _DLSDEVICE *HDLSDEVICE;

#define DXDEC extern "C" __declspec(dllimport)

DXDEC char *__stdcall AIL_set_redist_directory(const char *path);
DXDEC int __stdcall AIL_quick_startup(int digital, int midi, unsigned int rate, int bits, int channels);
DXDEC void __stdcall AIL_quick_handles(HDIGDRIVER *digital, HMDIDRIVER *midi, HDLSDEVICE *dls);
DXDEC char *__stdcall AIL_last_error();

#endif
