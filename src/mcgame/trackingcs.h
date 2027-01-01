// The camera behind the car as the game uses it. GetClassName is that of camTrackCS, FileIO names the settings. The file name, the class
// name and the other names are ours.
#ifndef MCGAME_TRACKINGCS_H
#define MCGAME_TRACKINGCS_H

#include "cam/trackcs.h"
#include "mcgame/carsim.h"

// SS is for speed sensitive, a guess: from SSSpeedMin to SSSpeedMax the view gets wider and the camera changes its distance.
class mcTrackCS : public camTrackCS {
public:
	mcTrackCS();
	virtual ~mcTrackCS();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual void Reset();
	virtual void Update();

	void SetDistances();                                 // from Offset

	vehCarSim *GetSim() const { return (vehCarSim *)Sim; }
	void SetOffset(Vector3 offset) { Offset = offset; }
	float GetSSFovMin() const { return SSFovMin; }
	float GetSSDistMin() const { return SSDistMin; }
	float GetSSDistMax() const { return SSDistMax; }

	float SSSpeedMin;                                    // +0x214, in m/s
	float SSSpeedMax;                                    // +0x218
	float SSFovMin;                                      // +0x21C
	float SSFovMax;                                      // +0x220
	float SSDistScale;                                   // +0x224, of the distance at SSSpeedMax
	float SSDistMin;                                     // +0x228
	float SSDistMax;                                     // +0x22C
	float SSFilter;                                      // +0x230, how much of the new speed is taken over in a frame
	float SSSpeed;                                       // +0x234
};

#endif
