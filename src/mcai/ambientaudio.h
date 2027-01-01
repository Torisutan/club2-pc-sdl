// The file name is ambientaudio.c. The names are ours.
#ifndef MCAI_AMBIENTAUDIO_H
#define MCAI_AMBIENTAUDIO_H

#include "data/base.h"
#include "vector/vector3.h"

class aiAmbientVehicle;
class aiObstacle;
class mcImpactSound;
class mcSirenSound;
class snd3DControl;
class sndBank;
class sndControl;

class aiAmbientListener : public datBase {
public:
	aiAmbientListener();                                 // 0x004F2B70
	~aiAmbientListener();                                // 0x004F2B80

	Vector3 Camera;                                      // +0x04
	Vector3 Position;                                    // +0x10
	Vector3 Velocity;                                    // +0x1C
};

// The sounds of one vehicle. Only the vehicles that matter most have them.
class aiAmbientVehicleSounds : public datBase {
public:
	aiAmbientVehicleSounds();                            // 0x004F3100
	~aiAmbientVehicleSounds();                           // 0x004F1F40

	void SetVehicle(aiObstacle *vehicle);                // 0x004F27F0, 0 to stop them
	void Hit(float impulse);                             // 0x004F1FA0
	void Update();                                       // 0x004F1FF0
	void FadeOut();                                      // 0x004F27B0, to make room for another vehicle
	void Keep();                                         // 0x004F27E0

	aiObstacle *Vehicle;                                 // +0x04
	const aiAmbientListener *Listener;                   // +0x08
	float Priority;                                      // +0x0C
	bool IsFadingOut;                                    // +0x10
	float Volume;                                        // +0x14
	bool StartsSpecial;                                  // +0x18, a guess
	snd3DControl *Horn;                                  // +0x1C
	snd3DControl *Drive;                                 // +0x20
	snd3DControl *Skid;                                  // +0x24
	snd3DControl *Special1;                              // +0x28
	snd3DControl *Special2;                              // +0x2C
	mcImpactSound *ImpactSound;                          // +0x30, that of the type of the vehicle
	float HornTime;                                      // +0x34, until the horn is switched on or off
	int HornIndex;                                       // +0x38, in HornTune1 of the type
};

// The sounds of the traffic. It exists only while a race with traffic is loaded.
class aiAmbientAudio : public datBase {
public:
	enum { MaxListeners = 1, NumSounds = 10 };

	aiAmbientAudio();                                    // 0x004F3170
	virtual ~aiAmbientAudio();                           // 0x004F2BB0

	static void Create();                                // 0x004F3240
	static void Destroy();                               // 0x004F2B90

	// The traffic has sounds for one listener only: further ones in the same frame are ignored.
	void SetListener(const Vector3 &camera, const Vector3 &position, const Vector3 &velocity);	// 0x004F2C60

	void Hit(aiAmbientVehicle *vehicle, float impulse);  // 0x004F2D00
	void Reset();                                        // 0x004F2D20
	void Update();                                       // 0x004F2D60
	aiAmbientVehicleSounds *Find(aiObstacle *vehicle);   // 0x004F2CD0, 0 if it has none

	int NumListeners;                                    // +0x004
	aiAmbientListener Listeners[MaxListeners];           // +0x008
	aiAmbientVehicleSounds Sounds[NumSounds];            // +0x030
	sndBank *Bank;                                       // +0x288, never set, as is the next
	sndControl *Background;                              // +0x28C, played while there are few vehicles
	float BackgroundFade;                                // +0x290
	float BackgroundVolume;                              // +0x294
	aiAmbientVehicle *SirenVehicle;                      // +0x298, the nearest one
	mcSirenSound *Siren;                                 // +0x29C
};

extern aiAmbientAudio *AMBIENTAUDIO;                     // 0x0069B788

#endif
