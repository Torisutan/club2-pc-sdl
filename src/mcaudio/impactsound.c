#include "mcaudio/impactsound.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "core/new.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"


const char *const mcImpactSound::LevelNames[NumLevels] = { "Small", "Medium", "Large" };

// 0x0052CB10
mcImpactSound::mcImpactSound(bool prop)
{
	Prop = prop;
	GlassSound = 0;
	RoofSound = 0;
	Levels[Small].Sound = 0;
	Levels[Medium].Sound = 0;
	Levels[Large].Sound = 0;
	Unknown0C = 0;
	ScrapeControl = 0;
	ScrapeFrames = 0;
	ScrapeVolume = 0.0f;
	FillerSound = 0;
	NumFillers = 0;
	MinDelay = 0.0f;
	MaxDelay = 0.1f;
	WasHit = false;
	Explode = false;
	ExplosionSound = 0;
}

// 0x0052C690
mcImpactSound::~mcImpactSound()
{
	delete Levels[Small].Sound;
	delete Levels[Medium].Sound;
	delete Levels[Large].Sound;
	delete RoofSound;
	delete FillerSound;
	delete GlassSound;
	delete ScrapeControl;
	delete ExplosionSound;
}

// 0x0052C720
void mcImpactSound::Reset()
{
	WasHit = false;
	Scrape = false;
	Explode = false;
	NumFillers = 0;
}

// 0x0052C740
void mcImpactSound::Hit(float force, bool scrape, bool addFiller, bool onRoof)
{
	Force = force;
	Scrape = scrape;
	AddFiller = addFiller;
	OnRoof = onRoof;
	WasHit = true;
}

// 0x0052C770
void mcImpactSound::SetVelocity(const Vector3 &velocity)
{
	Velocity = velocity;
}

// 0x0052C790
void mcImpactSound::SetPosition(const Vector3 &position)
{
	if (ScrapeControl)
		ScrapeControl->SetPosition(position);
	Position = position;
}

// 0x0052C7E0
bool mcImpactSound::IsPlaying()
{
	if (FillerDelay > 0.0f || FillerSound->IsPlaying() || Levels[Small].Sound->IsPlaying() || Levels[Medium].Sound->IsPlaying()
		|| Levels[Large].Sound->IsPlaying() || GlassSound->IsPlaying() || RoofSound->IsPlaying())
		return true;
	return false;
}


// 0x0052CB90
void mcImpactSound::Init()
{
	if (Prop)
		Group = AUDIOMGR->ImpactGroup;
	else
		Group = AUDIOMGR->CarImpactGroup;
	Unknown50 = 1.0f;
	Unknown54 = 0.0f;
	WasHit = false;

	for (int i = 0; i < NumLevels; i++) {
#line 79
		Levels[i].Sound = NEW mcImpactSoundFx;
		Levels[i].MinVolume = i * (1.0f / 3.0f) + 0.2f;
		Levels[i].MaxVolume = i * (1.0f / 3.0f) + 1.0f / 3.0f;
		Levels[i].NumFillers = i;
	}

	Levels[Small].Sound->Init(2, 0);
	Levels[Small].Sound->SetRadius(10.0f, 40.0f);
	Levels[Small].Sound->AddSound("impacts:impact_small");
	Levels[Small].Sound->AddSound("impacts:impact_small_02");
	Levels[Small].MaxForce = 20000.0f;

	Levels[Medium].Sound->Init(2, 0);
	Levels[Medium].Sound->SetRadius(15.0f, 50.0f);
	Levels[Medium].Sound->AddSound("impacts:impact_med");
	Levels[Medium].Sound->AddSound("impacts:impact_med_02");
	Levels[Medium].MaxForce = 50000.0f;

	Levels[Large].Sound->Init(3, 0);
	Levels[Large].Sound->SetRadius(20.0f, 50.0f);
	Levels[Large].Sound->AddSound("impacts:impact_large");
	Levels[Large].Sound->AddSound("impacts:impact_large_02");
	Levels[Large].Sound->AddSound("impacts:impact_large_03");
	Levels[Large].MaxForce = 80000.0f;

#line 104
	FillerSound = NEW mcImpactSoundFx;
	FillerSound->Init(4, 0);
	FillerSound->SetRadius(15.0f, 50.0f);
	FillerSound->AddSound("impacts:impact_sweetner_01");
	FillerSound->AddSound("impacts:impact_sweetner_02");
	FillerSound->AddSound("impacts:impact_sweetner_03");
	FillerSound->AddSound("impacts:impact_sweetner_04");
#line 111
	GlassSound = NEW mcImpactSoundFx;
	GlassSound->SetRadius(15.0f, 50.0f);
	GlassSound->Init(2, 0);
	GlassSound->AddSound("impacts:impact_sweetner_glass_01");
	GlassSound->AddSound("impacts:impact_sweetner_glass_02");
#line 116
	RoofSound = NEW mcImpactSoundFx;
	RoofSound->Init(1, 0);
	RoofSound->AddSound("impacts:car_top");

	HasGlass = true;
	OnRoof = true;
	ScrapeMinSpeed = 5.0f;
	ScrapeMinVolume = 0.3f;
	ScrapeMaxVolume = 0.7f;
	ScrapeMinFrequency = 0.6f;
	ScrapeMaxFrequency = 1.0f;
	ScrapeVolumeSpeed = 50.0f;
	ScrapeFrequencySpeed = 100.0f;

#line 130
	ExplosionSound = NEW mcImpactSoundFx;
	ExplosionSound->SetRadius(15.0f, 50.0f);
	ExplosionSound->Init(1, 0);
	ExplosionSound->AddSound("impacts:explosion_1");

#line 137
	ScrapeControl = NEW snd3DControl("surfaces:scrape_center");
	ScrapeControl->SetGroup(Group);
}

