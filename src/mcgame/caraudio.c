// The file name is in the exe, and #line gives an allocation its original line number. The names of the functions are ours.
#include "mcgame/caraudio.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcaudio/sirensound.h"
#include "mcaudio/surfacesound.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/carsim.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"
#include "ph/collider.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "ph/material.h"
#include "snd_control/bank.h"
#include "snd_control/control3d.h"
#include "vector/mathutil.h"
#include "vehicle/engine.h"
#include "vehicle/splash.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"

#include <math.h>
#include <string.h>


void operator delete[](void *block);

// Engine

// 0x004D4AB0
mcEngineSound::mcEngineSound()
{
	NumRanges = 0;
	Ranges = 0;
	Levels = 0;
	Controls = 0;
	OwnsRanges = false;
	Frequency = 1.0f;
	RPM = 0.0f;
	Volume = 1.0f;
	MinRPMRec = 1000.0f;
	MaxRPMRec = 5500.0f;
}

// 0x004D4AF0
mcEngineSound::~mcEngineSound()
{
	for (int i = 0; i < NumRanges; i++)
		delete Controls[i];
	if (OwnsRanges)
		delete Ranges;
	delete Levels;
	delete Controls;
}

// 0x004D4B50
void mcEngineSound::Init(sndVolumeGroup *group)
{
	for (int i = 0; i < MaxRanges; i++) {
		if (!Ranges[i].Sample[0])
			break;
		NumRanges++;
	}
	if (NumRanges) {
#line 87
		Controls = NEW snd3DControl *[NumRanges];
		for (int i = 0; i < NumRanges; i++) {
			snd3DControl *&control = Controls[i];
#line 92
			control = NEW snd3DControl(Ranges[i].Sample);
			control->SetGroup(group);
			control->SetFlags(snd3DControl::Doppler | snd3DControl::DopplerStrong);
			control->SetRadius(15.0f, 60.0f);
			control->SetVolume(0.0f);
		}
	}
}

// 0x004D4C20
void mcEngineSound::Stop()
{
	for (int i = 0; i < NumRanges; i++)
		Controls[i]->Stop();
}

// 0x004D4C50
void mcEngineSound::InitDefaults()
{
	OwnsRanges = true;
#line 111
	Ranges = NEW Range[MaxRanges];
	Levels = NEW Level[MaxRanges];
	for (int i = 0; i < MaxRanges; i++) {
		Ranges[i].Set(i * 3000.0f, i * 3000.0f + 2000.0f, i * 3000.0f + 1000.0f);
		Levels[i].Set(1.0f, 0.0f);
	}
}

// 0x004D4D70
void mcEngineSound::Share(const mcEngineSound &other)
{
	if (OwnsRanges)
		delete Ranges;
	Ranges = other.Ranges;
	OwnsRanges = false;
	NumRanges = 0;
	Volume = other.Volume;
	MinRPMRec = other.MinRPMRec;
	MaxRPMRec = other.MaxRPMRec;
}

// 0x004D4DC0
void mcEngineSound::SetRPM(float rpm)
{
	RPM = (MaxRPMRec - MinRPMRec) * rpm + MinRPMRec;
}

// 0x004D4DE0
void mcEngineSound::SetPosition(const Vector3 &position)
{
	Position = position;
}

// 0x004D4E00
void mcEngineSound::UpdateLevels()
{
	float overlap = 0.0f;
	for (int i = 0; i < NumRanges; i++) {
		Range &range = Ranges[i];
		Level &level = Levels[i];
		float next = 100000.0f;
		if (i < NumRanges - 1)
			next = Ranges[i + 1].MinRPM;
		if ((RPM >= range.MinRPM || i == 0) && RPM < range.MaxRPM) {
			if (i == 0 && RPM < range.MinRPM)
				RPM = range.MinRPM;
			if (RPM > next) {
				overlap = (range.MaxRPM - RPM) * Volume / (range.MaxRPM - next);
				level.Volume = overlap;
			} else if (overlap != 0.0f) {
				level.Volume = Volume - overlap;
				overlap = 0.0f;
			} else {
				level.Volume = Volume;
			}
			level.Frequency = RPM / range.MidRPM;
			level.Frequency *= Frequency;
		} else {
			level.Volume = 0.0f;
		}
	}
}

// 0x004D4F10
void mcEngineSound::FileIO(datParser &parser)
{
	parser.AddValue("MinRPMRec", &MinRPMRec);
	parser.AddValue("MaxRPMRec", &MaxRPMRec);
	for (int i = 0; i < MaxRanges; i++) {
		char name[10];
		formatf(name, sizeof(name), "Range%d", i);
		datParser *range = parser.AddParser(name);
		range->AddString("Sample", Ranges[i].Sample, sizeof(Ranges[i].Sample));
		range->AddValue("MinRPM", &Ranges[i].MinRPM);
		range->AddValue("MidRPM", &Ranges[i].MidRPM);
		range->AddValue("MaxRPM", &Ranges[i].MaxRPM);
	}
}

// Wheels

// 0x004D5000
mcWheelSound::mcWheelSound()
{
	SkidStartPitch = 1.4f;
	SkidEndPitch = 1.0f;
	MasterVolume = 1.0f;
	DriveControl = 0;
	OneShotControl = 0;
	SkidControl = 0;
	SoftSuspension = 0;
	HardSuspension = 0;
}

// 0x004D5040
mcWheelSound::~mcWheelSound()
{
	delete SkidControl;
	delete DriveControl;
	delete OneShotControl;
	delete SoftSuspension;
	delete HardSuspension;
}

