// The file name is in the exe, the names are ours.
#include "mcai/ambientaudio.h"

#include <math.h>

#include "core/new.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "mcai/ambientvehicle.h"
#include "mcai/railnetwork.h"
#include "mcaudio/impactsound.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcaudio/sirensound.h"
#include "mcgame/mcdata.h"
#include "snd_control/bank.h"
#include "snd_control/control3d.h"
#include "vector/mathutil.h"



aiAmbientAudio *AMBIENTAUDIO;

// 0x004F1F40
aiAmbientVehicleSounds::~aiAmbientVehicleSounds()
{
	delete Drive;
	delete Horn;
	delete Skid;
	delete Special1;
	delete Special2;
	ImpactSound = 0;
}

// 0x004F1FA0
void aiAmbientVehicleSounds::Hit(float impulse)
{
	aiAmbientVehicle *vehicle = static_cast<aiAmbientVehicle *>(Vehicle->Virtual10());
	ImpactSound = vehicle->Type->ImpactSound;
	if (ImpactSound)
		ImpactSound->Hit(impulse * 3.0f, false, true, false);
}


extern float Unknown0069B69C;                            // the limit of the speed of all vehicles

// 0x004F1FF0
void aiAmbientVehicleSounds::Update()
{
	float hornLoudness = 0.0f;
	aiAmbientVehicle *vehicle = static_cast<aiAmbientVehicle *>(Vehicle->Virtual10());
	const aiAmbientVehicleType *type = vehicle->Type;
	if (!IsFadingOut && Volume < 1.0f) {
		Volume += datTimeManager::GetSeconds() * 2.0f;
		if (Volume > 1.0f)
			Volume = 1.0f;
	}

	if (!Listener) {
		if (Horn && Horn->sndControl::IsPlaying())
			Priority = 500.0f;
		else if (Drive && Drive->sndControl::IsPlaying())
			Priority = Drive->GetDistanceVolume() * 250.0f;
		else {
			Vehicle = 0;
			Priority = 0.0f;
			if (Skid && !Skid->IsIdle())
				Skid->Stop();
			return;
		}
		if (ImpactSound || Skid && Skid->sndControl::IsPlaying())
			Priority += 1000.0f;
	}

	const Vector3 &position = Vehicle->GetObstacleMatrix().d;
	if (Listener && Horn) {
		// it blows the horn at a car that comes towards it
		float speed = Listener->Velocity.Mag();
		if (speed > 0.01f) {
			float invSpeed = 1.0f / speed;
			Vector3 direction;
			direction.Scale(Listener->Velocity, invSpeed);
			Vector3 toVehicle = position;
			toVehicle.Subtract(Listener->Position);
			if (speed > 30.0f) {
				float ahead = toVehicle.FlatDot(Vehicle->GetObstacleMatrix().c);
				if (ahead > 0.0f) {
					const Vector3 &back = Vehicle->GetObstacleMatrix().c;
					if (ahead * ahead > (back.x * back.x * (0.98f * 0.98f) + back.z * back.z * (0.98f * 0.98f)) * toVehicle.FlatDot(toVehicle)) {
						float parallel = fabsf(direction.FlatDot(Vehicle->GetObstacleMatrix().c));
						Vector2 size;
						Vehicle->GetSize(size);
						if (fabsf(toVehicle.CrossY(direction)) < (1.0f - parallel) * size.y + size.x * parallel + 20.0f) {
							hornLoudness = 1.0f;
							HornTime = 2.0f;
							HornIndex = 0;
						}
					}
				}
			}
		}
	}
	if (HornTime > 0.0f) {
		HornTime -= datTimeManager::GetSeconds();
		if (HornTime <= 0.0f) {
			Horn->Stop();
			if (HornIndex) {
				if (HornIndex < aiAmbientVehicleType::NumHornTimes - 1 && type->HornTune1[HornIndex + 1] >= 0.0f) {
					HornTime = type->HornTune1[HornIndex + 1] - type->HornTune1[HornIndex];
					HornIndex++;
				} else {
					HornIndex = 0;
					HornTime = 60.0f;
				}
			}
		} else if (!Horn->sndControl::IsPlaying() && (hornLoudness != 0.0f || HornIndex & 1)) {
			Horn->SetRadius(8.0f, 40.0f);
			Horn->SetVolume(type->GetSoundHornVolume());
			Horn->SetPosition(position);
			Horn->Play();
		} else {
			Horn->SetPosition(position);
		}
		if (Horn->sndControl::IsPlaying()) {
			float reverb = 0.15f - Horn->GetDistanceVolume() * 0.15f;
			AUDIOMGR->SetReverb(0.01f, reverb, 4, -1, -1);
			Horn->SetReverb(reverb);
			Priority = 2000.0f;
		}
	}

	const aiAmbientCollider *collider = vehicle->Collider;
	if (collider) {
		float speed;
		if (collider->IsSkidding(type->NumWheels) && (speed = collider->InertialCS->Velocity.Mag()) > 1.0f) {
			float pitch = type->GetSoundSkidPitchScale() * speed;
			if (pitch > 1.0f)
				pitch = 1.0f;
			float frequency = Lerp(pitch, type->SoundSkidPitchMin, type->SoundSkidPitchMax);
			float volume = type->GetSoundSkidVolumeScale() * speed;
			if (volume > 1.0f)
				volume = 1.0f;
			Skid->SetVolume(Lerp(volume, type->SoundSkidVolumeMin, type->SoundSkidVolumeMax));
			Skid->SetFrequency(frequency);
			Skid->SetPosition(position);
			if (Skid->IsIdle())
				Skid->Play();
			Priority += 1000.0f;
		} else if (!Skid->IsIdle()) {
			Skid->Stop();
		}
	} else if (!Skid->IsIdle()) {
		Skid->Stop();
	}

	if (Drive) {
		if (vehicle->Damage >= aiAmbientVehicle::DAMAGE_WRECK) {
			Drive->Stop();
		} else {
			// the engine changes gear five times
			float speed = vehicle->Speed / Unknown0069B69C * 5.9f;
			float rev;
			if (speed < 0.0f) {
				speed = -speed;
				rev = speed;
			} else {
				float gear = (float)(int)speed;
				float part = speed - gear;
				float top = gear * 0.2f + 0.6f;
				float bottom = gear * 0.1f;
				if (part < 0.1f && gear != 0.0f) {
					top -= 0.2f;
					rev = (bottom - top) * part * 10.0f + top;
				} else {
					if (gear != 0.0f)
						part = (part - 0.1f) * (1.0f / 0.9f);
					rev = (top - bottom) * part + bottom;
				}
			}
			if (rev > 1.0f)
				rev = 1.0f;
			Drive->SetRadius(type->GetSoundDriveInnerRadius(), type->GetSoundDriveOuterRadius());
			float volume = rev > 0.5f ? 1.0f : rev + 0.5f;
			Drive->SetVolume(type->GetSoundDriveVolume() * Volume * volume);
			Drive->SetPosition(position);
			Drive->SetFrequency(Lerp(rev, type->SoundDriveDriveIdle, type->SoundDriveDriveFast));
			if (Drive->IsIdle())
				Drive->Play();
			Priority += Drive->GetDistanceVolume() * 1000.0f;
		}
	}

	if (Special1) {
		Special1->SetPosition(position);
		if (StartsSpecial) {
			if (type->Kind == aiAmbientVehicleType::KIND_BUS) {
				int which = LocalRandom.irand() & 3;
				if (Special1->IsIdle() && which == 0)
					Special1->Play();
				else if (Special2->IsIdle() && which == 1)
					Special2->Play();
			}
			StartsSpecial = false;
		}
	}

	if (ImpactSound) {
		ImpactSound->SetPosition(position);
		Vector3 origin(0.0f, 0.0f, 0.0f);
		Vector3 velocity;
		vehicle->GetLocalVelocity(origin, velocity);
		ImpactSound->SetVelocity(velocity);
		ImpactSound->Update();
		if (!ImpactSound->IsPlaying())
			ImpactSound = 0;
	}
	Listener = 0;
}

