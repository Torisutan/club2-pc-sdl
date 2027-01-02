// The file and its names are ours. Retail has the synthesizer of DirectMusic here; this one follows what that was measured to do.
#ifndef AGESND_SYNTH_H
#define AGESND_SYNTH_H

#include <string.h>

// One piece of a RIFF file.
struct sndChunk {
	unsigned int Id;
	unsigned int List;                   // what a RIFF or LIST holds, 0 for other pieces
	const char *Data;
	size_t Size;

	// Takes the next piece from what is left, false at the end or if it is damaged.
	static bool Next(const char *&data, size_t &left, sndChunk &chunk);
	// The first piece with this id, or the first list that holds this.
	static bool Find(const char *data, size_t left, unsigned int id, sndChunk &chunk);

	template <class T> T Get(size_t offset) const
	{
		T value = T();
		if (offset + sizeof(T) <= Size)
			memcpy(&value, Data + offset, sizeof(T));
		return value;
	}
};

// Plays the notes of one song with the instruments of a .dls file, on 16 channels.
class sndSynth {
public:
	enum { Rate = 22050, NumChannels = 16 };

	sndSynth();
	~sndSynth();

	bool Load(const char *data, size_t size);	// the file has to stay in memory
	void Unload();

	void SetPatch(int channel, unsigned int patch);
	void NoteOn(int channel, int note, int velocity, int length);	// length in samples
	void Control(int channel, int control, int value);
	void Bend(int channel, int value);
	void Release();                      // ends all notes
	void Silence();                      // at once

	void Mix(float *out, int count);	// adds to pairs of left and right

private:
	enum { MaxVoices = 64, Step = 32, ReverbLines = 4, ReverbLength = 2048 };

	// What a region and its instrument say about a note.
	struct Articulation {
		float Attack, Hold, Decay, Release;	// of the volume, in seconds
		float Sustain;                   // in decibels below the peak
		float Pan;                       // -0.5 to 0.5
		float Attack2, Decay2, Release2, Sustain2, Pitch2;	// of the pitch: Pitch2 in cents
		float LfoRate, LfoDelay, LfoPitch, LfoGain, LfoWheelPitch;
	};
	struct Region {
		unsigned int Patch;
		unsigned short Low, High;        // keys
		const short *Samples;
		int Length, LoopStart, LoopLength;	// LoopLength is 0 if it plays once
		int SampleRate;
		float Key;                       // that plays it as it is
		float Gain;                      // in decibels
		Articulation Art;
	};
	struct Channel {
		unsigned int Patch;
		int Volume, Expression, Pan, Wheel, Bend;
		bool Sustain;
	};
	struct Voice {
		const Region *Source;            // 0 if it is free
		int Channel, Note;
		float Velocity;                  // in decibels
		double Position;
		int Age, Left;                   // samples since the start, and until the note ends
		int ReleaseAge;                  // -1 before the end
		float ReleaseLevel, ReleasePitch;
		float LeftGain, RightGain;
	};

	void AddInstrument(const sndChunk &instrument, const sndChunk &pool);
	static void ReadArticulation(const sndChunk &list, Articulation &art);
	void Start(const Region &region, int channel, int note, int velocity, int length);
	float GetLevel(const Voice &voice) const;
	void MixVoice(Voice &voice, float *out, float *send, int count);
	void MixReverb(const float *send, float *out, int count);	// makes out quieter too

	Region *Regions;
	int RegionCount;
	Channel Channels[NumChannels];
	Voice Voices[MaxVoices];
	float Lines[ReverbLines][ReverbLength];
	int LineAt;
};

#endif
