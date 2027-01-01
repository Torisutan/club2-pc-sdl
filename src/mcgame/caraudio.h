// The file name is caraudio.c, and vehAudio's GetClassName is used for this class too. The class names are ours, those of the
// members that a file sets are its keywords.
#ifndef MCGAME_CARAUDIO_H
#define MCGAME_CARAUDIO_H

#include "mcaudio/impactsound.h"
#include "vector/vector3.h"
#include "vehicle/audio.h"

class datParser;
class lvlMaterial;
class mcCar;
class mcSirenSound;
class mcVolumeGroup;
class snd3DControl;
class sndBank;
class sndVolumeGroup;

// An engine under one load: a few recordings at different speeds that fade into each other.
class mcEngineSound : public datBase {
public:
	mcEngineSound();
	~mcEngineSound();

	void InitDefaults();                                 // 0x004D4C50
	void Init(sndVolumeGroup *group);                    // 0x004D4B50
	void Stop();                                         // 0x004D4C20
	void Share(const mcEngineSound &other);              // 0x004D4D70, uses the recordings of the other one
	void SetRPM(float rpm);                              // 0x004D4DC0, 0 to 1
	void SetPosition(const Vector3 &position);           // 0x004D4DE0
	void Update();                                       // 0x004D6AB0
	void FileIO(datParser &parser);                      // 0x004D4F10

	enum { MaxRanges = 5 };

	struct Range {
		void Set(float min, float max, float middle)
		{
			Sample[0] = 0;
			MinRPM = min;
			MaxRPM = max;
			MidRPM = middle;
		}

		char Sample[32];
		float MinRPM;                                // +0x20
		float MaxRPM;                                // +0x24
		float MidRPM;                                // +0x28, of the recording
	};

	struct Level {
		void Set(float volume, float frequency)
		{
			Volume = volume;
			Frequency = frequency;
		}

		float Volume;
		float Frequency;
	};

	int NumRanges;                                       // +0x04
	Range *Ranges;                                       // +0x08
	bool OwnsRanges;                                     // +0x0C
	float MinRPMRec;                                     // +0x10
	float MaxRPMRec;                                     // +0x14
	float Frequency;                                     // +0x18
	Level *Levels;                                       // +0x1C, of each range now
	float RPM;                                           // +0x20
	Vector3 Position;                                    // +0x24
	snd3DControl **Controls;                             // +0x30
	float Volume;                                        // +0x34

private:
	void UpdateLevels();                                 // 0x004D4E00
};

// The tires on the ground, and the suspension.
class mcWheelSound : public datBase {
public:
	mcWheelSound();
	~mcWheelSound();

	void InitDefaults(int wheelCount);                   // 0x004D50B0
	void Init(sndVolumeGroup *group);                    // 0x004D5170
	void Reset();                                        // 0x004D5310
	void Update(const Vector3 &position, const Vector3 &velocity, sndVolumeGroup *group);	// 0x004D5380
	int GetNumOnGround();                                // 0x004D59C0
	float GetSquealVolume(float slip) const;
	void SetWheel(int wheel, float slip, float speed, float slipSpeed, const lvlMaterial *material, int onGround, float suspension);
	void SetVelocity(const Vector3 &velocity);           // 0x004D5A80
	void SetBurnout(float burnout);                      // 0x004D5AB0
	void SetInWater(bool inWater);                       // 0x004D5AC0
	void FileIO(datParser &parser);                      // 0x004D5AD0

	enum { MaxWheels = 4 };

	struct Wheel {
		float Slip;
		float SlideSpeed;                            // +0x04, how much slower the tire turns than the ground passes
		char Surface;                                // +0x08, -1 for none
		char OnGround;                               // +0x09
		char Place;                                  // +0x0A, SndFx of the material: not 0 or 2 in a tunnel, a guess
		float Suspension;                            // +0x0C, how fast it moves
	};

