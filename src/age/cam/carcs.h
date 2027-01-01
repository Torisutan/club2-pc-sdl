// Names: camCarCS in OpenMM2, code/midtown2/cam/camcarcs.h (GPL-3.0), the Midtown Madness 2 linker map and the names of the values in the exe.
#ifndef CAM_CARCS_H
#define CAM_CARCS_H

#include "cam/appcs.h"

class vehSim;

// The base of the cameras that follow a car.
class camCarCS : public camAppCS {
public:
	camCarCS();
	~camCarCS();

	virtual void UpdateJolt();                           // our name

	void Init(vehSim *sim, const char *name);
	void StartJolt();                                    // our name

	vehSim *Sim;                                         // +0xF0, our name
	int ReverseOn;                                       // +0xF4, -1 looks back
	float JoltAmplitude;                                 // +0xF8
	float JoltDuration;                                  // +0xFC
	float JoltTime;                                      // +0x100, what is left of it. Our name.
};

#endif
