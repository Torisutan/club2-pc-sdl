// The class and member names are ours; the text keywords are in the exe.
#ifndef MCAUDIO_MCSOUNDFX_H
#define MCAUDIO_MCSOUNDFX_H

#include "data/base.h"

class datBaseTokenizer;
class snd3DControl;
class sndControl;
class sndVolumeGroup;
class Vector3;

// A list of sound names.
class mcSoundList : public datBase {
public:
	mcSoundList();
	~mcSoundList();

	virtual void AddSound(const char *name);
	virtual void Update() = 0;
	virtual void Load(datBaseTokenizer &tokenizer);

	void Init(int maxSounds, const char *fileName);
	bool LoadFile(const char *fileName);

	char **Sounds;             // +0x04
	int MaxSounds;             // +0x08
	int NumSounds;             // +0x0C
};

// Picks one sound of the list each time.
class mcSoundPicker : public mcSoundList {
public:
	enum { PickRandom, PickInOrder };

	mcSoundPicker();
	~mcSoundPicker();

	virtual void Update() {}
	virtual void Load(datBaseTokenizer &tokenizer);

	int PickIndex();
	void PickSound(const char *&name);
	void PlayNext(int index) { PickMethod = PickInOrder; LastPick = index - 1; }	// the next sound to play

	int PickMethod;            // +0x10
	int LastPick;              // +0x14
};

class mcSoundFx : public mcSoundPicker {
public:
	mcSoundFx();
	~mcSoundFx();

	virtual void Load(datBaseTokenizer &tokenizer);
	virtual void Play(sndVolumeGroup *group);
	virtual void Start(sndVolumeGroup *group);

	bool IsPlaying();
	void SetVolume(float volume);
	void SetFrequency(float frequency);

	float Volume;              // +0x18
	float Frequency;           // +0x1C
	sndControl *Control;       // +0x20
};

class mcSoundFx3D : public mcSoundFx {
public:
	mcSoundFx3D();
	~mcSoundFx3D();

	virtual void Load(datBaseTokenizer &tokenizer);
	virtual void Play(sndVolumeGroup *) {}
	virtual void Start(sndVolumeGroup *) {}
	virtual void PlayAt(const Vector3 &position, sndVolumeGroup *group);
	virtual void StartAt(const Vector3 &position, sndVolumeGroup *group);
	virtual void SetPosition(const Vector3 &position);

	void SetRadius(float inner, float outer) { RadiusInner = inner; RadiusOuter = outer; }
	snd3DControl *GetControl();

	float RadiusInner;         // +0x24
	float RadiusOuter;         // +0x28
};

#endif
