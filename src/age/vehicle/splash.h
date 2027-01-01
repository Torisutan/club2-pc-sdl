#ifndef VEHICLE_SPLASH_H
#define VEHICLE_SPLASH_H

#include "data/base.h"
#include "vector/vector3.h"

class datParser;
class vehSim;

// A car in the water: a grid of points that float and are braked. Class and some method names: vehSplash in OpenMM2,
// code/midtown2/veh/vehsplash.h (GPL-3.0). The names of IsActive and of the members that FileIO does not name are ours.
class vehSplash : public datBase {
public:
	enum { FLAG_ACTIVE = 1 };

	vehSplash();
	~vehSplash();

	virtual void Reset();
	virtual void Update();
	virtual void Activate();
	virtual void Deactivate();
	virtual void FileIO(datParser &parser);

	void Init(vehSim *carSim, const Vector3 &min, const Vector3 &max);
	bool IsActive() const;

	int Flags;
	float WaterLevel;
	float Current;
	Vector3 WaterVelocity;
	vehSim *CarSim;
	float Buoyancy;
	float Damp;
	Vector3 Points[4][4][4];
};

#endif
