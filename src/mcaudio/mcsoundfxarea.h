// The file name and the text keywords are in the exe, the other names in this file are ours.
#ifndef MCAUDIO_MCSOUNDFXAREA_H
#define MCAUDIO_MCSOUNDFXAREA_H

#include "atl/array.h"
#include "mcaudio/mcsoundfx.h"
#include "snd_control/control3d.h"

class datBaseTokenizer;
class mcPlaylist;
class sndBank;

// A sound that is heard inside one or more spheres of which only the upper half counts.
class mcAreaControl : public snd3DControl {
public:
	mcAreaControl();

	virtual void Play();
	virtual void Update();

	void SetCount(int count) { Areas.SetCount(count); }
	void SetArea(int index, const Vector3 &center, float inner, float outer);
	void SetRadius(int index, float inner, float outer);
	void Load(datBaseTokenizer &tokenizer);
	void UpdateSound();

private:
	struct Area {
		Vector3 Center;                  // +0x00
		float Inner;                     // +0x0C, full volume inside
		float Inner2;                    // +0x10, squared
		float Outer;                     // +0x14, silent outside
		float Outer2;                    // +0x18, squared
	};

	float ComputeVolume(const Vector3 &listener, const Vector3 &center, float inner, float outer);

	atArray<Area> Areas;                 // +0x6C
};

// The sounds of a place in the city. They play once, looped, or again after a random time.
class mcSoundFxArea : public mcSoundPicker {
public:
	enum {
		Starting = 0x01,
		Playing = 0x02,
		Looped = 0x04,
		OnDemand = 0x08
	};

	mcSoundFxArea();
	~mcSoundFxArea();

	virtual void AddSound(const char *name);
	virtual void Update();
	virtual void Load(datBaseTokenizer &tokenizer);

	void Play();
	void Stop();
	void SetOnDemand() { Flags |= OnDemand; }
	void SetGroup(sndVolumeGroup *group);
	void AddStreams(sndBank *bank, bool looped);

	mcAreaControl Control;               // +0x18
	mcPlaylist *Playlist;                // +0x8C, in place of the sounds
	int Flags;                           // +0x90
	float MinRetriggerTime;              // +0x94
	float MaxRetriggerTime;              // +0x98
	float RetriggerTime;                 // +0x9C
};

#endif
