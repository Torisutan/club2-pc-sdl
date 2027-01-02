// The driver for the PC. Retail has Miles here and calls the classes milesSystem, milesSfx and milesStream. The names of LoadBank,
// UnLoadBank, Init and SetZipFile are in the exe; the other names are ours.
#ifndef AGESND_SYSTEM_SDL_H
#define AGESND_SYSTEM_SDL_H

#include "agesnd/agesnd.h"

struct coreFileMethods;
struct sndCaps;
class datPager;
class zipFile;

// As WAVEFORMATEXTENSIBLE of Windows.
struct sdlFormat {
	unsigned short Tag;                  // +0x00
	unsigned short ChannelCount;         // +0x02
	unsigned int Rate;                   // +0x04, samples per second
	unsigned int BytesPerSecond;         // +0x08
	unsigned short BlockSize;            // +0x0C
	unsigned short BitsPerSample;        // +0x0E
	unsigned short ExtraSize;            // +0x10
	unsigned char Extra[22];             // +0x12
};

// A piece of sound in a bank. The members without a name are read from the file, but not used.
struct sdlSample {
	int Offset;                          // +0x00, in the .xbd file
	unsigned char Volume;                // +0x04
	unsigned char Unknown05;             // +0x05
	char FineTune;                       // +0x06, in cents
	unsigned char Note;                  // +0x07, at which it sounds as recorded
	int Unknown08;                      // +0x08
	int Unknown0C;                      // +0x0C
	int Unknown10;                      // +0x10
	int Unknown14;                      // +0x14
	int Unknown18;                      // +0x18
	unsigned int LoopStart;              // +0x1C
	bool Looped;                         // +0x20
	unsigned char FormatSize;            // +0x21
	unsigned int Size;                   // +0x24
	sdlFormat Format;                    // +0x28, only the first FormatSize bytes are in the file
	char *Data;                          // +0x50
};

// The samples for a range of notes.
struct sdlSplit {
	unsigned char SampleCount;           // +0x00
	unsigned char Volume;                // +0x01
	unsigned char Pan;                   // +0x02
	char Transpose;                      // +0x03, in half tones
	char FineTune;                       // +0x04, in cents
	unsigned char LowNote;               // +0x05
	unsigned char HighNote;              // +0x06
	sdlSample **Samples;               // +0x08
};

struct sdlProgram {
	unsigned char SplitCount;            // +0x00
	unsigned char Volume;                // +0x01
	unsigned char Pan;                   // +0x02
	char Transpose;                      // +0x03
	char FineTune;                       // +0x04
	sdlSplit **Splits;                 // +0x08
};

// The start of an .xhd file.
struct sdlBankHeader {
	int Magic;                           // +0x00, 'AXHD'
	unsigned char Version;               // +0x04
	unsigned char ProgramCount;          // +0x05
	sdlProgram **Programs;             // +0x08
};

struct sdlBank {
	sdlBankHeader *Header;             // +0x00
	char *Data;                          // +0x04, the .xbd file
	char Status;                         // +0x08, an AudioStatus
};

class sdlSystem {
public:
	static void GetCaps(int memory, sndCaps *caps);
	static void Execute(int *commands, int count, sAgeSndStatus *status, bool wait);

	static int SetZipFile(const char *name);
	static bool FindFile(const char *name, datPager &pager);	// first in the archives

	static sdlBank Banks[MAX_BANKS];
	static float MasterVolume;
	static bool Started;                 // binkPlayer asks too

private:
	enum { MaxZipFiles = 32 };

	static void Init();
	static void Quit();
	static int LoadBank(int bank, int type, const char *name);
	static void UnLoadBank(int bank);
	static void SetMasterVolume(int left, int right);
	static void StopAll();
	static int HandleCommand(unsigned short command, int *parameters);
	static int HandleCommands();

	static sAgeSndStatus *Status;
	static int *Commands;
	static coreFileMethods *ZipMethods;
	static zipFile *ZipFiles[MaxZipFiles];
	static int ZipFileCount;
};

#endif
