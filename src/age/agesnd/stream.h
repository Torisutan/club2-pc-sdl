// The class name is in the exe. Except for Play, the names of its members are ours.
#ifndef AGESND_STREAM_H
#define AGESND_STREAM_H

// One of the sounds that are played from disk while they are read.
class sndStream {
public:
	static void Init(int count);
	static void Reset();
	static void Quit();
	static void StopAll();
	static sndStream *Get(int number);
	static int GetCount();
	static void SetZipFile(const char *name);
	// Where the file is in the archive, and its size, in bytes. 0x005D8070
	static bool FindFile(const char *name, unsigned int *start, unsigned int *size);

	void Play(float volume, int mode, const char *name);
	void Pause();
	void Resume();
	void Stop();
	void SetVolume(float volume);
	int IsPlaying();
	int IsPaused();
	int GetStatus();
	int GetPosition();
	void SetStatus(int status);

private:
	int Status;                          // +0x00, an AudioStatus
	int Number;                          // +0x04
	int Position;                        // +0x08

	static int Unknown6D09F0;
	static int Count;
	static sndStream *Streams;
};

#endif