// 0x004D50B0
void mcWheelSound::InitDefaults(int wheelCount)
{
	Sample[0] = 0;
	SquealVolume = 1.0f;
	SquealFrequency = 0.0f;
	SquealEnvelope[0] = 0.8f;
	SquealEnvelope[1] = 0.5f;
	SquealEnvelope[2] = 0.5f;
	SquealEnvelope[3] = 1.0f;
	SquealFrequencyMultiplier = 2.0f;
	WheelCount = wheelCount;
	Speed = 0.0f;
	Burnout = 0.0f;
	InWater = false;
	TwoWheelTime = 0.0f;
	SkidVolume = 1.0f;
	DriveVolume = 1.0f;
	DriveFrequency = 1.0f;
	SurfStartVol = 0.0f;
	SurfEndVol = 0.65f;
	SurfStartPitch = 1.0f;
	SurfEndPitch = 1.0f;
	SurfFreqMultiplier = 1.0f;
	SurfVolMultiplier = 0.05f;
	for (int i = 0; i < MaxWheels; i++) {
		Wheels[i].Surface = -1;
		Wheels[i].OnGround = 0;
		Wheels[i].Slip = 0.0f;
		Wheels[i].SlideSpeed = 0.0f;
		Wheels[i].Suspension = 0.0f;
		Wheels[i].Place = 0;
	}
	InTunnel = false;
	Muffled = false;
}

// 0x004D5170
void mcWheelSound::Init(sndVolumeGroup *group)
{
#line 355
	SkidControl = NEW snd3DControl(Sample);
	SkidControl->SetFlags(snd3DControl::Doppler);
	SkidControl->SetGroup(group);
#line 359
	DriveControl = NEW snd3DControl;
	DriveControl->SetFlags(snd3DControl::Doppler);
	DriveControl->SetGroup(group);
#line 363
	OneShotControl = NEW snd3DControl;
	OneShotControl->SetGroup(group);
	Surface = 0;
	SkidVolume = MasterVolume;
#line 368
	SoftSuspension = NEW mcSoundFx3D;
	SoftSuspension->Init(5, 0);
	HardSuspension = NEW mcSoundFx3D;
	HardSuspension->Init(5, 0);
	for (int i = 0; i < 5; i++) {
		char name[32];
		formatf(name, sizeof(name), "suspension:soft_0%d", i + 1);
		SoftSuspension->AddSound(name);
		formatf(name, sizeof(name), "suspension:hard_0%d", i + 1);
		HardSuspension->AddSound(name);
	}
}

// 0x004D5310
void mcWheelSound::Reset()
{
	Burnout = 0.0f;
	InWater = false;
	TwoWheelTime = 0.0f;
	HasDriveSample = false;
	InTunnel = false;
	Muffled = false;
	if (SkidControl)
		SkidControl->Stop();
	if (DriveControl)
		DriveControl->Stop();
	if (OneShotControl)
		OneShotControl->Stop();
	SkidStartPitch = 1.4f;
	SkidEndPitch = 1.0f;
}

// From the envelope.
inline float mcWheelSound::GetSquealVolume(float slip) const
{
	if (slip == 0.0f)
		return 0.0f;
	int i = (int)(slip * 3.0f);
	if (i >= 3)
		return SquealEnvelope[3];
	return (SquealEnvelope[i + 1] - SquealEnvelope[i]) * (slip * 4.0f - i) + SquealEnvelope[i];
}

// 0x004D5380
void mcWheelSound::Update(const Vector3 &position, const Vector3 &velocity, sndVolumeGroup *group)
{
	float slip = 0.0f;
	float slideSpeed = 0.0f;
	float suspension = 0.0f;
	int numOnGround = 0;
	int surface = -1;
	int place = -1;
	for (int i = 0; i < WheelCount; i++) {
		if (Wheels[i].Slip > 0.25f)
			slip += Wheels[i].Slip - 0.25f;
		if (Wheels[i].SlideSpeed > slideSpeed)
			slideSpeed = Wheels[i].SlideSpeed;
		if (Wheels[i].Place > place)
			place = Wheels[i].Place;
		if (Wheels[i].OnGround) {
			if (Wheels[i].Surface > surface)
				surface = Wheels[i].Surface;
			suspension += Wheels[i].Suspension;
			numOnGround++;
		}
	}
	slip = slip / WheelCount * 1.33f;

	if (numOnGround == 2 && WheelCount == 4) {
		TwoWheelTime += datTimeManager::GetSeconds() * 4.0f;
		if (TwoWheelTime > 2.0f)
			TwoWheelTime = 2.0f;
	} else if (TwoWheelTime > 0.0f) {
		TwoWheelTime -= datTimeManager::GetSeconds() * 4.0f;
	}

	float burnout = Burnout;
	if (burnout > 0.5f)
		burnout -= 0.375f;
	else
		burnout *= 0.25f;
	if (slip < burnout)
		slip = burnout;

	SquealVolume = GetSquealVolume(slip);
	if (SquealVolume > 1.0f)
		SquealVolume = 1.0f;

	SquealFrequency = Lerp(Clamp(slip * SquealFrequencyMultiplier, 0.0f, 1.0f), SkidStartPitch, SkidEndPitch);
	if (TwoWheelTime > 0.0f) {
		float t = TwoWheelTime > 1.0f ? 2.0f - TwoWheelTime : TwoWheelTime;
		SquealFrequency = Lerp(t, SquealFrequency, 1.7f);
		SquealVolume = Lerp(t, SquealVolume, 0.5f);
	} else if (Speed < 17.8816f) {
		SquealFrequency += 0.5f - Speed * (0.5f / 17.8816f);
	}

	if (InWater)
		surface = 6;
	if (surface >= 0) {
		DriveVolume = Speed * SurfVolMultiplier;
		if (DriveVolume > 1.0f)
			DriveVolume = SurfEndVol;
		else
			DriveVolume *= SurfEndVol;
	} else {
		DriveVolume = 0.0f;
	}

	if (suspension > 12.0f) {
		if (suspension > 30.0f) {
			if (!HardSuspension->IsPlaying())
				HardSuspension->StartAt(position, group);
		} else {
			if (!SoftSuspension->IsPlaying())
				SoftSuspension->StartAt(position, group);
		}
	}

	bool inTunnel = InTunnel;
	if (place > -1) {
		if (place > 0 && place != 2) {
			inTunnel = true;
			Muffled = place == 1;
		} else {
			inTunnel = false;
			Muffled = false;
		}
	}

	if (surface != Surface || inTunnel != InTunnel) {
		InTunnel = inTunnel;
		Surface = surface;
		SkidVolume = MasterVolume;
		const char *skidSample = Sample;
		const char *driveSample = 0;
		mcSurfaceSoundListEntry *entry = mcSurfaceSoundList::Instance->Get(surface);
		if (entry) {
			const char *name = entry->GetDriveSample();
			if (name && name[0]) {
				HasDriveSample = true;
				driveSample = name;
			} else {
				HasDriveSample = false;
				DriveVolume = 0.0f;
			}
			name = entry->GetSkidSample();
			if (name) {
				SkidVolume = entry->GetSkidVolume();
				skidSample = name;
			}
			name = entry->GetOneShotSample();
			if (name) {
				float volume = 0.2f - (velocity.y + 2.0f) * 0.1f;
				if (volume > 1.0f)
					volume = 1.0f;
				else if (volume < 0.25f)
					volume = 0.25f;
				OneShotControl->SetVolume(volume);
				OneShotControl->SetSound(name);
				OneShotControl->SetPosition(position);
				OneShotControl->Play();
			}
		} else {
			HasDriveSample = false;
			DriveVolume = 0.0f;
		}
		if (CurrentRace.Weather == mcRaceConfig::WEATHER_RAIN && !InTunnel) {
			driveSample = "surfaces:wet_drive";
			skidSample = "surfaces:wet_skid";
		}
		DriveControl->Stop();
		if (driveSample)
			DriveControl->SetSound(driveSample);
		SkidControl->Stop();
		SkidControl->SetSound(skidSample);
	}

	if (DriveVolume != 0.0f && HasDriveSample) {
		DriveControl->SetVolume(DriveVolume);
		DriveControl->SetPosition(position);
		DriveControl->SetFrequency(DriveFrequency);
		if (DriveControl->IsIdle())
			DriveControl->Play();
	} else if (!DriveControl->IsIdle()) {
		DriveControl->Stop();
	}
	if (SquealVolume != 0.0f) {
		SkidControl->SetVolume(SkidVolume * SquealVolume);
		SkidControl->SetPosition(position);
		SkidControl->SetFrequency(SquealFrequency);
		if (SkidControl->IsIdle())
			SkidControl->Play();
	} else if (!SkidControl->IsIdle()) {
		SkidControl->Stop();
	}
}

