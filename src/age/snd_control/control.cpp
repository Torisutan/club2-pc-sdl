#include "snd_control/control.h"
#include "snd_control/Soundvoice.h"
#include "snd_control/bank.h"
#include "snd_control/manager.h"
#include "snd_control/sound.h"
#include "agesnd/system.h"
#include "core/output.h"
#include "data/string.h"
#include "data/timer.h"

#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

bool sndControl::SurroundPan;
sndVolumeGroup *sndControl::DefaultGroup;
float sndControl::ReverbVolume;
sndControl *sndControl::First;
bool sndControl::MasterVolumeSet;

// Below this a sound cannot be heard and gets no voice.
static const float MinVolume = 0.005f;
static const float VolumeStep = 0.005f;

// 0x005D5210
void sndControl::Init()
{
	FileName = "";
	DirectName = 0;
	Voice = 0;
	Frequency = 1.0f;
	Volume = 1.0f;
	Pan = 0.0f;
	Reverb = 0.0f;
	State = Stopped;
	Positional = false;
	Previous = 0;
	Next = First;
	Group = DefaultGroup;
	if (DefaultGroup)
		DefaultGroup->UserCount++;
	Changes = 0;
	if (First)
		First->Previous = this;
	First = this;
	Sound = 0;
}

// 0x005D5280
void sndControl::InitClass(int sfxCount, int songCount, int streamCount, const char *streamPath, const char *songPath)
{
	First = 0;
	DefaultGroup = 0;
	ReverbVolume = 0.0f;
	SurroundPan = false;
	sndVoice::Init(sfxCount, songCount, streamCount, streamPath, songPath);
}

// 0x005D52A0
void sndControl::QuitClass()
{
	while (First)
		delete First;
	sndVoice::Quit();
}

// 0x005D52C0
void sndControl::CreateDefaultGroup()
{
	DefaultGroup = sndVolumeGroup::CreateDefault();
	if (sndManager::Instance->IsEnabled()) {
		sndSystem::SetReverbType(0, REV_MODE_STUDIO_C, 0, 0);
		sndSystem::SetReverbVolume(0, 0.0f, 0.0f);
		sndSystem::Update();
		sndSystem::Update();
	}
}

// 0x005D5330
void sndControl::DeleteDefaultGroup()
{
	DefaultGroup->Release();
	DefaultGroup = 0;
}

// 0x005D5360
bool sndControl::SetSound(const char *name)
{
	if (Sound && name && strcmp(name, Sound->GetName()) == 0)
		return true;

	sndSound *sound = BANKMGR->FindSound(name);
	bool found = SetSound(sound);
	delete[] DirectName;
	DirectName = 0;
	if (!sound && name && strncmp(name, "Direct:", 7) == 0) {
#line 188
		DirectName = StringDuplicate(name + 7, __FILE__, __LINE__);
		found = true;
	}
	return found;
}

// 0x005D5430
bool sndControl::SetSound(sndSound *sound)
{
	bool found = false;
	if (sound) {
		Sound = sound;
		Sound->AddUser();
		if (Sound->GetType() == sndSound::Sfx)
			FileName = ((sndSoundSfx *)Sound)->File;
		else
			FileName = 0;
		found = true;
	}
	return found;
}

// 0x005D5490
void sndControl::Play()
{
	float volume = GetGroupVolume();
	if (volume < MinVolume)
		return;
	if (!Sound && !DirectName)
		return;

	float frequency = GetFrequency();
	float pan = GetPan();
	float reverb = GetReverb();

	if (DirectName) {
		if (!Voice)
			Voice = sndVoiceStream::GetStreamRef();
		if (Voice) {
			Voice->PlayFile(DirectName, volume, pan, frequency, Positional);
			Changes &= ~PlayedChanges;
			State = Starting;
		}
	} else if (Sound->GetType() == sndSound::Stream) {
		if (!Voice)
			Voice = sndVoiceStream::GetStreamRef();
		if (Voice) {
			Voice->Play(Sound, volume, pan, frequency, Positional);
			Changes &= ~PlayedChanges;
			State = Starting;
		}
	} else if (Sound->GetType() == sndSound::Song) {
		if (!Voice)
			Voice = sndVoiceSong::GetSongRef();
		if (Voice) {
			Voice->Play(Sound, volume, pan, frequency, Positional);
			State = Starting;
		}
	} else if (Sound->GetType() == sndSound::Sfx) {
		if (!Voice)
			Voice = sndVoiceSfx::GetSfxRef();
		if (Voice) {
			float frontPan = pan;
			if (pan > 1.0f)
				frontPan = 2.0f - pan;
			Voice->Play(Sound, volume, frontPan, frequency, Positional);
			if (SurroundPan) {
				if (pan < 0.0f)
					pan += 4.0f;
				Voice->SetSurroundPan((int)(pan * 90.0f));
			}
			Changes &= ~PlayedChanges;
			if (reverb > 0.0f)
				Changes |= ReverbChanged;
			State = Starting;
		}
	}
}

// 0x005D56D0
void sndControl::Stop()
{
	if (Voice) {
		if (IsPlaying())
			Voice->Stop();
		Voice->Release();
		Voice = 0;
	}
	State = Stopped;
}

// 0x005D5710
void sndControl::Pause()
{
	if (Voice && IsPlaying() && Voice->Pause())
		State = Paused;
}

// 0x005D5740
void sndControl::Resume()
{
	if (Voice && State == Paused) {
		Voice->Resume();
		State = Playing;
	}
}

// 0x005D5760
void sndControl::SetVolume(float volume)
{
	if (fabs(volume - Volume) < VolumeStep)
		return;
	Volume = volume;
	if (volume < 0.0f) {
		Displayf("sndControl::SetVolume < 0 attempted");
		Volume = 0.0f;
	}
	if (Volume > 1.0f) {
		Displayf("sndControl::SetVolume > 1 attempted");
		Volume = 1.0f;
	}
	Changes |= VolumeChanged;
}

