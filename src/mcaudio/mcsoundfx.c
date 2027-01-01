#include "mcaudio/mcsoundfx.h"
#include "snd_control/control3d.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/random.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/tokenizer.h"

#include <string.h>


// 0x0052D940
mcSoundList::mcSoundList()
{
	NumSounds = 0;
	MaxSounds = 0;
	Sounds = 0;
}

// 0x0052D3D0
mcSoundList::~mcSoundList()
{
	if (MaxSounds) {
		for (int i = 0; i < MaxSounds; i++)
			delete[] Sounds[i];
		delete[] Sounds;
	}
}

// 0x0052D980
void mcSoundList::Init(int maxSounds, const char *fileName)
{
	if (fileName && LoadFile(fileName))
		return;

	if (Sounds) {
		for (int i = 0; i < MaxSounds; i++)
			delete[] Sounds[i];
		delete[] Sounds;
	}

	if (maxSounds) {
#line 62
		Sounds = NEW char *[maxSounds];
		memset(Sounds, 0, maxSounds * sizeof(char *));
	} else {
		Sounds = 0;
	}
	MaxSounds = maxSounds;
}

// 0x0052D420
void mcSoundList::AddSound(const char *name)
{
	if (NumSounds < MaxSounds) {
		if (name && *name) {
#line 108
			Sounds[NumSounds] = StringDuplicate(name, __FILE__, __LINE__);
			NumSounds++;
		} else {
			Sounds[NumSounds] = 0;
			NumSounds++;
		}
	}
}

// 0x0052D5E0
bool mcSoundList::LoadFile(const char *fileName)
{
	Stream *stream = ASSETP->Open(fileName, "sndDat", false, true);
	if (!stream)
		return false;

	datTokenizer tokenizer(fileName, stream);
	Load(tokenizer);
	stream->Close();
	return true;
}

// 0x0052D470
void mcSoundList::Load(datBaseTokenizer &tokenizer)
{
	char name[100];
	int maxSounds;

	if (!tokenizer.CheckToken("MaxSounds") || (maxSounds = tokenizer.GetInt()) == 0)
		maxSounds = 1;

	if (Sounds) {
		for (int i = 0; i < MaxSounds; i++) {
			delete[] Sounds[i];
			Sounds[i] = 0;
		}
		if (MaxSounds != maxSounds) {
			delete[] Sounds;
			Sounds = 0;
		}
	}
	if (!Sounds) {
		MaxSounds = maxSounds;
#line 234
		Sounds = NEW char *[maxSounds];
	}

	if (tokenizer.CheckToken("NumSounds"))
		NumSounds = tokenizer.GetInt();
	else
		NumSounds = 0;

	for (int i = 0; i < MaxSounds; i++) {
		formatf(name, sizeof(name), "Sound%d", i + 1);
		if (tokenizer.CheckToken(name)) {
			tokenizer.GetToken(name, sizeof(name));
			if (name[0])
#line 260
				Sounds[i] = StringDuplicate(name, __FILE__, __LINE__);
			else
				Sounds[i] = 0;
		} else {
			name[0] = 0;
			Sounds[i] = 0;
		}
	}
}

// 0x0052DA30
mcSoundPicker::mcSoundPicker()
{
	LastPick = 0;
	PickMethod = PickRandom;
}

// 0x0052D650
mcSoundPicker::~mcSoundPicker()
{
}

// 0x0052D660
int mcSoundPicker::PickIndex()
{
	if (PickMethod == PickInOrder) {
		if (++LastPick >= NumSounds)
			LastPick = 0;
		return LastPick;
	}

	if (NumSounds <= 1)
		return 0;
	if (NumSounds == 2)
		return LocalRandom.irand() & 1;

	int pick;
	do {
		pick = LocalRandom.irand() % NumSounds;
	} while (pick == LastPick);
	LastPick = pick;
	return pick;
}

// 0x0052DA70
void mcSoundPicker::PickSound(const char *&name)
{
	if (NumSounds)
		name = Sounds[PickIndex()];
	else
		name = 0;
}

