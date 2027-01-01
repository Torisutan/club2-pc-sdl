#include "snd_control/volumegroup.h"
#include "data/parser.h"
#include "data/string.h"


// #line gives an allocation its original line number, which the exe holds.

sndVolumeGroup *sndVolumeGroup::First;

// Below this a group is silent.
static const float SilentVolume = 0.005f;

// 0x005D6680
sndVolumeGroup::sndVolumeGroup(bool muteOnPause, const char *name, bool pauseOnSilence)
{
	CurrentVolume = 1.0f;
	Volume = 1.0f;
	Reverb = 0.0f;
	Changes = 0;
	MuteOnPause = muteOnPause;
	PauseOnSilence = pauseOnSilence;
	Silent = false;
	Paused = false;
	UserCount = 1;
	Next = First;
	First = this;
#line 28
	GroupName = StringDuplicate(name, __FILE__, __LINE__);
}

// 0x005D66F0
sndVolumeGroup::~sndVolumeGroup()
{
	delete[] GroupName;
	sndVolumeGroup **group = &First;
	while (*group && *group != this)
		group = &(*group)->Next;
	*group = Next;
}

// 0x005D6730
float sndVolumeGroup::GetVolume()
{
	if (Paused && MuteOnPause)
		return 0.0f;
	return Volume;
}

// 0x005D6750
void sndVolumeGroup::Update(int changes)
{
	if (!Paused || !MuteOnPause) {
		CurrentVolume = GetVolume();
		if (PauseOnSilence)
			Silent = CurrentVolume < SilentVolume;
	}
	Changes |= changes;
}

// 0x005C3560
void sndVolumeGroup::Quit()
{
}

// 0x005D67D0
void sndVolumeGroup::Init()
{
	First = 0;
}

// 0x005D67E0
void sndVolumeGroup::SetPaused(bool paused)
{
	if (Paused != paused) {
		Paused = paused;
		if (MuteOnPause) {
			Changes |= VolumeChanged;
			CurrentVolume = GetVolume();
			if (PauseOnSilence && CurrentVolume < SilentVolume)
				Silent = true;
			else
				Silent = paused;
		}
	}
}

// 0x005D6840
void sndVolumeGroup::PauseAll(bool paused)
{
	for (sndVolumeGroup *group = First; group; group = group->Next)
		group->SetPaused(paused);
}

// 0x005D6870
void sndVolumeGroup::ClearChanges()
{
	for (sndVolumeGroup *group = First; group; group = group->Next)
		group->Changes = 0;
}

// 0x005D6890
void sndVolumeGroup::FileIO(datParser &parser)
{
	for (sndVolumeGroup *group = First; group; group = group->Next) {
		datParser *child = parser.AddParser(group->GroupName);
		group->GroupFileIO(*child);
	}
}

// 0x005D68D0
void sndVolumeGroup::GroupFileIO(datParser &parser)
{
	parser.AddValue("Volume", &Volume);
	parser.AddValue("MuteOnPause", &MuteOnPause);
	parser.AddValue("PauseOnSilence", &PauseOnSilence);
}

// 0x005D6940
void sndVolumeGroup::SetVolume(float volume)
{
	Volume = volume;
	Update(VolumeChanged);
}

// 0x005D6960
void sndVolumeGroup::SetReverb(float reverb)
{
	if (reverb > 0.0f || Reverb != reverb) {
		Reverb = reverb;
		Update(ReverbChanged);
	}
}

// 0x005D69A0
void sndVolumeGroup::AfterLoad()
{
	for (sndVolumeGroup *group = First; group; group = group->Next)
		group->SetVolume(group->Volume);
}