// 0x004D59C0
int mcWheelSound::GetNumOnGround()
{
	int count = 0;
	for (int i = 0; i < MaxWheels; i++) {
		if (Wheels[i].OnGround)
			count++;
	}
	return count;
}

// 0x004D59F0
void mcWheelSound::SetWheel(int wheel, float slip, float speed, float slipSpeed, const lvlMaterial *material, int onGround, float suspension)
{
	Wheels[wheel].Slip = slip;
	if (speed > slipSpeed)
		Wheels[wheel].SlideSpeed = speed - slipSpeed;
	else
		Wheels[wheel].SlideSpeed = 0.0f;
	Wheels[wheel].Surface = material ? material->Sound : -1;
	Wheels[wheel].Place = material ? material->SndFx : 0;
	Wheels[wheel].OnGround = onGround;
	Wheels[wheel].Suspension = suspension;
}

// 0x004D5A80
void mcWheelSound::SetVelocity(const Vector3 &velocity)
{
	Speed = velocity.Mag();
}

// 0x004D5AB0
void mcWheelSound::SetBurnout(float burnout)
{
	Burnout = burnout;
}

// 0x004D5AC0
void mcWheelSound::SetInWater(bool inWater)
{
	InWater = inWater;
}

// The three pitches all go to the same member, as in the exe.
// 0x004D5AD0
void mcWheelSound::FileIO(datParser &parser)
{
	parser.AddString("Sample", Sample, sizeof(Sample));
	parser.AddValue("MasterVolume", &MasterVolume);
	parser.AddValue("SkidStartPitch", &SquealFrequencyMultiplier);
	parser.AddValue("SkidEndPitch", &SquealFrequencyMultiplier);
	parser.AddValue("SquealFrequencyMultiplier", &SquealFrequencyMultiplier);
	parser.AddValue("SquealEnvelope0", &SquealEnvelope[0]);
	parser.AddValue("SquealEnvelope1", &SquealEnvelope[1]);
	parser.AddValue("SquealEnvelope2", &SquealEnvelope[2]);
	parser.AddValue("SquealEnvelope3", &SquealEnvelope[3]);
	parser.AddValue("SurfStartVol", &SurfStartVol);
	parser.AddValue("SurfEndVol", &SurfEndVol);
	parser.AddValue("SurfStartPitch", &SurfStartPitch);
	parser.AddValue("SurfEndPitch", &SurfEndPitch);
	parser.AddValue("SurfVolMultiplier", &SurfVolMultiplier);
	parser.AddValue("SurfFreqMultiplier", &SurfFreqMultiplier);
}

// Horn


// 0x004D5FE0
void mcGearShiftSound::SetGear(int gear)
{
	int last = Gear;
	Gear = gear;
	if (gear != last && gear >= vehTransmission::GEAR_FIRST) {
		Up = last < Gear;
		Shifted = true;
	}
}

// 0x004D6B70
mcHornSound::mcHornSound()
{
	InitDefaults();
}

// 0x004D5C30
mcHornSound::~mcHornSound()
{
	delete Control;
}

// 0x004D5C50
void mcHornSound::InitDefaults()
{
	Control = 0;
	Sample[0] = 0;
	Volume = 1.0f;
	On = false;
}

