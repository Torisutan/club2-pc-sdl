#ifndef VEHICLE_AUTOCAR_H
#define VEHICLE_AUTOCAR_H

#include "vehicle/car.h"

class vehDriver;
class vehGyro;
class vehStuck;

// A car, with the parts that a car has and other vehicles do not. The names are ours, after vehAutoMgr.
class vehAutoCar : public vehCar {
public:
	vehAutoCar();
	~vehAutoCar();

	virtual void Reset();
	virtual void Update() {}

	vehDriver *Driver;                                   // +0x1C
	vehStuck *Stuck;                                     // +0x20
	vehGyro *Gyro;                                       // +0x24
};

#endif
