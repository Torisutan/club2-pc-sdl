// Names: camAppCS in OpenMM2, code/midtown2/cam/camappcs.h (GPL-3.0), the Midtown Madness 2 linker map and the names of the values in the exe.
#ifndef CAM_APPCS_H
#define CAM_APPCS_H

#include "cam/basecs.h"

// Goes smoothly towards Goal.
class camAppCS : public camBaseCS {
public:
	camAppCS();
	~camAppCS();

	virtual void FileIO(datParser &parser);

	float GetMaxDist() const { return MaxDist; }         // our names
	float GetMinDist() const { return MinDist; }

	Vector3 TrackTo;                                     // +0x88
	int ApproachOn;                                      // +0x94
	int AppAppOn;                                        // +0x98
	float AppRot;                                        // +0x9C
	float AppXRot;                                       // +0xA0
	float AppYPos;                                       // +0xA4
	float AppXZPos;                                      // +0xA8
	float AppApp;                                        // +0xAC
	float AppRotMin;                                     // +0xB0
	float AppPosMin;                                     // +0xB4
	float LookAbove;                                     // +0xB8
	int Resetting;                                       // +0xBC, our name
	float MaxDist;                                       // +0xC0
	float MinDist;                                       // +0xC4
	float LookAt;                                        // +0xC8
	Vector3 LookAtPosition;                              // +0xCC, TrackTo in the world. This and the next names are ours.
	Vector3 RotateRate;                                  // +0xD8
	Vector3 PositionRate;                                // +0xE4

protected:
	void UpdateApproach();
	int DApproach(float &value, float goal, float minimum, float maximum, float &rate, float speed);
	void UpdateMaxDist();
	void ApproachIt();
};

#endif