// 0x0052CFB0
void mcImpactSound::Update()
{
	bool hit;
	if (Explode) {
		Scrape = false;
		hit = false;
	} else if (Scrape) {
		hit = false;
	} else {
		hit = WasHit;
	}

	float speed = Velocity.Mag();
	float ratio = 0.0f;
	if (speed >= ScrapeVolumeSpeed)
		ratio = 1.0f;
	else if (speed <= ScrapeMinSpeed)
		Scrape = false;
	else
		ratio = (speed - ScrapeMinSpeed) / (ScrapeVolumeSpeed - ScrapeMinSpeed);

	if (!Scrape) {
		if (ScrapeFade > 0.3f) {
			ScrapeFade -= 0.1f;
			if (ScrapeFade <= 0.3f) {
				ScrapeControl->Stop();
				ScrapeFrames = 0;
			} else {
				ScrapeControl->SetVolume(ScrapeFade * ScrapeVolume);
			}
		}
	} else {
		if (ScrapeFrames == 0)
			hit = true;
		ScrapeFrames++;
		if (ScrapeControl->IsIdle())
			ScrapeControl->Play();
		ScrapeFade = 1.0f;
		ScrapeControl->SetVolume((ScrapeMaxVolume - ScrapeMinVolume) * ratio + ScrapeMinVolume);
		if (speed >= ScrapeFrequencySpeed)
			ratio = 1.0f;
		else if (speed <= ScrapeMinSpeed)
			ratio = 0.0f;
		else
			ratio = (speed - ScrapeMinSpeed) / (ScrapeFrequencySpeed - ScrapeMinSpeed);
		ScrapeControl->SetFrequency((ScrapeMaxFrequency - ScrapeMinFrequency) * ratio + ScrapeMinFrequency);
	}

	if (hit) {
		int playing = -1;
		float minForce = 0.0f;
		for (int i = 0; i < NumLevels; i++) {
			if (Levels[i].Sound->IsPlaying()) {
				playing = i;
				minForce = Levels[i].MaxForce;
			}
		}
		if (AddFiller)
			NumFillers++;
		if (Force > minForce) {
			for (int i = playing + 1; i < NumLevels; i++) {
				if (Force < Levels[i].MaxForce || i == NumLevels - 1) {
					float ratio = (Force - minForce) / (Levels[i].MaxForce - minForce);
					if (ratio > 1.0f)
						ratio = 1.0f;
					float volume = (Levels[i].MaxVolume - Levels[i].MinVolume) * ratio + Levels[i].MinVolume;
					if (!Levels[i].Sound->IsPlaying()) {
						Levels[i].Sound->SetVolume(volume);
						Levels[i].Sound->StartImpact(Position, Group, Prop);
						FillerSound->SetVolume(volume);
						NumFillers = Levels[i].NumFillers;
						FillerDelay = LocalRandom.frand(MinDelay, MaxDelay);
					}
					break;
				}
				minForce = Levels[i].MaxForce;
			}
		}
	}

	if (NumFillers) {
		FillerDelay -= datTimeManager::GetSeconds();
		if (FillerDelay <= 0.0f) {
			float delay = LocalRandom.frand();
			int random = LocalRandom.irand();
			NumFillers--;
			FillerDelay = (MinDelay - MaxDelay) * delay;
			if (OnRoof)
				RoofSound->PlayImpact(Position, Group, Prop);
			else if (HasGlass && (random & 3))
				GlassSound->PlayImpact(Position, Group, Prop);
			else
				FillerSound->PlayImpact(Position, Group, Prop);
		}
	}
	if (Explode)
		ExplosionSound->PlayImpact(Position, Group, Prop);

	WasHit = false;
	Scrape = false;
	Explode = false;
}

