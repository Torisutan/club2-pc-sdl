// The file name is in the exe, the names in it are ours.
#ifndef MCAUDIO_MCVOLUMEGROUP_H
#define MCAUDIO_MCVOLUMEGROUP_H

#include "core/new.h"
#include "snd_control/volumegroup.h"

// A volume group that also follows a slider of the audio options and can be faded by the game.
class mcVolumeGroup : public sndVolumeGroup {
public:
	enum EnumOption { Effects, Speech, Music, Engine, NoOption };

	mcVolumeGroup(bool muteOnPause, const char *name, int option, bool pauseOnSilence);
	~mcVolumeGroup();

#line 11 "..\\mcaudio/mcvolumegroup.h"
	static mcVolumeGroup *Create(bool muteOnPause, const char *name, int option, bool pauseOnSilence) { return NEW mcVolumeGroup(muteOnPause, name, option, pauseOnSilence); }

	virtual float GetVolume();
	virtual void GroupFileIO(datParser &parser);

	void SetFade(float fade);

	static void UpdateOptions();
	static void SetPaused(bool paused, int option1, int option2);
	static void PauseMusic();
	static void PauseAllButMusic();
	static void ResumeAllButSpeech();

	int Option;                // +0x2C
	float Fade;                // +0x30
};

#endif
