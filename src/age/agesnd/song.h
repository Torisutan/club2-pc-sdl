// The class name and the names of its members are ours, after sndStream and sndSfx and the commands that they send.
#ifndef AGESND_SONG_H
#define AGESND_SONG_H

// One of the sequences that play notes from a bank.
class sndSong {
public:
	static void Init(int count);
	static void Reset();
	static void Quit();
	static void StopAll();
	static sndSong *Get(int number);
	static int GetCount();

	void Load(int bank, int attributes, const char *name);
	void Unload();
	void Play();
	void Pause();
	void Resume();
	void Stop();
	void SetVolume(float volume);
	int IsPlaying();
	int IsPaused();
	int GetStatus();
	void SetStatus(int status);

private:
	int Status;                          // +0x00, an AudioStatus
	int Number;                          // +0x04

	static sndSong *Songs;
	static int Count;
};

#endif