// 0x004F27B0
void aiAmbientVehicleSounds::FadeOut()
{
	IsFadingOut = true;
	Volume -= datTimeManager::GetSeconds();
	if (Volume < 0.1f)
		Volume = 0.1f;
}

// 0x004F27E0
void aiAmbientVehicleSounds::Keep()
{
	IsFadingOut = false;
}

// 0x004F27F0
void aiAmbientVehicleSounds::SetVehicle(aiObstacle *vehicle)
{
	Vehicle = vehicle;
	HornIndex = 0;
	HornTime = 0.0f;
	IsFadingOut = false;
	Volume = 0.2f;
	StartsSpecial = false;
	delete Drive;
	delete Horn;
	delete Skid;
	delete Special1;
	delete Special2;
	if (!Vehicle) {
		Drive = 0;
		Horn = 0;
		Skid = 0;
		Special1 = 0;
		Special2 = 0;
		ImpactSound = 0;
		return;
	}
	const aiAmbientVehicleType *type = static_cast<aiAmbientVehicle *>(Vehicle->Virtual10())->Type;
	mcVolumeGroup *group = AUDIOMGR->TrafficGroup;

	const char *name = type->SoundHornLoop;
	if (*name) {
#line 0x1da
		Horn = NEW snd3DControl(name);
		Horn->SetRadius(type->GetSoundHornInnerRadius(), type->GetSoundHornOuterRadius());
		Horn->SetVolume(type->GetSoundHornVolume());
		Horn->SetFlags(snd3DControl::Doppler | snd3DControl::DopplerWeak);
		Horn->SetGroup(group);
		Horn->SetFrequency(LocalRandom.frand() * 0.2f + 0.7f);
	} else {
		Horn = 0;
	}

	name = type->SoundDrive;
	if (*name) {
#line 0x1e9
		Drive = NEW snd3DControl(name);
		Drive->SetRadius(type->GetSoundDriveInnerRadius(), type->GetSoundDriveOuterRadius());
		Drive->SetVolume(type->GetSoundDriveVolume());
		Drive->SetFlags(snd3DControl::Doppler);
		Drive->SetGroup(group);
	} else {
		Drive = 0;
	}

	name = "surfaces:skid_pavement_1";
	if (LocalRandom.irand() & 1)
		name = "surfaces:skid_pavement_2";
#line 0x1fa
	Skid = NEW snd3DControl(name);
	Skid->SetRadius(type->GetSoundDriveInnerRadius(), type->GetSoundDriveOuterRadius());
	Skid->SetVolume(type->GetSoundDriveVolume());
	Skid->SetFlags(snd3DControl::Doppler);
	Skid->SetGroup(group);

	name = type->SoundSpecial1;
	if (*name) {
#line 0x208
		Special1 = NEW snd3DControl(name);
		Special1->SetRadius(type->GetSoundHornInnerRadius(), type->GetSoundHornOuterRadius());
		Special1->SetVolume(type->GetSoundSpecialVolume());
		Special1->SetGroup(group);
	} else {
		Special1 = 0;
	}

	name = type->SoundSpecial2;
	if (*name) {
#line 0x215
		Special2 = NEW snd3DControl(name);
		Special2->SetRadius(type->GetSoundHornInnerRadius(), type->GetSoundHornOuterRadius());
		Special2->SetVolume(type->GetSoundSpecialVolume());
		Special2->SetGroup(group);
	} else {
		Special2 = 0;
	}
}

