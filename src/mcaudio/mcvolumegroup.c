#include "mcaudio/mcvolumegroup.h"
#include "mcgame/options.h"
#include "snd_control/control.h"


// 0x0052BD50
mcVolumeGroup::mcVolumeGroup(bool muteOnPause, const char *name, int option, bool pauseOnSilence)
	: sndVolumeGroup(muteOnPause, name, pauseOnSilence)
{
	Option = option;
	Fade = 1.0f;
}

// 0x0052BDA0
mcVolumeGroup::~mcVolumeGroup()
{
}

// 0x0052BDB0
void mcVolumeGroup::SetFade(float fade)
{
	if (Fade != fade) {
		Fade = fade;
		Update(VolumeChanged);
	}
}

// 0x0052BDE0
float mcVolumeGroup::GetVolume()
{
	if (Option >= NoOption)
		return sndVolumeGroup::GetVolume() * Fade;

	float volume = Options.Volumes[Option];
	return sndVolumeGroup::GetVolume() * Fade * volume;
}

// 0x0052BE20
void mcVolumeGroup::GroupFileIO(datParser &parser)
{
	sndVolumeGroup::GroupFileIO(parser);
}

// 0x0052BE30
void mcVolumeGroup::UpdateOptions()
{
	if (Options.VolumesChanged) {
		Options.UpdateVolumes(false);
		for (sndVolumeGroup *group = First; group; group = group->Next)
			group->Update(VolumeChanged);
	}
}

// 0x0052BE70
void mcVolumeGroup::SetPaused(bool paused, int option1, int option2)
{
	for (sndVolumeGroup *group = First; group; group = group->Next) {
		if (group->MuteOnPause) {
			// The default group has no option. The original read behind it.
			int option = group == sndControl::GetDefaultGroup() ? NoOption : ((mcVolumeGroup *)group)->Option;
			if (option != option1 && option != option2)
				group->SetPaused(paused);
			else
				group->SetPaused(!paused);
		}
	}
}

// 0x0052BEE0
void mcVolumeGroup::PauseAllButMusic()
{
	SetPaused(true, Music, Music);
}

// 0x0052BEF0
void mcVolumeGroup::PauseMusic()
{
	SetPaused(true, Music, Speech);
}

// 0x0052BF00
void mcVolumeGroup::ResumeAllButSpeech()
{
	SetPaused(false, Speech, Speech);
}
