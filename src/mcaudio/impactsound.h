// The file name and the text keywords are in the exe, the other names in this file are ours.
#ifndef MCAUDIO_IMPACTSOUND_H
#define MCAUDIO_IMPACTSOUND_H

#include "data/base.h"
#include "mcaudio/mcsoundfx.h"
#include "snd_control/control3d.h"

class datParser;
class mcVolumeGroup;

// The sound of one blow.
class mcImpactSoundFx : public mcSoundFx3D {
public:
	mcImpactSoundFx();
	~mcImpactSoundFx();

	void PlayImpact(const Vector3 &position, sndVolumeGroup *group, bool prop);
	void StartImpact(const Vector3 &position, sndVolumeGroup *group, bool prop);
};

// A sound that can be told to stop after some time.
class mcTimedControl : public snd3DControl {
public:
	mcTimedControl();

	virtual void Update();

	float TimeLeft;                      // +0x6C
};

// A sound that goes on as long as it gets a new position each second.
class mcTimedSoundFx : public mcImpactSoundFx {
public:
	mcTimedSoundFx();
	~mcTimedSoundFx();

	virtual void SetPosition(const Vector3 &position);

	void SetTimeLeft(float time);
};

// All sounds of one object that is hit or scrapes along something: a car, or a prop.
class mcImpactSound : public datBase {
public:
	mcImpactSound(bool prop);
	~mcImpactSound();

	virtual void FileIO(datParser &parser);

	void Init();
	void Reset();
	void Update();
	void Hit(float force, bool scrape, bool addFiller, bool onRoof);
	void SetVelocity(const Vector3 &velocity);
	void SetExplode() { Explode = true; }
	void SetPosition(const Vector3 &position);
	bool IsPlaying();

private:
	enum { Small, Medium, Large, NumLevels };

	struct Level {
		mcImpactSoundFx *Sound;          // +0x00
		float MinVolume;                 // +0x04
		float MaxVolume;                 // +0x08
		float MaxForce;                  // +0x0C
		int NumFillers;                  // +0x10, small sounds that follow
	};

	static const char *const LevelNames[NumLevels];

	bool Prop;                           // +0x04
	mcVolumeGroup *Group;                // +0x08
	int Unknown0C;                       // +0x0C
	Vector3 Velocity;                    // +0x10
	float Force;                         // +0x1C
	bool Scrape;                         // +0x20
	bool AddFiller;                      // +0x21
	bool WasHit;                         // +0x22
	bool Explode;                        // +0x23
	float ScrapeMinSpeed;                // +0x24
	float ScrapeMinVolume;               // +0x28
	float ScrapeMaxVolume;               // +0x2C
	float ScrapeMinFrequency;            // +0x30
	float ScrapeMaxFrequency;            // +0x34
	float ScrapeVolumeSpeed;             // +0x38, full volume from here on
	float ScrapeFrequencySpeed;          // +0x3C
	int ScrapeFrames;                    // +0x40
	float ScrapeFade;                    // +0x44
	float ScrapeVolume;                  // +0x48
	snd3DControl *ScrapeControl;         // +0x4C
	float Unknown50;                     // +0x50
	float Unknown54;                     // +0x54
	Level Levels[NumLevels];             // +0x58
	mcImpactSoundFx *RoofSound;          // +0x94
	mcImpactSoundFx *FillerSound;        // +0x98
	float MinDelay;                      // +0x9C
	float MaxDelay;                      // +0xA0
	int NumFillers;                      // +0xA4
	float FillerDelay;                   // +0xA8
	bool HasGlass;                       // +0xAC
	bool OnRoof;                         // +0xAD
	mcImpactSoundFx *GlassSound;         // +0xB0
	mcImpactSoundFx *ExplosionSound;     // +0xB4
	Vector3 Position;                    // +0xB8
};

#endif
