// The file name is in the exe. The class name follows the others, and the names of its members are those of the file's
// keywords (Volume, MuteOnPause, PauseOnSilence) or ours.
#ifndef SND_CONTROL_VOLUMEGROUP_H
#define SND_CONTROL_VOLUMEGROUP_H

#include "core/new.h"
#include "data/fileio.h"

// Sounds with a common volume. A sndControl looks at Changes once in each update.
class sndVolumeGroup : public parFileIO {
public:
	enum { VolumeChanged = 1, ReverbChanged = 2 };

	sndVolumeGroup(bool muteOnPause, const char *name, bool pauseOnSilence);
	~sndVolumeGroup();

	// All groups are in one file.
	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual const char *GetDirName() { return "tune\\audio"; }
	virtual float GetVolume();
	virtual void GroupFileIO(datParser &parser);

	void SetVolume(float volume);
	void SetReverb(float reverb);
	void SetPaused(bool paused);
	void Update(int changes);
	void Release()
	{
		if (--UserCount == 0)
			delete this;
	}

	static void Init();
	static void Quit();                  // empty, one of many at 0x005C3560
	static void PauseAll(bool paused);
	static void ClearChanges();

#line 18 "..\\snd_control/volumegroup.h"
	static sndVolumeGroup *CreateDefault() { return NEW sndVolumeGroup(true, "Default", false); }

	float CurrentVolume;                 // +0x0C
	float Volume;                        // +0x10
	float Reverb;                        // +0x14
	int Changes;                         // +0x18
	bool MuteOnPause;                    // +0x1C
	bool PauseOnSilence;                 // +0x1D
	bool Silent;                         // +0x1E
	bool Paused;                         // +0x1F
	int UserCount;                       // +0x20
	sndVolumeGroup *Next;                // +0x24
	char *GroupName;                     // +0x28

	static sndVolumeGroup *First;
};

#endif