// 0x005D57E0
void sndControl::SetFrequency(float frequency)
{
	if (fabs(frequency - Frequency) < 0.001f)
		return;
	Frequency = frequency;
	Changes |= FrequencyChanged;
}

// 0x005D5810
void sndControl::SetPan(float pan)
{
	Pan = pan;
	Changes |= PanChanged;
}

// 0x005D5820
void sndControl::SetReverb(float reverb)
{
	Reverb = reverb;
	Changes |= ReverbChanged;
}

// 0x005D5830
void sndControl::SetGroup(sndVolumeGroup *group)
{
	if (Group)
		Group->Release();
	Group = group;
	Group->UserCount++;
	Changes |= GroupChanged;
}

// False for a song that is still loading.
// 0x005D5860
bool sndControl::HasStarted()
{
	return Voice && Voice->IsPlaying() && !Voice->IsLoading();
}

// 0x005D5890
bool sndControl::IsLooped()
{
	return Sound && Sound->IsLooped();
}

// 0x005D58B0
float sndControl::GetReverb()
{
	float reverb = Group->Reverb + Reverb;
	if (reverb >= 1.0f)
		reverb = 1.0f;
	return reverb;
}

// 0x005D58D0
void sndControl::Update()
{
	if (Voice) {
		switch (State) {
		case Starting:
			State = Playing;
			break;
		case Playing:
			if (!Voice->IsPlaying()) {
				State = Stopped;
				Voice->Release();
				Voice = 0;
			}
			break;
		case Paused:
			if (!Voice->IsPlaying()) {
				State = Stopped;
				Voice->Release();
				Voice = 0;
			}
			break;
		}
	}

	if (Voice) {
		if (Group) {
			int changes = Group->Changes;
			if (changes) {
				if (changes & sndVolumeGroup::VolumeChanged)
					Changes |= GroupChanged;
				if (changes & sndVolumeGroup::ReverbChanged)
					Changes |= ReverbChanged;
			}
		}
		if (Changes) {
			Update(Changes);
			Changes = 0;
		}
	}
}

// 0x005D5950
void sndControl::Update(unsigned short changes)
{
	if (changes & (VolumeChanged | GroupChanged)) {
		float volume = GetGroupVolume();
		if (changes & GroupChanged) {
			if (Group->Silent)
				Pause();
			else
				Resume();
		}
		if (volume < 0.0f || volume > 1.0f)
			Errorf("sndControl::Update - invalid volume %f", volume);

		if (volume < MinVolume) {
			if (State != Paused) {
				if (IsLooped())
					sndControl::Stop();
				else
					Stop();
				return;
			}
		} else {
			Voice->SetVolume(volume);
		}
	}

	if (changes & PanChanged) {
		float pan = GetPan();
		if (SurroundPan) {
			if (pan < 0.0f)
				pan += 4.0f;
			Voice->SetSurroundPan((int)(pan * 90.0f));
		} else {
			if (pan > 1.0f)
				pan = 2.0f - pan;
			float half = pan * 0.5f;
			Voice->SetPan(half + 0.5f);
		}
	}
	if (changes & FrequencyChanged) {
		float frequency = GetFrequency();
		Voice->SetFrequency(frequency);
	}
	if (changes & ReverbChanged) {
		float reverb = GetReverb();
		Voice->SetReverb(reverb);
	}
}

// 0x005D5AC0
void sndControl::UpdateAll()
{
	sndControl *next;
	for (sndControl *control = First; control; control = next) {
		next = control->Next;
		control->Update();
	}

	if (!MasterVolumeSet && sndManager::Instance->IsEnabled()) {
		sndSystem::SetMasterVolume(1.0f, 1.0f);
		MasterVolumeSet = true;
	}

	sndVolumeGroup::ClearChanges();
	sndVoiceStream::UpdateStopping();
	sndVoiceSong::UpdateStopping();
	sndVoiceSong::UpdateLoading();
}

// Waits until the driver has stopped everything.
// 0x005D5B30
void sndControl::StopAll()
{
	if (sndManager::Instance->IsEnabled()) {
		while (sndVoiceSong::UpdateLoading()) {
			Timer::Sleep(20);
			sndSystem::Update();
		}

		sndControl *next;
		for (sndControl *control = First; control; control = next) {
			next = control->Next;
			control->Stop();
		}

		while (sndVoiceSong::UpdateStopping()) {
			Timer::Sleep(20);
			sndSystem::Update();
		}
		while (sndVoiceStream::UpdateStopping()) {
			Timer::Sleep(20);
			sndSystem::Update();
		}
	}
}

// 0x005D5BC0
void sndControl::SetReverbVolume(float volume)
{
	if (volume != ReverbVolume) {
		if (sndManager::Instance->IsEnabled())
			sndSystem::SetReverbVolume(0, volume, volume);
		ReverbVolume = volume;
	}
}

// 0x005D5C00
sndControl::sndControl(const char *name)
{
	Init();
	if (name && strlen(name))
		sndControl::SetSound(name);
}

// 0x005D5C40
float sndControl::GetVolume()
{
	return Volume;
}

// 0x005D5C50
float sndControl::GetFrequency()
{
	return Frequency;
}

// 0x005D5C60
sndControl::sndControl()
{
	Init();
}

// 0x005D5C70
sndControl::~sndControl()
{
	delete[] DirectName;
	sndControl::Stop();
	if (Group)
		Group->Release();

	if (First == this)
		First = Next;
	if (Next)
		Next->Previous = Previous;
	if (Previous)
		Previous->Next = Next;
}