// 0x004D5C70
void mcHornSound::Init(sndVolumeGroup *group)
{
#line 805
	Control = NEW snd3DControl(Sample);
	Control->SetVolume(Volume);
	Control->SetGroup(group);
}

// 0x004D5CC0
void mcHornSound::Reset()
{
	Control->Stop();
}

// 0x004D5D50
void mcHornSound::SetPosition(const Vector3 &position)
{
	if (Control)
		Control->SetPosition(position);
}

// 0x004D5CD0
void mcHornSound::Update()
{
	if (On) {
		if (Control->IsIdle())
			Control->Play();
	} else {
		if (!Control->IsIdle())
			Control->Stop();
	}
}

// 0x004D5CF0
void mcHornSound::FileIO(datParser &parser)
{
	parser.AddString("Sample", Sample, sizeof(Sample));
	parser.AddValue("Volume", &Volume);
}

// Fire

// 0x004D6BA0
mcFireSound::mcFireSound()
{
	InitDefaults();
}

// 0x004D5D30
mcFireSound::~mcFireSound()
{
	delete Control;
}

// 0x004D5D50
void mcFireSound::SetPosition(const Vector3 &position)
{
	if (Control)
		Control->SetPosition(position);
}

// 0x004D5D80
void mcFireSound::InitDefaults()
{
	Control = 0;
	MinVolume = 0.1f;
	MaxVolume = 0.5f;
	MinFrequency = 1.5f;
	MaxFrequency = 1.0f;
	Time = 0.0f;
	On = false;
}

// 0x004D5DB0
void mcFireSound::Init(sndVolumeGroup *group)
{
#line 888
	Control = NEW snd3DControl("HUD:car_fire");
	Control->SetVolume(MinVolume);
	Control->SetGroup(group);
}

// 0x004D5E00
void mcFireSound::Reset()
{
	Time = 0.0f;
	On = false;
	if (Control)
		Control->Stop();
}

// 0x004D5E20
void mcFireSound::Update()
{
	if (On) {
		Time += datTimeManager::GetActualSeconds() * 0.25f;
		if (Time > 1.0f)
			Time = 1.0f;
		Control->SetVolume(Lerp(Time, MinVolume, MaxVolume));
		Control->SetFrequency(Lerp(Time, MinFrequency, MaxFrequency));
		if (Control->IsIdle())
			Control->Play();
	} else {
		Time = 0.0f;
		if (!Control->IsIdle())
			Control->Stop();
	}
}

// Gear shift

// 0x004D5EB0
mcGearShiftSound::mcGearShiftSound()
{
	Control = 0;
	UpSample[0] = 0;
	DownSample[0] = 0;
	EngineVolume2 = 1.0f;
	EngineVolume1 = 1.0f;
	Volume = 1.0f;
	Shifted = false;
	MinRPM = 1000.0f;
	MaxRPM = 5500.0f;
	UpShiftRPM = 4000.0f;
	DownShiftRPM = 3000.0f;
	RPM = 1000.0f;
	Gear = 0;
}

// 0x004D5F00
mcGearShiftSound::~mcGearShiftSound()
{
	delete Control;
}

// 0x004D5F20
void mcGearShiftSound::SetPosition(const Vector3 &position)
{
	if (Control)
		Control->SetPosition(position);
}

// 0x004D5F50
void mcGearShiftSound::Init(sndVolumeGroup *group)
{
#line 984
	Control = NEW snd3DControl;
	Control->SetGroup(group);
	Control->SetFlags(snd3DControl::Doppler);
	Shifted = false;
	EngineVolume1 = 0.0f;
	EngineVolume2 = 0.0f;
}

// 0x004D5FB0
void mcGearShiftSound::Reset()
{
	Control->Stop();
}

// 0x004D5FC0
void mcGearShiftSound::SetRPM(float rpm)
{
	RPM = (MaxRPM - MinRPM) * rpm + MinRPM;
}

// 0x004D6010
void mcGearShiftSound::Update()
{
	if (Control && Shifted) {
		const char *name;
		float volume;
		float rpm;
		if (Up) {
			name = UpSample;
			rpm = UpShiftRPM;
			volume = EngineVolume2;
		} else {
			name = DownSample;
			rpm = DownShiftRPM;
			if (EngineVolume1 > EngineVolume2)
				volume = EngineVolume1;
			else
				volume = EngineVolume2;
		}
		if (name && name[0]) {
			Control->SetSound(name);
			Control->SetFrequency(RPM / rpm);
			Control->SetVolume(volume * Volume);
			Control->Play();
		}
		Shifted = false;
	}
}

// 0x004D60A0
void mcGearShiftSound::FileIO(datParser &parser)
{
	parser.AddString("UpSample", UpSample, sizeof(UpSample));
	parser.AddString("DownSample", DownSample, sizeof(DownSample));
	parser.AddValue("Volume", &Volume);
	parser.AddValue("UpShiftRPM", &UpShiftRPM);
	parser.AddValue("DownShiftRPM", &DownShiftRPM);
	parser.AddValue("MinRPM", &MinRPM);
	parser.AddValue("MaxRPM", &MaxRPM);
}

// Wind

// 0x004D6160
mcWindSound::mcWindSound()
{
	Control = 0;
	Speed = 0.0f;
	Sample[0] = 0;
	MinSpeed = 8.0f;
	MaxSpeed = 55.0f;
	MaxSpeedVolume = 1.0f;
}

// 0x004D6190
mcWindSound::~mcWindSound()
{
	delete Control;
}

// 0x004D61B0
void mcWindSound::SetPosition(const Vector3 &position)
{
	if (Control)
		Control->SetPosition(position);
}

// 0x004D61E0
bool mcWindSound::Init(sndVolumeGroup *group)
{
	if (Sample[0]) {
#line 1111
		Control = NEW snd3DControl(Sample);
		Control->SetGroup(group);
		Speed = 0.0f;
		return true;
	}
	return false;
}

