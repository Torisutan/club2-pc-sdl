// The driver for the PC, on the Miles Sound System. The class name and the names of LoadBank, UnLoadBank, Init and SetZipFile
// are in the exe; the other names are ours.
#ifndef AGESND_SYSTEM_MILES_H
#define AGESND_SYSTEM_MILES_H

#include "agesnd/agesnd.h"
#include "agesnd/miles.h"
#include <windows.h>
#undef GetClassName	// it would rename the virtual functions of the classes that follow
#include <mmreg.h>
#include <math.h>

struct coreFileMethods;
struct sndCaps;
class zipFile;

// A volume from 0 to 1 in hundredths of a decibel, as DirectSound wants it.
inline int milesDecibels(float volume)
{
	if (volume > 0.00001)
		return (int)((float)log10(volume) * 2000.0f);
	return -10000;
}

// A piece of sound in a bank. The members without a name are read from the file, but not used.
struct milesSample {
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
	WAVEFORMATEXTENSIBLE Format;         // +0x28, only the first FormatSize bytes are in the file
	char *Data;                          // +0x50
};

// The samples for a range of notes.
struct milesSplit {
	unsigned char SampleCount;           // +0x00
	unsigned char Volume;                // +0x01
	unsigned char Pan;                   // +0x02
	char Transpose;                      // +0x03, in half tones
	char FineTune;                       // +0x04, in cents
	unsigned char LowNote;               // +0x05
	unsigned char HighNote;              // +0x06
	milesSample **Samples;               // +0x08
};

struct milesProgram {
	unsigned char SplitCount;            // +0x00
	unsigned char Volume;                // +0x01
	unsigned char Pan;                   // +0x02
	char Transpose;                      // +0x03
	char FineTune;                       // +0x04
	milesSplit **Splits;                 // +0x08
};

// The start of an .xhd file.
struct milesBankHeader {
	int Magic;                           // +0x00, 'AXHD'
	unsigned char Version;               // +0x04
	unsigned char ProgramCount;          // +0x05
	milesProgram **Programs;             // +0x08
};

struct milesBank {
	milesBankHeader *Header;             // +0x00
	char *Data;                          // +0x04, the .xbd file
	char Status;                         // +0x08, an AudioStatus
};

class milesSystem {
public:
	static void GetCaps(int memory, sndCaps *caps);
	static void Execute(int *commands, int count, sAgeSndStatus *status, bool wait);

	static int SetZipFile(const char *name);
	static void RemoveZipFile();

	static milesBank Banks[MAX_BANKS];
	static float MasterVolume;
	static HDIGDRIVER Driver;            // binkPlayer uses it too

private:
	enum { MaxZipFiles = 32 };

	static void Init();
	static void Quit();
	static int LoadBank(int bank, int type, const char *name);
	static void UnLoadBank(int bank);
	static void SetMasterVolume(int left, int right);
	static void SetStreamVolume(int left, int right);
	static void SetReverbVolume(int left, int right);
	static void SetDebugLevel(int level);
	static void StopAll();
	static int HandleCommand(unsigned short command, int *parameters);
	static int HandleCommands();

	static unsigned int __stdcall OpenFile(const char *name, unsigned int *handle);
	static void __stdcall CloseFile(unsigned int handle);
	static int __stdcall SeekFile(unsigned int handle, int offset, unsigned int type);
	static unsigned int __stdcall ReadFile(unsigned int handle, void *buffer, unsigned int size);

	static int DebugLevel;
	static sAgeSndStatus *Status;
	static bool Started;
	static int ReverbVolume;             // in hundredths of a decibel
	static int *Commands;
	static coreFileMethods *ZipMethods;
	static zipFile *ZipFiles[MaxZipFiles];
	static int ZipFileCount;
};

#endif
