#ifndef VEHICLE_AUDIO_H
#define VEHICLE_AUDIO_H

#include "data/fileio.h"

// How a vehicle sounds. The class name is from the exe.
class vehAudio : public parFileIO {
public:
	vehAudio();
	~vehAudio();

	virtual const char *GetDirName() { return "tune/vehicle"; }
	virtual const char *GetClassName() { return "vehAudio"; }
	virtual void Reset() {}
	virtual void Update() {}
};

#endif
