#ifndef VEHICLE_STUCK_H
#define VEHICLE_STUCK_H

#include "data/fileio.h"
#include "vector/vector3.h"

class phInertialCS;
class vehSim;

// Frees a car that hangs on something. Class, method and member names: vehStuck in OpenMM2, code/midtown2/veh/vehstuck.h (GPL-3.0),
// but for the values of State.
class phImpact;
class phInst;

class vehStuck : public parFileIO {
public:
	enum { STATE_FREE, STATE_IMPACT, STATE_PEGGED, STATE_ROLL, STATE_FLIP };

	vehStuck();
	~vehStuck();

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName() { return "tune/vehicle"; }
	virtual const char *GetClassName() { return "vehStuck"; }
	virtual void Init(vehSim *carSim, const char *name);
	virtual void Update();
	virtual void Reset();
	virtual void Impact(const phImpact *impact, const phInst *other);

	int Pegged();

	int State;
	float StuckTime;
	Vector3 LastImpactPos;
	float TimeThresh;
	float PosThresh;
	float MoveThresh;
	float PosThreshSqr;
	float MoveThreshSqr;
	float Turn;
	float Rotation;
	float Translation;
	phInertialCS *InertialCS;
	vehSim *CarSim;
};

#endif
