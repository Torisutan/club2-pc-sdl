// Names: camPovCS in OpenMM2, code/midtown2/cam/campovcs.h (GPL-3.0), the Midtown Madness 2 linker map and the names of the values in the exe.
#ifndef CAM_POVCS_H
#define CAM_POVCS_H

#include "cam/carcs.h"

// The camera of the driver.
class camPovCS : public camCarCS {
public:
	camPovCS();
	~camPovCS();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual const char *GetClassName() { return "camPovCS"; }
	virtual void Reset();
	virtual void Update();

	int Unknown104;                                      // +0x104
	Vector3 Offset;                                      // +0x108
	Vector3 ReverseOffset;                               // +0x114
	float POVJitterAmp;                                  // +0x120
	Vector3 LastPosition;                                // +0x124, our name
	float Angle;                                         // +0x130
	float Pitch;                                         // +0x134
	float Yaw;                                           // +0x138, takes the place of Angle if it is not 0
	float CollideRadius;                                 // +0x13C
	int CollideFlags;                                    // +0x140, the kinds of instances. Our name.

private:
	void UpdatePOV();                                    // our name
};

#endif
