#include "mcaudio/sirensound.h"
#include "mcaudio/mcaudiomgr.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "snd_control/bank.h"
#include "snd_control/control3d.h"
#include "vector/mathutil.h"

#include <string.h>


mcSirenData mcSirenSound::Cities[MaxCities] = {
	{ "sirensla", 1, "sirens:siren_long", "sirens:siren_rapid", "sirens:siren_hilow" },
	{ "p_sirens", 3, "sirens:p_siren_0" },
	{ "t_sirens", 1, "sirens:siren_long", "sirens:siren_rapid", "sirens:siren_hilow" }
};

unsigned int mcSirenSound::Count;

// 0x0052C5C0
mcSirenSound::mcSirenSound(int city)
{
	LongVolume = 1.0f;
	RapidVolume = 1.0f;
	HiLowVolume = 1.0f;
	Frequency = 1.0f;
	ReverbClosest = 0.2f;
	ReverbFurthest = 0.8f;
	Control = 0;
	ModeTime = 0.0f;
	On = false;
	Broken = false;
	LongName[0] = 0;

	if (city < MaxCities)
		Data = &Cities[city];
	else
		Data = &Cities[0];
	if (Data->Bank)
		BANKMGR->Load(Data->Bank, sndBank::Samples, false, false);

	if (Data->NumVariants)
		Variant = Count % Data->NumVariants;
	else
		Variant = 0;
	Count++;
}

// 0x0052C180
mcSirenSound::~mcSirenSound()
{
	if (Data->Bank)
		BANKMGR->Unload(Data->Bank);
	delete Control;
}

// 0x0052C220
void mcSirenSound::Init(sndVolumeGroup *group)
{
	if (Data->LongSound) {
		if (Data->NumVariants > 1)
			formatf(LongName, sizeof(LongName), "%s%d", Data->LongSound, Variant + 1);
		else
			strcpy(LongName, Data->LongSound);
	}
#line 96
	Control = NEW snd3DControl(LongName);
	Control->SetFlags(snd3DControl::Doppler);
	Control->SetVolume(LongVolume);
	Control->SetRadius(30.0f, 250.0f);
	Control->SetGroup(group);
	ModeTime = 0.0f;
	Mode = Long;
}

// 0x0052C2D0
void mcSirenSound::Reset()
{
	On = false;
	Broken = false;
	Frequency = LocalRandom.frand(0.9f, 1.1f);
	Mode = Rapid;
	ModeTime = 0.0f;
	if (Control)
		Control->Stop();
}

// 0x0052C1C0
void mcSirenSound::SetPosition(const Vector3 &position)
{
	if (Control)
		Control->SetPosition(position);
}

// 0x0052C1F0
void mcSirenSound::SetDoppler(bool on)
{
	if (Control) {
		if (on)
			Control->SetFlags(snd3DControl::Doppler);
		else
			Control->ClearFlags(snd3DControl::Doppler);
	}
}

// 0x0052C330
void mcSirenSound::Update()
{
	if (!Control)
		return;

	if (On) {
		float volume = LongVolume;
		if (Broken) {
			if (Frequency > 0.125f)
				Frequency -= datTimeManager::GetSeconds() * Frequency;
			else
				volume = 0.0f;
		} else if (Frequency < 0.9f) {
			Frequency = LocalRandom.frand(0.9f, 1.1f);
		}

		if (Data->RapidSound && ModeTime == 0.0f) {
			if (Mode)
				Mode = Long;
			else
				Mode = (LocalRandom.irand() & 1) + 1;
			Control->Stop();
			switch (Mode) {
			case Long:
				Control->SetSound(LongName);
				volume = LongVolume;
				ModeTime = LocalRandom.frand(6.0f, 15.0f);
				break;
			case Rapid:
				Control->SetSound(Data->RapidSound);
				volume = RapidVolume;
				ModeTime = LocalRandom.frand(2.0f, 6.0f);
				break;
			case HiLow:
				Control->SetSound(Data->HiLowSound);
				volume = HiLowVolume;
				ModeTime = 2.0f;
				break;
			}
			ModeTime += LocalRandom.frand();
			Control->SetVolume(volume);
			Control->SetFrequency(Frequency);
		} else if (ModeTime > 0.0f) {
			ModeTime -= datTimeManager::GetSeconds();
			if (ModeTime <= 0.0f)
				ModeTime = 0.0f;
		}

		if (!Control->IsIdle()) {
			float closeness = Control->GetDistanceVolume();
			float reverb = Lerp(closeness, ReverbFurthest, ReverbClosest);
			if (reverb > 1.0f)
				reverb = 1.0f;
			AUDIOMGR->SetReverb(closeness, reverb, 4, -1, -1);
			Control->SetVolume(volume);
			Control->SetFrequency(Frequency);
		} else {
			Control->SetVolume(volume);
			Control->Play();
		}
	} else if (!Control->IsIdle()) {
		Control->Stop();
	}
}

// 0x0052C580
void mcSirenSound::FileIO(datParser &parser)
{
	parser.AddValue("ReverbClosest", &ReverbClosest);
	parser.AddValue("ReverbFurthest", &ReverbFurthest);
}