	char Sample[32];                                     // +0x04
	float SkidStartPitch;                                // +0x24
	float SkidEndPitch;                                  // +0x28
	float SquealEnvelope[4];                             // +0x2C
	float SquealFrequencyMultiplier;                     // +0x3C
	float MasterVolume;                                  // +0x40
	float SurfStartVol;                                  // +0x44
	float SurfEndVol;                                    // +0x48
	float SurfStartPitch;                                // +0x4C
	float SurfEndPitch;                                  // +0x50
	float SurfFreqMultiplier;                            // +0x54
	float SurfVolMultiplier;                             // +0x58
	Wheel Wheels[MaxWheels];                             // +0x5C
	int WheelCount;                                      // +0x9C
	float Speed;                                         // +0xA0
	float Burnout;                                       // +0xA4
	bool InWater;                                        // +0xA8
	float TwoWheelTime;                                  // +0xAC, grows while two of four wheels are on the ground
	float SkidVolume;                                    // +0xB0, of the surface
	int Surface;                                         // +0xB4
	bool HasDriveSample;                                 // +0xB8
	bool InTunnel;                                       // +0xB9
	bool Muffled;                                        // +0xBA
	float SquealVolume;                                  // +0xBC
	float SquealFrequency;                               // +0xC0
	float DriveVolume;                                   // +0xC4
	float DriveFrequency;                                // +0xC8
	snd3DControl *SkidControl;                           // +0xCC
	snd3DControl *DriveControl;                          // +0xD0
	snd3DControl *OneShotControl;                        // +0xD4, when the surface changes
	mcSoundFx3D *SoftSuspension;                         // +0xD8
	mcSoundFx3D *HardSuspension;                         // +0xDC
};

class mcHornSound : public datBase {
public:
	mcHornSound();
	~mcHornSound();

	void InitDefaults();                                 // 0x004D5C50
	void Init(sndVolumeGroup *group);                    // 0x004D5C70
	void Reset();                                        // 0x004D5CC0
	void Update();                                       // 0x004D5CD0
	void SetPosition(const Vector3 &position);           // 0x004D5D50, merged with that of mcFireSound
	void FileIO(datParser &parser);                      // 0x004D5CF0

	snd3DControl *Control;                               // +0x04
	char Sample[32];                                     // +0x08
	float Volume;                                        // +0x28
	bool On;                                             // +0x2C
};

// A car that burns.
class mcFireSound : public datBase {
public:
	mcFireSound();
	~mcFireSound();

	void InitDefaults();                                 // 0x004D5D80
	void Init(sndVolumeGroup *group);                    // 0x004D5DB0
	void Reset();                                        // 0x004D5E00
	void Update();                                       // 0x004D5E20
	void SetPosition(const Vector3 &position);           // 0x004D5D50

	snd3DControl *Control;                               // +0x04
	bool On;                                             // +0x08
	float Time;                                          // +0x0C, 0 to 1 while it grows
	float MinVolume;                                     // +0x10
	float MaxVolume;                                     // +0x14
	float MinFrequency;                                  // +0x18
	float MaxFrequency;                                  // +0x1C
};

class mcGearShiftSound : public datBase {
public:
	mcGearShiftSound();
	~mcGearShiftSound();

	void Init(sndVolumeGroup *group);                    // 0x004D5F50
	void Reset();                                        // 0x004D5FB0
	void Update();                                       // 0x004D6010
	void SetPosition(const Vector3 &position);           // 0x004D5F20
	void SetRPM(float rpm);                              // 0x004D5FC0, 0 to 1
	void SetEngineVolume(float low, float high) { EngineVolume1 = low; EngineVolume2 = high; }	// our name
	void SetGear(int gear);                              // 0x004D5FE0
	void FileIO(datParser &parser);                      // 0x004D60A0

	bool Shifted;                                        // +0x04
	bool Up;                                             // +0x05
	int Gear;                                            // +0x08
	snd3DControl *Control;                               // +0x0C
	char UpSample[32];                                   // +0x10
	char DownSample[32];                                 // +0x30
	float Volume;                                        // +0x50
	float EngineVolume1;                                 // +0x54, of the engine without load, a guess
	float EngineVolume2;                                 // +0x58, and with it
	float UpShiftRPM;                                    // +0x5C
	float DownShiftRPM;                                  // +0x60
	float MinRPM;                                        // +0x64
	float MaxRPM;                                        // +0x68
	float RPM;                                           // +0x6C
};

class mcWindSound : public datBase {
public:
	mcWindSound();
	~mcWindSound();

	bool Init(sndVolumeGroup *group);                    // 0x004D61E0
	void Reset();                                        // 0x004D6240
	void Update();                                       // 0x004D6260
	void SetPosition(const Vector3 &position);           // 0x004D61B0
	void SetSpeed(float speed) { Speed = speed; }
	void FileIO(datParser &parser);                      // 0x004D62D0

	float Speed;                                         // +0x04
	snd3DControl *Control;                               // +0x08
	char Sample[32];                                     // +0x0C
	float MinSpeed;                                      // +0x2C
	float MaxSpeed;                                      // +0x30
	float MaxSpeedVolume;                                // +0x34
};

// The sounds of the power-ups of a car: while one is ready, when it starts and while it is active.
class mcCarPowerupSound : public datBase {
public:
	mcCarPowerupSound();
	~mcCarPowerupSound();

