// The part of RAD's bink.h that the graphics library uses. The function names are those in the exe's import table; the others are
// from memory of the library's own header, and the members that the game does not use are left out.
#ifndef GFX_BINK_H
#define GFX_BINK_H

struct BINK {
	unsigned int Width;                                  // +0x00
	unsigned int Height;                                 // +0x04
	unsigned int Frames;                                 // +0x08
	unsigned int FrameNum;                               // +0x0C, starts at 1
	char Unknown10[0xE0];
	int NumTracks;                                       // +0xF0
};
typedef BINK *HBINK;

typedef int (__stdcall *BINKSNDOPEN)(void *sound, unsigned int freq, int bits, int chans, unsigned int flags, HBINK bink);
typedef BINKSNDOPEN (__stdcall *BINKSNDSYSOPEN)(unsigned int param);

#define BINKFROMMEMORY 0x04000000

// The formats for BinkCopyToBuffer.
#define BINKSURFACE24 1
#define BINKSURFACE32 3

#define BINKDEC extern "C" __declspec(dllimport)

BINKDEC HBINK __stdcall BinkOpen(const char *name, unsigned int flags);
BINKDEC void __stdcall BinkClose(HBINK bink);
BINKDEC int __stdcall BinkDoFrame(HBINK bink);
BINKDEC void __stdcall BinkNextFrame(HBINK bink);
BINKDEC int __stdcall BinkWait(HBINK bink);
BINKDEC int __stdcall BinkCopyToBuffer(HBINK bink, void *dest, int destPitch, unsigned int destHeight, unsigned int destX, unsigned int destY,
	unsigned int flags);
BINKDEC void __stdcall BinkSetVolume(HBINK bink, unsigned int track, int volume);
BINKDEC int __stdcall BinkSetSoundSystem(BINKSNDSYSOPEN open, unsigned int param);
BINKDEC BINKSNDOPEN __stdcall BinkOpenMiles(unsigned int param);

#define BinkSoundUseMiles(driver) BinkSetSoundSystem(BinkOpenMiles, (unsigned int)driver)

#endif