// 0x004D6240
void mcWindSound::Reset()
{
	if (Control) {
		Control->Stop();
		Speed = 0.0f;
	}
}

// 0x004D6260
void mcWindSound::Update()
{
	if (Control) {
		if (Speed > MinSpeed) {
			float volume = (Speed - MinSpeed) / (MaxSpeed - MinSpeed);
			if (volume > 1.0f)
				volume = 1.0f;
			Control->SetVolume(volume * MaxSpeedVolume);
			if (Control->IsIdle())
				Control->Play();
		} else {
			if (!Control->IsIdle())
				Control->Stop();
		}
	}
}

// 0x004D62D0
void mcWindSound::FileIO(datParser &parser)
{
	parser.AddString("Sample", Sample, sizeof(Sample));
	parser.AddValue("MinSpeed", &MinSpeed);
	parser.AddValue("MaxSpeed", &MaxSpeed);
	parser.AddValue("MaxSpeedVolume", &MaxSpeedVolume);
}

// Power-ups

// 0x004D6340
mcCarPowerupSound::mcCarPowerupSound()
{
	TimeLeft[0] = 0.0f;
	Second[0] = false;
	Duration[0] = 0.5f;
	StartFrequency[0] = 1.0f;
	EndFrequency[0] = 0.2f;
	EndFrequency2[0] = 4.0f;
	TimeLeft[1] = 0.0f;
	Second[1] = false;
	Duration[1] = 0.5f;
	StartFrequency[1] = 1.0f;
	EndFrequency[1] = 0.2f;
	EndFrequency2[1] = 4.0f;
	TimeLeft[2] = 0.0f;
	Second[2] = false;
	Duration[2] = 0.5f;
	StartFrequency[2] = 0.5f;
	EndFrequency[2] = 4.0f;
	EndFrequency2[2] = 4.0f;
	Controls = 0;
}

// 0x004D63A0
mcCarPowerupSound::~mcCarPowerupSound()
{
	delete[] Controls;
}

// 0x004D6C30
void mcCarPowerupSound::Init(sndVolumeGroup *group)
{
#line 1223
	Controls = NEW snd3DControl[NumSounds];
	Controls[0].SetSound("HUD:powerup_sparks");
	Controls[0].SetGroup(group);
	Controls[1].SetSound("HUD:powerup_activation");
	Controls[1].SetGroup(group);
	Controls[2].SetSound("HUD:powerup_sparks");
	Controls[2].SetGroup(group);
	Reset();
}

// 0x004D63E0
void mcCarPowerupSound::SetPosition(const Vector3 &position)
{
	Controls[0].SetPosition(position);
	Controls[1].SetPosition(position);
	Controls[2].SetPosition(position);
}

// 0x004D6450
void mcCarPowerupSound::Reset()
{
	for (int i = 0; i < NumSounds; i++) {
		Controls[i].Stop();
		TimeLeft[i] = 0.0f;
		Second[i] = false;
	}
}

// 0x004D6490
void mcCarPowerupSound::FUN_004d6490(bool aimed)
{
	Second[0] = aimed;
	if (!aimed)
		TimeLeft[0] = Duration[0];
}

// 0x004D64B0
void mcCarPowerupSound::FUN_004d64b0(int, float on)
{
	if (on != 0.0f) {
		TimeLeft[2] = Duration[2];
		Second[2] = false;
	} else {
		TimeLeft[1] = Duration[1];
		Second[1] = false;
	}
}

// 0x004D64E0
void mcCarPowerupSound::Update()
{
	for (int i = 0; i < NumSounds; i++) {
		if (TimeLeft[i] > 0.0f) {
			TimeLeft[i] -= datTimeManager::GetSeconds();
			if (TimeLeft[i] <= 0.0f) {
				Controls[i].Stop();
			} else {
				if (Controls[i].IsIdle())
					Controls[i].Play();
				float volume = 1.0f;
				if (TimeLeft[i] < Duration[i])
					volume = TimeLeft[i] / Duration[i];
				if (volume > 0.0f) {
					Controls[i].SetVolume(volume);
					if (Second[i])
						Controls[i].SetFrequency(Lerp(volume, EndFrequency2[i], StartFrequency[i]));
					else
						Controls[i].SetFrequency(Lerp(volume, EndFrequency[i], StartFrequency[i]));
				}
			}
		}
	}
}

// Car

// 0x004D6D50
mcCarAudio::mcCarAudio(bool simple) : ImpactSound(simple)
{
	Car = 0;
	Group = 0;
	Volume = 1.0f;
	VolumeDrop = 1.0f;
	RPM = 0.0f;
	Stress = 0.0f;
	BackfireHeat = 0.0f;
	BackfireDelay = 0.0f;
	Boost = -1;
	Pickup = -1;
	Wind = 0;
	BackfireSound = 0;
	BoostSound = 0;
	PickupSound = 0;
	Siren = 0;
	Fire = 0;
	Unknown080 = 0;
	Unknown084 = 0.0f;
	PowerupSound = 0;
	BankName[0] = 0;
	Bank = 0;
	BankLoaded = false;
	GunSounds = 0;
	GunFires = false;
	Simple = simple;
}

// 0x004D6E50
mcCarAudio::~mcCarAudio()
{
	Reset();
	delete Wind;
	delete BoostSound;
	delete PickupSound;
	delete BackfireSound;
	delete Fire;
	delete Siren;
	delete Unknown080;
	delete PowerupSound;
	delete[] GunSounds;
	if (Bank) {
		Bank->RemoveUser();
		BANKMGR->Unload(BankName);
	}
}

// 0x004D65B0
void mcCarAudio::FUN_004d65b0()
{
	if (Bank)
		BankLoaded = Bank->AddUser(true);
}