// 0x004F2B70
aiAmbientListener::aiAmbientListener()
{
}

// 0x004F2B80
aiAmbientListener::~aiAmbientListener()
{
}

// 0x004F2B90
void aiAmbientAudio::Destroy()
{
	delete AMBIENTAUDIO;
	AMBIENTAUDIO = 0;
}

// 0x004F2BB0
aiAmbientAudio::~aiAmbientAudio()
{
	for (int i = 0; i < NumSounds; i++) {
		if (Sounds[i].Vehicle)
			Sounds[i].SetVehicle(0);
	}
	delete Background;
	delete Siren;
	if (Bank)
		BANKMGR->Unload(Bank->GetName());
}

// 0x004F2C60
void aiAmbientAudio::SetListener(const Vector3 &camera, const Vector3 &position, const Vector3 &velocity)
{
	if (NumListeners >= MaxListeners)
		return;
	Listeners[NumListeners].Camera = camera;
	Listeners[NumListeners].Position = position;
	Listeners[NumListeners].Velocity = velocity;
	NumListeners++;
}

// 0x004F2CD0
aiAmbientVehicleSounds *aiAmbientAudio::Find(aiObstacle *vehicle)
{
	for (int i = 0; i < NumSounds; i++) {
		if (Sounds[i].Vehicle == vehicle)
			return &Sounds[i];
	}
	return 0;
}

// 0x004F2D00
void aiAmbientAudio::Hit(aiAmbientVehicle *vehicle, float impulse)
{
	aiAmbientVehicleSounds *sounds = Find(vehicle);
	if (sounds)
		sounds->Hit(impulse);
}

// 0x004F2D20
void aiAmbientAudio::Reset()
{
	NumListeners = 0;
	for (int i = 0; i < NumSounds; i++)
		Sounds[i].SetVehicle(0);
	Siren->Reset();
	SirenVehicle = 0;
}

