// The streams of the driver for the PC: .mp3 files. Retail plays them with Miles, in milesStream. The name of Update is in the exe; the
// other names are ours.
#ifndef AGESND_STREAM_SDL_H
#define AGESND_STREAM_SDL_H

#include "agesnd/agesnd.h"
#include "data/pager.h"
#include "dr_mp3/dr_mp3.h"

struct SDL_AudioStream;

class sdlStream {
public:
	static void Init();
	static void Quit();
	static sdlStream *Get(int number);
	static int HandleCommand(unsigned short command, int *parameters);
	static void UpdateAll();
	static void MixAll(float *out, int count);	// called by the mixer

	int GetStatus() const { return Status; }

private:
	enum {
		ReadPages = 64,                  // that are read at a time
		ReadAhead = 16384                // bytes that have to be there before the decoder goes on
	};

	static void OnRead(void *data, int stream);

	void Play(int status, const char *name);
	void Stop();
	void Pause();
	void Resume();
	void SetVolume(int volume);
	void Update();
	void ReadNext();
	bool Start();
	bool CanDecode() const;              // whether enough of the file is there
	void Mix(float *out, int count);

	datPager Pager;
	char *File;                          // all of it, 0 if nothing plays
	unsigned int PagesRead;
	bool Reading;
	drmp3 Decoder;
	SDL_AudioStream *Converter;          // from it to the rate of the mixer, 0 until the start of the file is there
	bool Ended;
	int Status;                          // an AudioStatus
	float Level;

	static datPagerCallback ReadCallback;
	static sdlStream Streams[MAX_STREAMS];
};

#endif