// 0x0052C850
void mcImpactSound::FileIO(datParser &parser)
{
	for (int i = 0; i < NumLevels; i++) {
		datParser *level = parser.AddParser(LevelNames[i]);
		level->AddValue("MaxForce", &Levels[i].MaxForce);
		level->AddValue("MinVolume", &Levels[i].MinVolume);
		level->AddValue("MaxVolume", &Levels[i].MaxVolume);
		level->AddValue("NumFillers", &Levels[i].NumFillers);
	}
	datParser *fillers = parser.AddParser("Fillers");
	fillers->AddValue("MinDelay", &MinDelay);
	fillers->AddValue("MaxDelay", &MaxDelay);
}

// 0x0052C930
mcImpactSoundFx::mcImpactSoundFx()
{
}

// 0x0052C950
mcImpactSoundFx::~mcImpactSoundFx()
{
}

// 0x0052C960
void mcImpactSoundFx::PlayImpact(const Vector3 &position, sndVolumeGroup *group, bool)
{
	snd3DControl *control = GetControl();
	const char *name;
	PickSound(name);
	if (name) {
		control->SetGroup(group);
		control->SetRadius(RadiusInner, RadiusOuter);
		control->SetSound(name);
		control->SetFrequency(Frequency);
		control->SetVolume(Volume);
	}
	if (control) {
		control->SetPosition(position);
		control->Play();
	}
}

// 0x0052CF10
void mcImpactSoundFx::StartImpact(const Vector3 &position, sndVolumeGroup *group, bool prop)
{
	snd3DControl *control = GetControl();
	if (control && !control->IsIdle())
		control->Stop();
	PlayImpact(position, group, prop);
}

// 0x0052C9F0
mcTimedControl::mcTimedControl()
{
	TimeLeft = 0.0f;
}

// 0x0052CA30
void mcTimedControl::Update()
{
	if (!Idle) {
		if (TimeLeft > 0.0f) {
			TimeLeft -= datTimeManager::GetSeconds();
			if (TimeLeft <= 0.0f)
				Stop();
		}
	} else if (TimeLeft > 0.0f) {
		Stop();
		TimeLeft = 0.0f;
	}
	snd3DControl::Update();
}

// 0x0052CA90
mcTimedSoundFx::mcTimedSoundFx()
{
	delete Control;
#line 545
	Control = NEW mcTimedControl;
}

// 0x0052CAE0
mcTimedSoundFx::~mcTimedSoundFx()
{
}

// 0x0052CAF0
void mcTimedSoundFx::SetTimeLeft(float time)
{
	if (Control)
		((mcTimedControl *)Control)->TimeLeft = time;
}

// 0x0052CF90
void mcTimedSoundFx::SetPosition(const Vector3 &position)
{
	SetTimeLeft(1.0f);
	mcSoundFx3D::SetPosition(position);
}
