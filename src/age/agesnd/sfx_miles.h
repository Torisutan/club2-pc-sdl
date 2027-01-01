// The sounds of the driver for the PC. The class name is in the exe; the file name and the other names are ours, except PlayMidi.
#ifndef AGESND_SFX_MILES_H
#define AGESND_SFX_MILES_H

#include "agesnd/agesnd.h"
#include "agesnd/miles.h"

struct milesProgram;
struct milesSplit;
struct milesSample;

class milesSfx {
public:
	static void Init(HDIGDRIVER driver);
	static void Quit();
	static milesSfx *Get(int index);
	static void SetProvider(HPROVIDER provider);
	static void StopBank(int bank);
	static int HandleCommand(unsigned short command, int *parameters);

	bool Update();                       // returns whether it plays
	int GetStatus();
	short GetNumber();

private:
	enum { MaxVoices = 8 };

	// One of the samples that play together. It has a 2D sample or a 3D sample.
	struct Voice {
		HSAMPLE Sample;                  // +0x00
		H3DSAMPLE Sample3D;              // +0x04
		milesProgram *Program;           // +0x08
		milesSplit *Split;               // +0x0C
		milesSample *Data;               // +0x10
	};

	static int Find(int number);
	static int AllocateVoice(int number);

	void PlayMidi(int bank, unsigned int program, unsigned int note, unsigned int volume, int pan, int positional, int pitch);
	void Stop(bool release);
	void Pause();
	void Resume();
	void SetVolume(int volume);
	void SetPitch(int pitch);
	void SetPosition(float x, float y, float z, int relative);
	void SetRadius(float inner, float outer);
	void SetReverbVolume(int volume);

	int Note;                            // +0x00
	int Bank;                            // +0x04, or -1
	short Number;                        // +0x08, of the sndSfx, or -1
	short Status;                        // +0x0A, an AudioStatus
	int Unknown0C;                       // +0x0C
	Voice Voices[MaxVoices];             // +0x10
	int UnknownB0;                       // +0xB0

	static HPROVIDER DefaultProvider;
	static HDIGDRIVER Driver;
	static HPROVIDER Provider;
	static milesSfx Sfx[MAX_VOICES];
};

#endif
