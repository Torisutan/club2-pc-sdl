// What a race knows of each player. The file name is ours: the original is not known.
#include <string.h>
#include "core/output.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"
#include "mcgame/options.h"
#include "mcgame/playercamera.h"


// 0x005406D0
mcCameraChoice::mcCameraChoice()
{
	Camera = mcPlayerCamera::CAMERA_CHASE2;
}

// 0x005406E0
mcRaceConfig::Player::Player()
{
	Car = 1;
	Unknown08 = 0;
	Unknown0C = 1;
	Unknown10 = 0;
	Controller = 0;
	Unknown18 = -1;
	View = 0;
	Unknown20 = -1;
	Paint = 0;
	Unknown2C = false;
}

// 0x00540710
bool mcRaceConfig::Player::FUN_00540710()
{
	return Unknown2C;
}

// 0x00540720
void mcRaceConfig::Player::SetCar(const char *name)
{
	for (int i = 0; i < NUM_CARS; i++)
		if (stricmp(CarNames[i], name) == 0) {
			Car = i;
			PaintedCar = i;
			return;
		}
	Quitf("Unrecognized car: %s", name);
}

// 0x00540770
int mcRaceConfig::Player::GetControllerConfig()
{
	return Options.ControllerConfig[Unknown20];
}

// 0x00540780
int mcRaceConfig::Player::GetFeedbackType()
{
	return Options.Vibration[Unknown20];
}

// 0x00540790
int mcRaceConfig::Player::GetCinematicCamera()
{
	return Options.CinematicCamera[Unknown20];
}

// 0x005407A0
int mcRaceConfig::Player::GetMirrorType()
{
	return Options.Mirror[Unknown20];
}

// 0x005407B0
int mcRaceConfig::Player::GetMapRotation()
{
	return Options.MapRotation[Unknown20];
}

// 0x005407C0
int mcRaceConfig::Player::GetIconTransparency()
{
	return Options.IconTransparency[Unknown20];
}

// 0x005407D0
int mcRaceConfig::Player::GetSpeedometer()
{
	return Options.Speedometer[Unknown20];
}

// LINK merged what follows with functions of other files.
// 0x005D8290
int mcCameraChoice::Get()
{
	return Camera;
}

// 0x005D82B0
void mcCameraChoice::Set(int camera)
{
	Camera = camera;
}
