#ifndef VEHICLE_AERO_H
#define VEHICLE_AERO_H

#include "data/base.h"
#include "vector/vector3.h"

class datParser;
class vehChassis;

// The air: it damps the rotation of the car, brakes it and presses it down. Class, method and member names: vehAero in OpenMM2,
// code/midtown2/veh/vehaero.h (GPL-3.0). Init and Scale are our names.
class vehAero : public datBase {
public:
	vehAero();
	~vehAero();

	virtual void Init(vehChassis *carSim);
	virtual void Reset();
	virtual void Update();
	virtual void FileIO(datParser &parser);

	float Scale;
	int EnableAero;
	vehChassis *CarSim;
	Vector3 AngCDamp;    // constant,
	Vector3 AngVelDamp;  // with the speed of the rotation
	Vector3 AngVel2Damp; // and with its square
	float Drag;
	float Down;
};

#endif
