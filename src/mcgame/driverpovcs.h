// The camera of the driver as the game uses it. GetClassName is that of camPovCS, FileIO names the settings. The file name, the class
// name and the other names are ours.
#ifndef MCGAME_DRIVERPOVCS_H
#define MCGAME_DRIVERPOVCS_H

#include "cam/povcs.h"
#include "mcgame/carsim.h"

// On a wheelie it stays level with the ground.
class mcPovCS : public camPovCS {
public:
	mcPovCS();
	virtual ~mcPovCS();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual void Reset();
	virtual void Update();

	vehCarSim *GetSim() const { return (vehCarSim *)Sim; }

	float PitchFactor;                                   // +0x144, how much of the pitch of the car is taken away
	float PitchRate;                                     // +0x148
	float NormalFOV;                                     // +0x14C, CameraFOV without a turbo
};

#endif