// 0x0052D6F0
void mcSoundPicker::Load(datBaseTokenizer &tokenizer)
{
	mcSoundList::Load(tokenizer);
	if (tokenizer.CheckToken("PickMethod"))
		PickMethod = tokenizer.GetInt();
	else
		PickMethod = PickRandom;
}

// 0x0052DAA0
mcSoundFx::mcSoundFx()
{
	Volume = 1.0f;
	Frequency = 1.0f;
#line 422
	Control = NEW sndControl;
}

// 0x0052D730
mcSoundFx::~mcSoundFx()
{
	delete Control;
}

// 0x0052D750
void mcSoundFx::Play(sndVolumeGroup *group)
{
	if (Control && Control->IsPlaying())
		Control->Stop();
	Start(group);
}

// 0x0052DB10
void mcSoundFx::Start(sndVolumeGroup *group)
{
	const char *name;
	PickSound(name);
	if (Control) {
		if (name) {
			Control->SetGroup(group);
			Control->SetSound(name);
			Control->SetFrequency(Frequency);
			Control->SetVolume(Volume);
		}
		Control->Play();
	}
}

// 0x0052D780
bool mcSoundFx::IsPlaying()
{
	if (Control && Control->IsPlaying())
		return true;
	return false;
}

// 0x0052D7A0
void mcSoundFx::SetVolume(float volume)
{
	if (Control)
		Control->SetVolume(volume);
	Volume = volume;
}

// 0x0052D7D0
void mcSoundFx::SetFrequency(float frequency)
{
	if (Control)
		Control->SetFrequency(frequency);
	Frequency = frequency;
}

// 0x0052D800
void mcSoundFx::Load(datBaseTokenizer &tokenizer)
{
	mcSoundPicker::Load(tokenizer);
	if (tokenizer.CheckToken("Volume"))
		Volume = tokenizer.GetFloat();
	else
		Volume = 1.0f;
	if (tokenizer.CheckToken("Frequency"))
		Frequency = tokenizer.GetFloat();
	else
		Frequency = 1.0f;
}

// 0x0052DB70
mcSoundFx3D::mcSoundFx3D()
{
	RadiusInner = 10.0f;
	RadiusOuter = 40.0f;
	delete Control;
#line 545
	Control = NEW snd3DControl;
}

// 0x0052D860
mcSoundFx3D::~mcSoundFx3D()
{
}

// 0x0052D870
void mcSoundFx3D::PlayAt(const Vector3 &position, sndVolumeGroup *group)
{
	if (Control && Control->IsPlaying())
		Control->Stop();
	StartAt(position, group);
}

// 0x0052DBF0
void mcSoundFx3D::StartAt(const Vector3 &position, sndVolumeGroup *group)
{
	snd3DControl *control = (snd3DControl *)Control;
	const char *name;
	PickSound(name);
	if (control) {
		if (name) {
			control->SetGroup(group);
			control->SetRadius(RadiusInner, RadiusOuter);
			control->SetSound(name);
			control->SetFrequency(Frequency);
			control->SetVolume(Volume);
		}
		SetPosition(position);
		control->Play();
	}
}

// 0x0052D8A0
void mcSoundFx3D::SetPosition(const Vector3 &position)
{
	if (Control)
		((snd3DControl *)Control)->SetPosition(position);
}

// 0x0052D8D0
snd3DControl *mcSoundFx3D::GetControl()
{
	return (snd3DControl *)Control;
}

// 0x0052D8E0
void mcSoundFx3D::Load(datBaseTokenizer &tokenizer)
{
	mcSoundFx::Load(tokenizer);
	if (tokenizer.CheckToken("RadiusInner"))
		RadiusInner = tokenizer.GetFloat();
	else
		RadiusInner = 10.0f;
	if (tokenizer.CheckToken("RadiusOuter"))
		RadiusOuter = tokenizer.GetFloat();
	else
		RadiusOuter = 40.0f;
}