// 0x004D65D0
void mcCarAudio::Reset()
{
	if (Siren)
		Siren->Reset();
	if (Fire)
		Fire->Reset();
	if (Wind)
		Wind->Reset();
	if (PowerupSound)
		PowerupSound->Reset();
	Unstressed.Stop();
	Stressed.Stop();
	MidStressed.Stop();
	WheelSound.Reset();
	ImpactSound.Reset();
	GearShift.Reset();
	Horn.Reset();
	Boost = -1;
	Pickup = -1;
	CurrentVolume = 0.8f;
	Throttle = 0.0f;
	RPM = 0.0f;
	BackfireHeat = 0.0f;
	BackfireDelay = 0.0f;
	BackfireTime = 0.0f;
	VolumeDrop = 0.0f;
	Stress = 0.0f;
	if (GunSounds) {
		GunSounds[0].Stop();
		GunSounds[1].Stop();
	}
	GunFires = false;
}

// 0x004D66C0
void mcCarAudio::Hit(float force, bool scrape, bool addFiller, bool onRoof, int other)
{
	ImpactSound.Hit(force, scrape, addFiller, onRoof);
	if (force > 5000.0f && !scrape) {
		if (!addFiller) {
			if (Player & 0x80) {
				if (other > -1 && other < CurrentRace.NumPlayers && (Player & 0x7F) == 0)
					AUDIOMGR->FUN_0052b2e0(other, Player & 0x7F);
				else if (other == -1)
					AUDIOMGR->FUN_0052b300(Player & 0x7F);
			} else {
				if (other >= CurrentRace.NumPlayers) {
					if ((other & 0x7F) == 0)
						AUDIOMGR->FUN_0052b2e0(Player, 0);
				} else if (other == -1) {
					AUDIOMGR->FUN_0052b2f0(Player);
				}
			}
		} else if (force > 20000.0f) {
			if (Player & 0x80)
				AUDIOMGR->FUN_0052b250(Player & 0x7F);
			else
				AUDIOMGR->FUN_0052b240(Player);
		}
	}
}

// 0x004D67E0
void mcCarAudio::FUN_004d67e0()
{
	if (Siren)
		Siren->SetBroken();
	if (Player & 0x80)
		AUDIOMGR->FUN_0052b2c0(Player & 0x7F);
	else
		AUDIOMGR->FUN_0052b2b0(Player);
}

// 0x004D6820
void mcCarAudio::FUN_004d6820()
{
	ImpactSound.SetExplode();
}

// 0x004D6830
void mcCarAudio::SetHorn(bool on)
{
	if (Siren && on && !Horn.On)
		Siren->SetOn(!Siren->IsOn());
	Horn.On = on;
}

// 0x004D6870
void mcCarAudio::SetSiren(bool on)
{
	if (Siren)
		Siren->SetOn(on);
}

// 0x004D6890
bool mcCarAudio::IsInTunnel()
{
	return WheelSound.InTunnel || Unknown084 > 0.0f;
}

// 0x004D68C0
void mcCarAudio::FileIO(datParser &parser)
{
	parser.AddString("Bank", BankName, sizeof(BankName));
	parser.AddValue("Volume", &Volume);
	parser.AddValue("NoStressTorque", &NoStressTorque);
	parser.AddValue("MidStressTorque", &MidStressTorque);
	parser.AddValue("RPMCurve", &RPMCurve);
	parser.AddValue("FullStressTorque", &FullStressTorque);
	parser.AddValue("VolDropTime", &VolDropTime);
	parser.AddValue("VolDropMinVol", &VolDropMinVol);
	Unstressed.FileIO(*parser.AddParser("Unstressed"));
	Stressed.FileIO(*parser.AddParser("Stressed"));
	WheelSound.FileIO(*parser.AddParser("Wheels"));
	ImpactSound.FileIO(*parser.AddParser("Impact"));
	Horn.FileIO(*parser.AddParser("Horn"));
	GearShift.FileIO(*parser.AddParser("GearShift"));
	if (Siren)
		Siren->FileIO(*parser.AddParser("Siren"));
	if (Fire)
		parser.AddParser("Fire");
	if (Wind)
		Wind->FileIO(*parser.AddParser("WindNoise"));
}

// 0x004D6AB0
void mcEngineSound::Update()
{
	UpdateLevels();
	for (int i = 0; i < NumRanges; i++) {
		Level &level = Levels[i];
		snd3DControl *&control = Controls[i];
		control->SetVolume(level.Volume);
		control->SetPosition(Position);
		if (level.Volume != 0.0f) {
			control->SetFrequency(level.Frequency);
			if (control->IsIdle())
				control->Play();
		}
	}
}

