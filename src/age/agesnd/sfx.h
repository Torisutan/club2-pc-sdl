// The class name is in the exe. The names of its members are ours, after the commands that they send.
#ifndef AGESND_SFX_H
#define AGESND_SFX_H

// One of the short sounds that play from a bank in memory.
class sndSfx {
public:
	static void Init(int count);
	static void Reset();
	static void Quit();
	static void StopAll();
	static sndSfx *Get(int number);
	static int GetCount();

	int Load(const char *name);
	void PlayMidiEx(int bank, int program, int note, int volume, int pan, bool positional);
	void PlayMidiExPitch(int bank, int program, int note, int volume, int pan, int pitch, bool positional);
	void Stop();
	void SetVolume(float volume);
	void SetPitch(float octaves);
	void SetPan(float pan);
	void SetSurroundPan(int angle);
	void SetReverbVolume(float volume);
	void SetPosition(float x, float y, float z, bool relative);
	void SetRadius(float inner, float outer);
	int IsPlaying();
	int IsPaused();
	int GetStatus();
	void SetVoice(int voice);
	void SetStatus(int status);

	static void SetProvider(int type, int provider);

private:
	int Number;                          // +0x00
	int Voice;                           // +0x04, of the hardware, or -1
	int Status;                          // +0x08, an AudioStatus

	static int Count;
	static sndSfx *Sfx;
};

#endif
