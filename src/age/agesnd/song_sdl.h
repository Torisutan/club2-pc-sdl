// The music of the driver for the PC: .sgt files of DirectMusic, which retail plays with it, in dxSong. The names of Load, UnLoad, Play
// and Pause are in the exe; the other names are ours.
#ifndef AGESND_SONG_SDL_H
#define AGESND_SONG_SDL_H

#include "agesnd/agesnd.h"
#include "agesnd/synth.h"

struct SDL_AudioStream;
struct SDL_Thread;

class sdlSong {
public:
	static void Init();
	static void Quit();
	static void StopAll();
	static sdlSong *Get(int number);
	static int HandleCommand(unsigned short command, int *parameters);
	static void MixAll(float *out, int count);	// called by the mixer

	int GetStatus() const { return Status; }

private:
	enum { MaxPath = 256 };

	// What the synthesizer is told at a time. Times are in ticks, 768 to a quarter note.
	struct Event {
		int Time;
		int Length;                      // of a note
		unsigned char Type;              // the first byte of a MIDI message, without the channel
		unsigned char Channel;
		unsigned short Value1;
		unsigned short Value2;
	};

	static int LoadThread(void *parameter);

	int Load(int number, const char *name);
	int UnLoad(int number);
	void Free();
	bool Read();
	bool ReadTracks(const sndChunk &segment, char *bank, int size);
	void ReadBand(const sndChunk &band, char *bank, int size);
	void ReadSequence(const sndChunk &sequence);
	Event *AddEvent(int time, int type, int channel);
	void Play();
	void Stop();
	void Pause();
	void Resume();
	void SetVolume(int volume);
	void Mix(float *out, int count);
	void Render(float *out, int count);

	char FileName[MaxPath];
	SDL_Thread *Thread;
	char *File;                          // the segment, only while it is read
	char *Bank;                          // the file of the instruments
	sndSynth Synth;
	SDL_AudioStream *Converter;          // from the synthesizer to the rate of the mixer
	Event *Events;                       // in the order of their times
	int EventCount, EventSize;
	int NextEvent;
	double Time;                         // in ticks
	double TicksPerSample;
	int Length, LoopStart, LoopEnd;	// LoopEnd is 0 if it plays once
	int Status;                          // an AudioStatus
	int WantedStatus;                    // what to do when the file is loaded
	float Level;

	static sdlSong Songs[MAX_SONGS];
};

#endif