// 0x004F2D60
void aiAmbientAudio::Update()
{
	aiObstacle *loudest = 0;
	const aiAmbientListener *loudestListener = 0;
	float maxPriority = 10.0f;
	float sirenDist2;
	if (NumListeners && SirenVehicle && SirenVehicle->Rail) {
		sirenDist2 = SirenVehicle->GetObstacleMatrix().d.Dist2(Listeners[0].Camera);
	} else {
		SirenVehicle = 0;
		sirenDist2 = 1e10f;
	}
	int i;
	for (i = 0; i < NumListeners; i++) {
		aiObstacle *lists[12];
		unsigned short cell = RAILNETWORK->Obstacles->GetCell(Listeners[i].Camera);
		RAILNETWORK->Obstacles->GetMoreNeighborsAhead(cell, Listeners[i].Velocity, lists);
		for (int j = 0; j < 12; j++) {
			for (aiObstacle *obstacle = lists[j]; obstacle; obstacle = obstacle->Next) {
				if (obstacle->Virtual14() != aiAmbientVehicle::OBSTACLE_TYPE)
					continue;
				aiAmbientVehicleSounds *sounds = Find(obstacle);
				if (sounds) {
					sounds->Keep();
					continue;
				}
				float priority = 0.0f;
				float dist2 = obstacle->GetObstacleMatrix().d.Dist2(Listeners[i].Camera);
				aiAmbientVehicle *vehicle = static_cast<aiAmbientVehicle *>(obstacle->Virtual10());
				if (vehicle->Type->NumSirens && dist2 < sirenDist2) {
					sirenDist2 = dist2;
					SirenVehicle = vehicle;
				}
				if (dist2 < 2500.0f) {
					priority = (50.0f - sqrtf(dist2)) * 30.0f;
					const aiAmbientCollider *collider = static_cast<aiAmbientVehicle *>(obstacle)->Collider;
					if (collider && (collider->Wheels[0].IsSkidding || collider->Wheels[1].IsSkidding))
						priority += 500.0f;
				}
				if (priority > maxPriority) {
					maxPriority = priority;
					loudest = obstacle;
					loudestListener = &Listeners[i];
				}
			}
		}
	}

	float minPriority = 10000.0f;
	aiAmbientVehicleSounds *quietest = 0;
	int count = 0;
	aiAmbientVehicleSounds *sounds = Sounds;
	for (i = 0; i < NumSounds; i++, sounds++) {
		if (sounds->Vehicle) {
			sounds->Update();
			float priority = sounds->Priority;
			if (priority < minPriority) {
				minPriority = priority;
				quietest = sounds;
			}
			count++;
		}
	}
	if (loudest) {
		sounds = Sounds;
		for (i = 0; i < NumSounds && loudest; i++, sounds++) {
			if (!sounds->Vehicle) {
				sounds->SetVehicle(loudest);
				loudest = 0;
				sounds->Listener = loudestListener;
				count++;
			}
		}
		if (loudest && quietest && quietest->Priority < maxPriority)
			quietest->FadeOut();
	}

	if (SirenVehicle) {
		Siren->SetPosition(SirenVehicle->GetObstacleMatrix().d);
		Siren->SetOn(true);
		Siren->Update();
	}
	if (Background) {
		if (count <= 2) {
			BackgroundFade += datTimeManager::GetSeconds();
			if (BackgroundFade > 1.0f)
				BackgroundFade = 1.0f;
			else
				Background->SetVolume(BackgroundFade * BackgroundVolume);
			if (!Background->IsPlaying())
				Background->Play();
		} else if (BackgroundFade > 0.0f) {
			BackgroundFade = 0.0f;
			Background->Stop();
		}
	}
	NumListeners = 0;
}

// 0x004F3100
aiAmbientVehicleSounds::aiAmbientVehicleSounds()
{
	Vehicle = 0;
	Listener = 0;
	Horn = 0;
	Drive = 0;
	Skid = 0;
	Special1 = 0;
	Special2 = 0;
	ImpactSound = 0;
	Priority = 0.0f;
}

// 0x004F3170
aiAmbientAudio::aiAmbientAudio()
{
	NumListeners = 0;
	Bank = 0;
	Background = 0;
	BackgroundFade = 0.0f;
	BackgroundVolume = 0.5f;
#line 0x27b
	Siren = NEW mcSirenSound(CurrentRace.City);
	Siren->Init(AUDIOMGR->TrafficGroup);
	Siren->SetDoppler(false);
	SirenVehicle = 0;
}

// 0x004F3240
void aiAmbientAudio::Create()
{
#line 599
	AMBIENTAUDIO = NEW aiAmbientAudio;
}
