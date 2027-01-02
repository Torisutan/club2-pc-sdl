// The sounds of the driver for the PC, milesSfx in retail. The names are ours, except PlayMidi.
#ifndef AGESND_SFX_SDL_H
#define AGESND_SFX_SDL_H

#include "agesnd/agesnd.h"
#include "agesnd/mixer.h"
#include "vector/vector3.h"

struct sdlProgram;
struct sdlSplit;
struct sdlSample;

class sdlSfx {
public:
	static void Init();
	static void Quit();
	static sdlSfx *Get(int index);
	static void MixAll(float *out, int count);	// called by the mixer
	static void StopBank(int bank);
	static int HandleCommand(unsigned short command, int *parameters);

	bool Update();                       // returns whether it plays
	int GetStatus();
	short GetNumber();

private:
	enum { MaxVoices = 8 };

	// One of the samples that play together.
	struct Voice {
		sndMixerSample Sample;
		sdlProgram *Program;
		sdlSplit *Split;
		sdlSample *Data;
		float Volume;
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
	void SetLevels();

	int Note;
	int Bank;                            // or -1
	short Number;                        // of the sndSfx, or -1
	short Status;                        // an AudioStatus
	Voice Voices[MaxVoices];
	int VoiceCount;                      // that are in use
	bool Positional;
	Vector3 Position;                    // as the listener sees it: x is right, -z ahead
	float OuterRadius;                   // where a sound with a position ends

	static sdlSfx Sfx[MAX_VOICES];
};

#endif
