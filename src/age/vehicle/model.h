#ifndef VEHICLE_MODEL_H
#define VEHICLE_MODEL_H

#include "data/fileio.h"

// How a vehicle looks. The class name is from the exe.
class vehModel : public parFileIO {
public:
	vehModel();
	~vehModel();

	virtual const char *GetDirName() { return "tune/vehicle"; }
	virtual const char *GetClassName() { return "vehModel"; }
	virtual void Reset() = 0;
	virtual void Update() = 0;
};

#endif