// 0x004D6F70
void mcCarAudio::Init(mcCar *car, const char *name, mcVolumeGroup *group)
{
	Car = car;
	Group = group;
	NoStressTorque = 0.0f;
	MidStressTorque = 50.0f;
	FullStressTorque = 100.0f;
	VolDropTime = 7.6f;
	VolDropMinVol = 0.5f;
	RPMCurve = 1.2f;
	Player = 0;
	Unstressed.InitDefaults();
	Stressed.InitDefaults();
	MidStressed.InitDefaults();
	WheelSound.InitDefaults(Car->GetSim()->WheelCount);
	ImpactSound.Init();
	Horn.InitDefaults();
	if (IsCopCar(mcConfig::LookupCar(name))) {
#line 1419
		Siren = NEW mcSirenSound(CurrentRace.City);
	}
	if (!Simple) {
#line 1424
		Fire = NEW mcFireSound;
		Wind = NEW mcWindSound;
	}
#line 1428
	PowerupSound = NEW mcCarPowerupSound;

	char fileName[128];
	if (!Simple) {
		strcpy(fileName, name);
		strcat(fileName, "_o");
		Load(fileName);
		Bank = BANKMGR->Load(BankName, sndBank::Samples, true, false);
		BANKMGR->Unload(BankName);
	}
	if (Simple) {
		strcpy(fileName, name);
		strcat(fileName, "_o");
		Load(fileName);
	} else {
		Load(name);
	}
	if (BankName[0])
		Bank = BANKMGR->Load(BankName, sndBank::Samples, true, false);

	// Cars of the same kind do not sound quite the same.
	int offset = Bank->GetUserCount() - 1;
	if (offset & 1)
		offset = -1 - offset;
	float frequency = 1.0f;
	if (Bank)
		frequency = offset * 0.05f + 1.0f;
	Unstressed.Frequency = frequency;
	Unstressed.Init(group);
	Stressed.Frequency = frequency;
	Stressed.Init(group);
	MidStressed.Share(Stressed);
	MidStressed.Frequency = frequency * 0.5f;
	MidStressed.Init(group);
	WheelSound.Init(group);
	Horn.Init(group);
	GearShift.Init(group);
	if (Wind)
		Wind->Init(group);
	if (Fire)
		Fire->Init(group);
	if (Siren)
		Siren->Init(group);
	if (PowerupSound)
		PowerupSound->Init(group);

	char sound[64];
	formatf(sound, sizeof(sound), "%s:backfire_01", BankName);
	if (BANKMGR->FindSound(sound)) {
#line 1500
		BackfireSound = NEW mcSoundFx3D;
		BackfireSound->Init(2, 0);
		BackfireSound->AddSound(sound);
		formatf(sound, sizeof(sound), "%s:backfire_02", BankName);
		BackfireSound->AddSound(sound);
		BackfireSound->SetFrequency(-0.5f);
	}
#line 1508
	BoostSound = NEW mcSoundFx3D;
	BoostSound->Init(2, 0);
	BoostSound->AddSound("HUD:nitro");
	BoostSound->AddSound("HUD:sst_engaged");
	BoostSound->SetVolume(1.0f);
	BoostSound->SetRadius(20.0f, 100.0f);
	if (!Simple) {
#line 1517
		PickupSound = NEW mcSoundFx3D;
		PickupSound->Init(4, 0);
		PickupSound->AddSound("HUD:powerup_aquired");
		PickupSound->AddSound("HUD:flag_pickup");
		PickupSound->AddSound("HUD:flag_delivered");
		PickupSound->AddSound("HUD:flag_lost");
		PickupSound->SetVolume(0.7f);
	}
#line 1526
	Unknown080 = NEW mcSoundFx3D;
	Unknown080->Init(1, 0);
	Unknown080->AddSound("HUD:nitro");
	Unknown080->SetFrequency(1.0f);
	Unknown080->SetVolume(1.0f);

	vehEngine *engine = Car->GetSim()->Engine;
	float idle = engine->IdleRPM;
	RPMRatio = (engine->OptRPM - idle) / (engine->MaxRPM - idle);
	CurrentVolume = 0.8f;
	Throttle = 0.0f;
#line 1538
	GunSounds = NEW snd3DControl[2];
	GunSounds[0].SetSound("HUD:cheat_gun");
	GunSounds[0].SetGroup(AUDIOMGR->HudGroup);
	GunSounds[1].SetSound("HUD:cheat_gun_tail");
	GunSounds[1].SetGroup(AUDIOMGR->HudGroup);
}

// Straight down.
inline void SetProbe(phSegment &probe, const Vector3 &position, float length)
{
	Vector3 start;
	start = position;
	Vector3 end;
	end = position;
	end.y -= length;
	probe.Set(start, end);
}

inline bool TestGround(const phSegment &probe, const phInst *ignore)
{
	phIntersection ground;
	return PHLEVEL->TestSegment(&probe, &ground, ignore, 0x11);
}

