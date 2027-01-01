#ifndef VEHICLE_AXLE_H
#define VEHICLE_AXLE_H

#include "data/base.h"
#include "vector/matrix34.h"

class datParser;
class vehSim;
class vehWheel;

class vehAxle : public datBase {
public:
	vehAxle();
	~vehAxle();

	virtual void Init(vehSim *carSim, const char *baseName, const char *pivotName, vehWheel *left, vehWheel *right);
	virtual void Reset() {}
	virtual void Update();
	virtual void FileIO(datParser &parser);

	void ComputeConstants();

	Matrix34 *AxlePivot;
	Matrix34 AxleMatrix;
	float TorqueCoef;
	float DampCoef;
	vehSim *CarSim;
	vehWheel *LeftWheel;
	vehWheel *RightWheel;
	float InvHalfWidth;
	float InvLength;
	float ScaledTorqueCoef;
	float ScaledDampCoef;
};

#endif
