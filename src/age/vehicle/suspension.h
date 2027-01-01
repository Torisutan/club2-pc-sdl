#ifndef VEHICLE_SUSPENSION_H
#define VEHICLE_SUSPENSION_H

#include "data/base.h"
#include "vector/matrix34.h"

class datParser;
class vehSim;
class vehWheel;

class vehSuspension : public datBase {
public:
	vehSuspension();
	~vehSuspension();

	virtual void Init(vehSim *carSim, const char *baseName, const char *pivotName, vehWheel *wheel);
	virtual void Reset() {}
	virtual void Update();
	virtual void FileIO(datParser &parser);

	vehSim *CarSim;
	Matrix34 *SuspensionPivot;
	Matrix34 SuspensionMatrix;
	vehWheel *Wheel;
	float InvLength;
	int Mode;
};

#endif
