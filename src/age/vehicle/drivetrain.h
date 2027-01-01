#ifndef VEHICLE_DRIVETRAIN_H
#define VEHICLE_DRIVETRAIN_H

#include "data/base.h"

class datParser;
class vehSim;
class vehEngine;
class vehTransmission;
class vehWheel;

class vehDrivetrain : public datBase {
public:
	enum { MaxWheels = 6 };

	vehDrivetrain();
	~vehDrivetrain();

	void Init(vehSim *carSim, vehTransmission *transmission, vehEngine *engine);
	void Reset();
	void Attach();
	void Detach();
	int AddWheel(vehWheel *wheel);
	void Update();
	void FileIO(datParser &parser);

	vehSim *CarSim;
	vehEngine *Engine;
	vehTransmission *Transmission;
	int WheelCount;
	vehWheel *Wheels[MaxWheels];
	float AngVelocity;
	float DiffRatio;
	float AngInertia;
	float BrakeDynamicCoef;
	float BrakeStaticCoef;

private:
	static float diffRatioMax;
	static float diffRatioMaxHighSpeed;
	static float diffRatioHighSpeedLevel;
	static float invHighSpeedLevel;
};

#endif
