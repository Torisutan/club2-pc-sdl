// sndControl with SetVolume, Update and AllocateVoice are names from the exe's messages. The other names are ours.
#ifndef SND_CONTROL_CONTROL_H
#define SND_CONTROL_CONTROL_H

#include "data/base.h"
#include "snd_control/volumegroup.h"

#include <math.h>

class sndSound;
class sndVoice;

// Plays one sound at a time. It has a voice only while the sound can be heard.
class sndControl : public datBase {
public:
	enum EnumState { Stopped, Starting, Playing, Paused };
	enum {
		VolumeChanged = 0x01,
		FrequencyChanged = 0x02,
		PanChanged = 0x04,
		ReverbChanged = 0x08,
		GroupChanged = 0x10,
		PositionChanged = 0x20,
		RadiusChanged = 0x40,
		PlayedChanges = VolumeChanged | FrequencyChanged | PanChanged | GroupChanged	// what Play passes to the voice
	};

	sndControl();
	sndControl(const char *name);
	virtual ~sndControl();

	// A sound of a bank, or a file if the name starts with Direct:
	virtual bool SetSound(const char *name);
	virtual bool SetSound(sndSound *sound);
	virtual void Play();
	virtual void Pause();
	virtual void Resume();
	virtual void Stop();
	virtual float GetVolume();
	virtual float GetFrequency();
	virtual float GetPan() { return Pan; }
	virtual float GetReverb();
	virtual void Update(unsigned short changes);
	virtual void Update();
	virtual bool IsPlaying() { return State != Stopped; }

	void SetVolume(float volume);
	void SetFrequency(float frequency);
	void SetPan(float pan);
	void SetReverb(float reverb);
	void SetGroup(sndVolumeGroup *group);
	bool HasStarted();
	bool IsPaused() const { return State == Paused; }
	bool IsLooped();

	static void InitClass(int sfxCount, int songCount, int streamCount, const char *streamPath, const char *songPath);
	static void QuitClass();
	static void CreateDefaultGroup();
	static void DeleteDefaultGroup();
	static const sndVolumeGroup *GetDefaultGroup() { return DefaultGroup; }	// our name
	static void UpdateAll();
	static void StopAll();
	static void SetReverbVolume(float volume);

protected:
	float GetGroupVolume()
	{
		float volume = GetVolume();
		if (Group)
			volume *= Group->CurrentVolume;
		return sqrtf(volume);
	}

	sndSound *Sound;                     // +0x04
	sndVolumeGroup *Group;               // +0x08
	int State;                           // +0x0C
	sndVoice *Voice;                     // +0x10
	unsigned short Changes;              // +0x14
	char Positional;                     // +0x16
	char *DirectName;                    // +0x18
	const char *FileName;                // +0x1C
	float Volume;                        // +0x20
	float Frequency;                     // +0x24
	float Pan;                           // +0x28, 0 to 1 from left to right, up to 2 behind the listener
	float Reverb;                        // +0x2C
	sndControl *Previous;                // +0x30
	sndControl *Next;                    // +0x34

	static bool SurroundPan;
	static sndVolumeGroup *DefaultGroup;
	static float ReverbVolume;
	static sndControl *First;
	static bool MasterVolumeSet;

private:
	void Init();
};

#endif