// 0x004D7550
void mcCarAudio::Update()
{
	const Vector3 &position = Car->GetPosition();
	vehEngine *engine = Car->GetSim()->Engine;
	float torque = engine->Torque;
	float rpm = engine->CurrentRPM;
	float stress = (torque - NoStressTorque) / (MidStressTorque - NoStressTorque);
	float highStress = 0.0f;
	if (stress > 1.0f)
		highStress = Clamp((torque - MidStressTorque) / (FullStressTorque - MidStressTorque), 0.0f, 1.0f);
	if (stress < 0.0f)
		stress = 0.0f;
	else if (stress > 1.0f)
		stress = 1.0f;
	stress += highStress;
	if (stress > Stress)
		Stress = stress;
	else
		Stress = (stress - Stress) * 0.15f + Stress;

	engine = Car->GetSim()->Engine;
	float idle = engine->IdleRPM * 1.05f;
	float ratio = (rpm - idle) / (engine->MaxRPM - idle);
	if (ratio < 0.0f)
		ratio = 0.0f;
	ratio = powf(ratio, RPMCurve);
	float throttle = engine->ThrottleInput;
	if (throttle > Throttle)
		Throttle = throttle;
	else
		Throttle = (throttle - Throttle) * 0.15f + Throttle;
	float average = (ratio + Throttle) * 0.5f;
	average += (ratio - average) * ratio;
	ratio = average;
	ratio *= Clamp((Car->GetSim()->Speed - 20.0f) * 0.025f, 0.0f, 1.0f) * 0.15f + 0.85f;
	float rate = ratio * (1.0f / 0.75f);
	if (rate > 1.0f)
		RPM = ratio;
	else
		RPM += (rate * 0.95f + 0.05f) * (ratio - RPM);
	Unstressed.SetRPM(RPM);
	Stressed.SetRPM(RPM);
	MidStressed.SetRPM(RPM);
	GearShift.SetRPM(RPM);

	// The engine gets quieter in the high gears.
	vehTransmission *transmission = Car->GetSim()->Transmission;
	if (!transmission->Disengaged && transmission->CurrentGear >= 4 && VolumeDrop > VolDropMinVol)
		VolumeDrop -= (1.0f - VolDropMinVol) / VolDropTime * datTimeManager::GetSeconds();
	else
		VolumeDrop += (1.0f - VolumeDrop) * 0.2f;

	float unstressedVolume;
	float stressedVolume;
	if (RPM < 0.1f) {
		unstressedVolume = 1.0f - RPM * 5.0f;
		stressedVolume = 0.5f;
	} else {
		unstressedVolume = 0.6f;
		stressedVolume = (RPM - 0.1f) * (0.5f / 0.9f) + 0.5f;
	}
	float volume = (Throttle * 0.2f + 0.8f) * Volume;
	CurrentVolume = volume;
	if (Stress < 1.0f) {
		float high = stressedVolume * volume * Stress;
		float low = (1.0f - Stress) * volume * unstressedVolume;
		Unstressed.Volume = low;
		Stressed.Volume = high;
		GearShift.SetEngineVolume(low, high);
		MidStressed.Volume = 0.0f;
	} else {
		float t = (Stress - 1.0f) * VolumeDrop;
		Unstressed.Volume = 0.0f;
		Stressed.Volume = (1.0f - t * 0.5f) * volume * stressedVolume;
		MidStressed.Volume = t * ((1.5f - stressedVolume) * volume);
		stressedVolume *= volume;
		GearShift.SetEngineVolume(0.0f, stressedVolume);
	}

	const Vector3 &velocity = Car->GetSim()->Collider->InertialCS->Velocity;
	float speed = velocity.Mag();
	if (BackfireSound) {
		if (Throttle > 0.9f) {
			BackfireHeat += Throttle;
			if (BackfireHeat > 100.0f)
				BackfireHeat = 100.0f;
			BackfireDelay = -1.0f;
			BackfireTime = 0.0f;
		} else if (BackfireTime < 0.75f) {
			BackfireTime += datTimeManager::GetSeconds();
		} else if (BackfireHeat > 25.0f && speed > 10.0f) {
			if (BackfireDelay < 0.0f) {
				BackfireDelay = Random.frand(0.0f, 0.2f) + BackfireHeat * 0.002f;
				BackfireHeat -= BackfireDelay * 40.0f;
				BackfireSound->SetFrequency(Random.frand(0.85f, 1.0f) - BackfireHeat * 0.001f);
				float backfireVolume = (ratio + 1.0f) * 0.5f;
				BackfireSound->SetVolume(backfireVolume * Volume);
				BackfireSound->PlayAt(position, Group);
			} else {
				BackfireDelay -= datTimeManager::GetSeconds();
			}
		}
	}

	Unstressed.SetPosition(position);
	Unstressed.Update();
	Stressed.SetPosition(position);
	Stressed.Update();
	MidStressed.SetPosition(position);
	MidStressed.Update();

	for (int i = 0; i < Car->GetSim()->WheelCount; i++) {
		float suspension = Car->GetSim()->Wheels[i].SuspensionRate;
		suspension /= Car->GetSim()->Wheels[i].SuspensionExtent + Car->GetSim()->Wheels[i].SuspensionLimit;
		WheelSound.SetWheel(i, Car->GetSim()->Wheels[i].Slip, Car->GetSim()->Wheels[i].LongVelocity, Car->GetSim()->Wheels[i].SlipVelocity, Car->GetSim()->Wheels[i].Material, Car->GetSim()->Wheels[i].OnGround,
			suspension);
	}
	WheelSound.SetInWater(Car->GetSim()->Fluid->IsActive());
	WheelSound.SetVelocity(velocity);
	WheelSound.SetBurnout(Car->GetSim()->GetBurnout());
	WheelSound.Update(position, velocity, Group);
	Unknown084 = 0.0f;
	if (WheelSound.GetNumOnGround() == 0) {
		phSegment probe;
		{
			Vector3 start;
			start = Car->GetPosition();
			Vector3 end;
			end = Car->GetPosition();
			end.y -= 3.0f;
			probe.Set(start, end);
		}
		bool hit;
		{
			phIntersection ground;
			hit = PHLEVEL->TestSegment(&probe, &ground, Car, 0x11);
		}
		if (!hit) {
			if (Player & 0x80)
				AUDIOMGR->FUN_0052b270(Player & 0x7F);
			else
				AUDIOMGR->FUN_0052b260(Player);
		}
	}

	ImpactSound.SetPosition(position);
	ImpactSound.SetVelocity(velocity);
	ImpactSound.Update();
	if (BoostSound) {
		if (Boost >= 0) {
			BoostSound->PlayNext(Boost);
			BoostSound->PlayAt(position, AUDIOMGR->HudGroup);
			Boost = -1;
		} else {
			BoostSound->SetPosition(position);
		}
	}
	if (PickupSound) {
		if (Pickup != -1) {
			PickupSound->PlayNext(Pickup);
			PickupSound->PlayAt(position, Group);
			Pickup = -1;
		} else {
			PickupSound->SetPosition(position);
		}
	}
	if (GunSounds) {
		if (GunFires) {
			GunSounds[0].SetPosition(position);
			if (GunSounds[0].IsIdle())
				GunSounds[0].Play();
			GunFires = false;
		} else if (!GunSounds[0].IsIdle()) {
			GunSounds[0].Stop();
			GunSounds[1].Play();
		}
		GunSounds[1].SetPosition(position);
	}
	if (Unknown080)
		Unknown080->SetPosition(position);
	Horn.SetPosition(position);
	Horn.Update();
	GearShift.SetPosition(position);
	transmission = Car->GetSim()->Transmission;
	if (transmission->ShiftDirection)
		GearShift.SetGear(transmission->CurrentGear);
	GearShift.Update();
	if (Fire) {
		Fire->SetPosition(position);
		Fire->On = Car->GetDamage()->IsBurning();
		Fire->Update();
	}
	if (Wind) {
		Wind->SetPosition(position);
		Wind->SetSpeed(speed);
		Wind->Update();
	}
	if (PowerupSound) {
		PowerupSound->SetPosition(position);
		PowerupSound->Update();
	}
	if (Siren) {
		Siren->SetPosition(position);
		Siren->Update();
	}
}

