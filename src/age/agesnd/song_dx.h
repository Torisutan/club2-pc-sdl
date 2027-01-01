// The music of the driver for the PC, on DirectMusic. The class name and the names of Load, UnLoad, Play and Pause are in the exe;
// the file name and the other names are ours.
#ifndef AGESND_SONG_DX_H
#define AGESND_SONG_DX_H

#include "agesnd/agesnd.h"
#include <wchar.h>

struct IDirectMusicAudioPath;
struct IDirectMusicLoader8;
struct IDirectMusicPerformance8;
struct IDirectMusicSegment8;
struct IDirectMusicSegmentState8;

class dxSong {
public:
	static void Init();
	static void Quit();
	static void StopAll();
	static dxSong *Get(int number);
	static int HandleCommand(unsigned short command, int *parameters);

	bool Update();
	int GetStatus();

private:
	enum { MaxPath = 256 };

	static unsigned long __stdcall LoadThread(void *parameter);

	void CreateAudioPath();
	int Load(int bank, int number, const char *name);
	int UnLoad(int number);
	void Play();
	void Stop();
	void StopNow();
	void Pause();
	void Resume();
	void SetVolume(int volume);
	void SetTempo(unsigned int tempo);

	wchar_t Directory[MaxPath];          // +0x000
	wchar_t FileName[MaxPath];           // +0x200
	int Status;                          // +0x400, an AudioStatus
	int WantedStatus;                    // +0x404, what to do when the file is loaded
	int Number;                          // +0x408
	float Tempo;                         // +0x40C, 1.0 is the tempo of the song
	bool Loaded;                         // +0x410
	IDirectMusicSegment8 *Segment;       // +0x414
	IDirectMusicSegmentState8 *State;    // +0x418
	IDirectMusicAudioPath *AudioPath;   // +0x41C

	static IDirectMusicLoader8 *Loader;
	static IDirectMusicPerformance8 *Performance;
	static dxSong Songs[MAX_SONGS];
};

#endif
