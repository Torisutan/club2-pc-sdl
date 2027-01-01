#include "mcaudio/mcsoundfxarea.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcmusic.h"
#include "mcaudio/racespeech.h"
#include "core/new.h"
#include "core/output.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "data/tokenizer.h"
#include "snd_control/bank.h"

#include <math.h>
#include <string.h>


// 0x00530F10
mcAreaControl::mcAreaControl()
{
}

// 0x00530640
float mcAreaControl::ComputeVolume(const Vector3 &listener, const Vector3 &center, float inner, float outer)
{
	float x = listener.x - center.x;
	float z = listener.z - center.z;
	float distance2 = x * x + z * z;
	float y = listener.y - center.y + 1.0f;
	if (outer * outer < distance2 || y < 0.0f)
		return 0.0f;

	float distance = sqrtf(y * y + distance2);
	if (distance > outer)
		return 0.0f;

	float volume = 1.0f - (distance - inner) / (outer - inner);
	if (volume > 1.0f)
		volume = 1.0f;
	return volume;
}

// 0x00530820
void mcAreaControl::UpdateSound()
{
	if (!ListenerCount)
		return;

	const sndListener *nearest = &Listeners[0];
	float nearestDistance = Areas[0].Center.Dist2(Listeners[0].Position);
	for (int i = 1; i < ListenerCount; i++) {
		float distance = Areas[0].Center.Dist2(Listeners[i].Position);
		if (distance < nearestDistance) {
			nearestDistance = distance;
			nearest = &Listeners[i];
		}
	}

	float loudest = 0.0f;
	int count = Areas.GetCount();
	for (int j = 0; j < count; j++) {
		float volume = ComputeVolume(nearest->Position, Areas[j].Center, Areas[j].Inner, Areas[j].Outer);
		if (volume > loudest)
			loudest = volume;
	}
	if (loudest != DistanceVolume) {
		Changes |= VolumeChanged;
		DistanceVolume = loudest;
	}
}

// 0x00530F30
void mcAreaControl::Play()
{
	if (Changes & PositionChanged)
		UpdateSound();
	if (DistanceVolume != 0.0f) {
		Idle = false;
		sndControl::Play();
	} else {
		Idle = !IsLooped();
	}
}

// 0x00530A80
void mcAreaControl::Update()
{
	if (Idle) {
		LastPosition = Position;
		return;
	}

	UpdateSound();
	LastPosition = Position;
	if (Changes && Idle) {
		if (IsLooped()) {
			if (DistanceVolume != 0.0f)
				sndControl::Play();
		} else {
			Idle = true;
		}
	} else {
		sndControl::Update();
	}
}

// 0x00530B00
void mcAreaControl::SetArea(int index, const Vector3 &center, float inner, float outer)
{
	Areas[index].Center = center;
	Areas[index].Inner = inner;
	Areas[index].Outer = outer;
	Areas[index].Inner2 = inner * inner;
	Areas[index].Outer2 = outer * outer;
}

// 0x00530B60
void mcAreaControl::SetRadius(int index, float inner, float outer)
{
	Areas[index].Inner = inner;
	Areas[index].Outer = outer;
	Areas[index].Inner2 = inner * inner;
	Areas[index].Outer2 = outer * outer;
}

// 0x00530BA0
void mcAreaControl::Load(datBaseTokenizer &tokenizer)
{
	char name[32];

	if (tokenizer.CheckToken("Volume"))
		SetVolume(tokenizer.GetFloat());

	int count = Areas.GetCount();
	for (int i = 0; i < count; i++) {
		if (i == 0)
			strncpy(name, "InRadius", sizeof(name));
		else
			formatf(name, sizeof(name), "InRadius%d", i + 1);
		float inner = tokenizer.CheckToken(name) ? tokenizer.GetFloat() : DefaultInnerRadius;

		if (i == 0)
			strncpy(name, "OutRadius", sizeof(name));
		else
			formatf(name, sizeof(name), "OutRadius%d", i + 1);
		float outer = tokenizer.CheckToken(name) ? tokenizer.GetFloat() : DefaultOuterRadius;

		SetRadius(i, inner, outer);
	}

	if (tokenizer.CheckToken("PanSetting"))
		Flags |= tokenizer.GetInt();
	if (tokenizer.CheckToken("Doppler"))
		Flags |= tokenizer.GetInt() ? Doppler : 0;
}

