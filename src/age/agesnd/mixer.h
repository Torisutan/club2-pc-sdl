// The file and its names are ours. Retail has Miles here; the sound of this mixer follows what Miles was measured to do.
#ifndef AGESND_MIXER_H
#define AGESND_MIXER_H

// Mixes what plays into the sound device, on a thread of SDL.
class sndMixer {
public:
	enum { Rate = 44100 };

	static bool Init();
	static void Quit();

	// Between these two nothing is mixed, so what plays may change.
	static void Lock();
	static void Unlock();
};

// A sound in memory: one channel of 16 bits.
class sndMixerSample {
public:
	sndMixerSample() { Playing = false; }

	void Start(const short *data, int length, int loopStart);	// loopStart is -1 if it plays once
	void Stop() { Playing = false; }
	void Resume() { Playing = Position < Length; }
	void SetRate(int rate) { Step = (double)rate / sndMixer::Rate; }
	void SetLevels(float left, float right) { Left = left; Right = right; }
	bool IsPlaying() const { return Playing; }

	void Mix(float *out, int count);	// adds to pairs of left and right

private:
	int Get(int index) const;

	const short *Data;
	int Length;                          // these three in samples
	int LoopStart;
	double Position;
	double Step;
	float Left;
	float Right;
	bool Playing;
};

// What Miles makes of a volume from 0 to 1.
float sndMixerLevel(float volume);

// How loud each side is when the sound is in the middle: 0.5 to the power of 0.3.
const float sndMixerCenter = 0.8122524f;

#endif
