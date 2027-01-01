// The class names and GetSfxRef, GetSongRef, GetStreamRef, Play, Stop, Release and IsPlaying are in the exe's messages.
// The other names are ours.
#ifndef SND_CONTROL_SOUNDVOICE_H
#define SND_CONTROL_SOUNDVOICE_H

class sndBank;
class sndSfx;
class sndSong;
class sndSound;
class sndStream;

// Something that can play one sound at a time. Each voice is in one of the lists below; the list's head is a plain sndVoice.
class sndVoice {
public:
	sndVoice();
	sndVoice(sndVoice *list);
	virtual ~sndVoice();

	// Volume, pan and frequency are 1, 0 and 1 for a sound as it was recorded.
	virtual void PlayFile(const char *name, float volume, float pan, float frequency, bool positional);
	virtual void Play(sndSound *sound, float volume, float pan, float frequency, bool positional);
	virtual bool Pause() { return false; }
	virtual void Resume() {}
	virtual void Stop();
	virtual void Release();
	virtual void SetVolume(float) {}
	virtual void SetFrequency(float) {}
	virtual void SetPan(float) {}
	virtual void SetSurroundPan(int) {}
	virtual void SetReverb(float) {}
	virtual void SetPosition(float x, float y, float z);
	virtual void SetRelativePosition(float x, float y, float z);
	virtual void SetRadius(float, float) {}
	virtual void Load(const char *) {}
	virtual int IsPlaying();
	virtual int IsLoading() { return 0; }
	virtual int GetPosition() { return -1; }
	virtual int GetType() { return -1; }

	static void Init(int sfxCount, int songCount, int streamCount, const char *streamPath, const char *songPath);
	static void Quit();

	sndVoice *Next;                      // +0x04
	sndVoice *Previous;                  // +0x08

protected:
	static sndVoice *Allocate(sndVoice *list);
	static void Move(sndVoice *voice, sndVoice *list);

	static sndVoice FreeSongs;
	static sndVoice FreeSfx;
	static sndVoice StoppingStreams;
	static sndVoice StoppingSongs;
	static sndVoice LoadingSongs;
	static sndVoice FreeStreams;
	static sndVoice Used;
};

class sndVoiceSfx : public sndVoice {
public:
	sndVoiceSfx(sndVoice *list, sndSfx *sfx);
	~sndVoiceSfx();

	virtual void Play(sndSound *sound, float volume, float pan, float frequency, bool positional);
	virtual void Stop();
	virtual void Release();
	virtual void SetVolume(float volume);
	virtual void SetFrequency(float frequency);
	virtual void SetPan(float pan);
	virtual void SetSurroundPan(int angle);
	virtual void SetReverb(float volume);
	virtual void SetPosition(float x, float y, float z);
	virtual void SetRelativePosition(float x, float y, float z);
	virtual void SetRadius(float inner, float outer);
	virtual void Load(const char *name);
	virtual int IsPlaying();
	virtual int GetType() { return 0; }

	static void Init(int count);
	static void Quit();
	static sndVoice *GetSfxRef();

private:
	sndSfx *Sfx;                         // +0x0C
};

class sndVoiceSong : public sndVoice {
public:
	sndVoiceSong(sndVoice *list, sndSong *song);
	~sndVoiceSong();

	virtual void Play(sndSound *sound, float volume, float pan, float frequency, bool positional);
	virtual bool Pause();
	virtual void Resume();
	virtual void Stop();
	virtual void Release();
	virtual void SetVolume(float volume);
	virtual int IsPlaying();
	virtual int IsLoading();
	virtual int GetType() { return 1; }

	static void Init(int count, const char *path);
	static void Quit();
	static sndVoice *GetSongRef();
	static bool UpdateLoading();
	static bool UpdateStopping();

private:
	// Counts on from Loading, up to MaxLoadUpdates.
	enum { NotLoading, Waiting, BankReady, Loading, MaxLoadUpdates = 60 };

	void CancelLoading();

	sndSong *Song;                       // +0x0C
	sndBank *Bank;                       // +0x10
	int LoadState;                       // +0x14
	bool Released;                       // +0x18, while it was loading
	bool Paused;                         // +0x19
	char FileName[64];                   // +0x1A

	static char *Path;
};

class sndVoiceStream : public sndVoice {
public:
	sndVoiceStream(sndVoice *list, sndStream *stream);
	~sndVoiceStream();

	virtual void PlayFile(const char *name, float volume, float pan, float frequency, bool positional);
	virtual void Play(sndSound *sound, float volume, float pan, float frequency, bool positional);
	virtual bool Pause();
	virtual void Resume();
	virtual void Stop();
	virtual void Release();
	virtual void SetVolume(float volume);
	virtual int IsPlaying();
	virtual int GetPosition();
	virtual int GetType() { return 2; }

	static void Init(int count, const char *path);
	static void Quit();
	static sndVoice *GetStreamRef();
	static bool UpdateStopping();

private:
	sndStream *File;                     // +0x0C

	static char *Path;
};

#endif