// 0x00530F70
mcSoundFxArea::mcSoundFxArea()
{
	Flags = 0;
	MinRetriggerTime = 0.0f;
	MaxRetriggerTime = 0.0f;
	RetriggerTime = 0.0f;
	Playlist = 0;
}

// 0x00530FB0
mcSoundFxArea::~mcSoundFxArea()
{
	delete Playlist;
}

// 0x005306F0
void mcSoundFxArea::Stop()
{
	Control.Stop();
	Flags = 0;
	RetriggerTime = 0.0f;
	if (Playlist)
		Playlist->SetPlays(1);
}

// 0x00530720
void mcSoundFxArea::AddSound(const char *name)
{
	if (!strncmp(name, "Playlist:", 9)) {
#line 356
		Playlist = NEW mcPlaylist;
		if (!Playlist->Load(name + 9)) {
			delete Playlist;
			Playlist = 0;
		}
	} else {
		mcSoundPicker::AddSound(name);
	}
}

// 0x005307A0
void mcSoundFxArea::SetGroup(sndVolumeGroup *group)
{
	Control.SetGroup(group);
}

// 0x005307B0
void mcSoundFxArea::AddStreams(sndBank *bank, bool looped)
{
	for (int i = 0; i < NumSounds; i++) {
		const char *name = Sounds[i];
		if (!strncmp(name, "Stream:", 7))
			bank->AddStream(name + 7, looped);
	}
	if (Playlist)
		Playlist->AddStreams(bank, looped);
}

// 0x00530D00
void mcSoundFxArea::Play()
{
	Flags |= Starting;
	if (!Control.IsIdle())
		Control.Stop();
	Control.UpdateSound();
	if (Control.GetVolume() != 0.0f) {
		if (Playlist) {
			AUDIOMGR->Speech->Play(Playlist, 2.0f, false, -1);
		} else {
			const char *name;
			PickSound(name);
			Control.SetSound(name);
			Control.Play();
		}
	}
}

// 0x00530D90
void mcSoundFxArea::Update()
{
	if (Flags & Starting) {
		Play();
		if (Control.IsIdle()) {
			if (!(Flags & Looped))
				Flags ^= Starting;
		} else {
			Flags ^= Starting | Playing;
		}
	} else if (Flags & Playing) {
		if (Control.IsIdle()) {
			if (!(Flags & Looped)) {
				Flags ^= Playing;
			} else {
				Flags ^= Playing;
				Flags |= Starting;
			}
		}
	} else if (Flags & Looped) {
		Flags = Looped | Starting;
	} else if (!(Flags & OnDemand)) {
		if (RetriggerTime < 0.0f) {
			Flags |= Starting;
			RetriggerTime = (MaxRetriggerTime - MinRetriggerTime) * LocalRandom.frand() + MinRetriggerTime;
		} else {
			RetriggerTime -= datTimeManager::GetSeconds();
		}
	} else {
		RetriggerTime = 0.0f;
	}
}

// 0x00530E80
void mcSoundFxArea::Load(datBaseTokenizer &tokenizer)
{
	mcSoundPicker::Load(tokenizer);
	if (tokenizer.CheckToken("Looped"))
		Flags |= tokenizer.GetInt() & Looped;
	if (tokenizer.CheckToken("MinRetriggerTime"))
		MinRetriggerTime = tokenizer.GetFloat();
	if (tokenizer.CheckToken("MaxRetriggerTime"))
		MaxRetriggerTime = tokenizer.GetFloat();
	Control.Load(tokenizer);
}
