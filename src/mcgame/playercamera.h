// The file name is playercamera.c. The names are ours. Only what other files use is declared.
#ifndef MCGAME_PLAYERCAMERA_H
#define MCGAME_PLAYERCAMERA_H

#include "cam/basecs.h"
#include "cam/viewcs.h"

class camCarCS;
class camTrackCS;
class camTransitionCS;
class mcCinematicCS;
class mcPlayer;
class mcReplayCam;
class mcWipeoutCS;

// The camera that a player of this machine has chosen: it outlives the race.
class mcCameraChoice {
public:
	mcCameraChoice();                                    // 0x005406D0

	int Get();                                           // 0x005D8290, merged by LINK with sndSong::GetStatus
	void Set(int camera);                                // 0x005D82B0, with sndSong::SetStatus

	int Camera;                                          // an index of mcPlayerCamera::Cameras
};

// By mcRaceConfig::Player::Unknown20. Only one fits here.
extern mcCameraChoice CameraChoices[];                   // 0x006C32C4

// The cameras of a player, and which of them is used.
class mcPlayerCamera {
public:
	enum { CAMERA_POV, CAMERA_CHASE1, CAMERA_CHASE2, CAMERA_CHASE3, CAMERA_CHASE4, NUM_CAMERAS };

	mcPlayerCamera(int index, mcPlayer *player, const char *carName);
	virtual ~mcPlayerCamera();

	void UpdateCar();                                    // what the state of the car means for the camera
	void Update();
	void UpdatePaused();
	void SetPreRaceCamera(camBaseCS *camera);
	void SetView();
	void Reset();
	void UpdateInput();

	void GoToCurrent(int type, float time);              // moves to the camera that the player has chosen, types as in camViewCS::NewCam

	const Matrix34 &GetMatrix() const { return View->Current->Camera; }

private:
	void InitViewport();
	void SetCamera(int camera);
	void SetCinematic(bool on);
	void SetCinematicShot(bool on, int shot);
	void LookBack(bool on);
	void SetReplayCamera(bool on);

public:
	mcPlayer *Player;                                    // +0x04
	gfxViewport *Viewport;                               // +0x08
	camViewCS *View;                                     // +0x0C
	camTransitionCS *Transition;                         // +0x10
	camBaseCS *PreRaceCamera;                            // +0x14
	camCarCS *Cameras[NUM_CAMERAS];                      // +0x18, all but the first are camTrackCS
	camTrackCS *ReverseCamera;                           // +0x2C, looks back from the front of the car
	mcWipeoutCS *WipeoutCamera;                          // +0x30
	mcReplayCam *ReplayCamera;                           // +0x34
	int Current;                                         // +0x38, the one of Cameras that the player has chosen
	mcCinematicCS *CinematicCamera;                      // +0x3C
	bool UseCinematicCamera;                             // +0x40, the option of the player
	int Index;                                           // +0x44
};

#endif
