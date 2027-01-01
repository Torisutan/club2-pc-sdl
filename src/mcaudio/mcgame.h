// The least of the game's players, opponents and options that the audio code needs. mcPlayerManager, mcCar and aiOpponentManager
// are names from the exe's messages; the other names are ours. To be replaced by the real headers.
#ifndef MCAUDIO_MCGAME_H
#define MCAUDIO_MCGAME_H

#include "data/base.h"
#include "vehicle/audio.h"
#include "vehicle/car.h"
#include "vehicle/sim.h"

class mcCarAudio : public vehAudio {
public:
	bool IsInTunnel();
	bool IsMuffled() const { return Unknown1EA; }

	char Unknown00C[0x1DE];
	bool Unknown1EA;                     // +0x1EA, the world gets quieter
};

class mcCarBase {
public:
	virtual ~mcCarBase();

	int Unknown04[15];
};

class mcCar : public mcCarBase, public vehCar {
public:
	mcCarAudio *GetAudio() { return (mcCarAudio *)Audio; }
};

class mcCamera {
public:
	int Unknown00[3];
	Matrix34 Matrix;                     // +0x0C
};

class mcCameraMgr {
public:
	const Matrix34 &GetMatrix() const { return Current->Matrix; }

	int Unknown00[11];
	mcCamera *Current;                   // +0x2C
};

class mcView {
public:
	mcCameraMgr *GetCameras() const { return Cameras; }

	int Unknown00[3];
	mcCameraMgr *Cameras;                // +0x0C
};

// The lines of text on a player's screen.
class hudSplashMgr {
public:
	enum { SONG_NAME = 22 };

	void SetText(int line, const wchar_t *text);
	void Start(int line);
};

class mcHud {
public:
	int Unknown00[15];
	hudSplashMgr *Splash;                   // +0x3C
};

// Someone who drives a car.
class mcRacer {
public:
	virtual ~mcRacer();

	const Matrix34 &GetMatrix();
	const Vector3 &GetPosition() { return GetMatrix().d; }

	mcCar *GetCar() const { return Car; }

	int Unknown04[3];
	mcCar *Car;                          // +0x10
};

class mcPlayer : public mcRacer {
public:
	mcView *GetView() const { return View; }
	mcHud *GetHud() const { return Hud; }
	const Matrix34 &GetCameraMatrix() const { return View->Cameras->Current->Matrix; }

	int Unknown14[14];
	mcView *View;                        // +0x4C
	mcHud *Hud;                          // +0x50
};

class mcPlayerManager : public datBase {
public:
	enum { MaxPlayers = 8 };

	mcPlayer *GetPlayer(int index);
	bool IsValid(int index) { return Players[index] != 0; }

	int Unknown04;                       // +0x04
	mcPlayer *Players[MaxPlayers];        // +0x08
	int NumPlayers;                      // +0x28
};

extern mcPlayerManager *PLAYERMGR;

// An opponent driven by the computer.
class aiDriver {
public:
	virtual ~aiDriver();

	int Unknown04[2];
};

class aiOpponent : public aiDriver, public mcRacer {
public:
	mcRacer *GetRacer() { return this; }

	int Unknown20[259];
};

class aiOpponentManager {
public:
	int GetNumOpponents() const { return NumOpponents; }
	aiOpponent *GetOpponent(int index) { return &Opponents[index]; }

	int NumOpponents;                    // +0x00
	int Unknown04;                       // +0x04
	aiOpponent *Opponents;               // +0x08
};

extern aiOpponentManager *OPPONENTMGR;

// What the options file of the PC version holds.
class mcPCOptions {
public:
	const char *GetAudioDriver() const;

	char Unknown00[0x71];
	bool AudioDriverChanged;             // +0x71
};

extern mcPCOptions PCOptions;

extern bool AllCitiesOpen;              // 0x006C2C67, the meaning is a guess

#endif