	void Init(sndVolumeGroup *group);                    // 0x004D6C30
	void Reset();                                        // 0x004D6450
	void Update();                                       // 0x004D64E0
	void SetPosition(const Vector3 &position);           // 0x004D63E0
	void FUN_004d6490(bool aimed);
	void FUN_004d64b0(int unused, float on);

	enum { NumSounds = 3 };

	float TimeLeft[NumSounds];                           // +0x04
	bool Second[NumSounds];                              // +0x10, plays with the second pair of frequencies
	float Duration[NumSounds];                           // +0x14
	float StartFrequency[NumSounds];                     // +0x20
	float EndFrequency[NumSounds];                       // +0x2C
	float EndFrequency2[NumSounds];                      // +0x38
	snd3DControl *Controls;                              // +0x44
};

class mcCarAudio : public vehAudio {
public:
	mcCarAudio(bool simple);
	~mcCarAudio();

	virtual void FileIO(datParser &parser);              // 0x004D68C0
	virtual void Reset();                                // 0x004D65D0
	virtual void Update();                               // 0x004D7550

	void Init(mcCar *car, const char *name, mcVolumeGroup *group);	// 0x004D6F70
	bool Load(const char *name) { SetName(name); return parFileIO::Load(); }
	void FUN_004d65b0();                                 // loads the bank of the engine, a guess
	void SetPowerupAimed(bool aimed) { if (PowerupSound) PowerupSound->FUN_004d6490(aimed); }	// our name
	void SetPowerupOn(int on) { if (PowerupSound) PowerupSound->FUN_004d64b0(0, (float)on); }	// our name
	void PlayPickup() { if (PickupSound) Pickup = 0; }	// our name
	void Hit(float force, bool scrape, bool addFiller, bool onRoof, int other);	// 0x004D66C0
	void FUN_004d67e0();                                 // damaged out
	void FUN_004d6820();                                 // explodes
	void SetHorn(bool on);                               // 0x004D6830
	void SetSiren(bool on);                              // 0x004D6870
	bool IsInTunnel();                                   // 0x004D6890
	bool IsMuffled() const { return WheelSound.Muffled; }	// the world gets quieter, our name

	mcCar *Car;                                          // +0x0C
	mcVolumeGroup *Group;                                // +0x10
	sndBank *Bank;                                       // +0x14
	bool BankLoaded;                                     // +0x18
	char BankName[32];                                   // +0x19
	float NoStressTorque;                                // +0x3C
	float MidStressTorque;                               // +0x40
	float FullStressTorque;                              // +0x44
	float RPMCurve;                                      // +0x48
	float VolDropTime;                                   // +0x4C
	float VolDropMinVol;                                 // +0x50
	bool Simple;                                         // +0x54
	float BackfireHeat;                                  // +0x58
	float BackfireDelay;                                 // +0x5C
	float BackfireTime;                                  // +0x60
	mcSoundFx3D *BackfireSound;                          // +0x64
	mcSoundFx3D *BoostSound;                             // +0x68
	int Boost;                                           // +0x6C, 1 for the slipstream turbo, 0 for nitro
	snd3DControl *GunSounds;                             // +0x70, two
	bool GunFires;                                       // +0x74
	mcSoundFx3D *PickupSound;                            // +0x78
	int Pickup;                                          // +0x7C
	mcSoundFx3D *Unknown080;                             // +0x80, plays HUD:nitro
	float Unknown084;                                    // +0x84
	mcEngineSound MidStressed;                           // +0x88
	mcEngineSound Stressed;                              // +0xC0
	mcEngineSound Unstressed;                            // +0xF8
	mcWheelSound WheelSound;                             // +0x130
	mcImpactSound ImpactSound;                           // +0x210
	mcHornSound Horn;                                    // +0x2D4
	mcGearShiftSound GearShift;                          // +0x304
	mcWindSound *Wind;                                   // +0x374
	mcSirenSound *Siren;                                 // +0x378
	mcFireSound *Fire;                                   // +0x37C
	mcCarPowerupSound *PowerupSound;                     // +0x380
	float RPM;                                           // +0x384, 0 to 1
	float Volume;                                        // +0x388
	float Stress;                                        // +0x38C, 0 to 2
	float VolumeDrop;                                    // +0x390
	float CurrentVolume;                                 // +0x394
	float Throttle;                                      // +0x398
	bool Unknown39C;
	unsigned char Player;                                // +0x39D, bit 7 for an opponent
	float RPMRatio;                                      // +0x3A0, of the best and the highest speed of the engine
};

#endif
