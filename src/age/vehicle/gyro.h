#ifndef VEHICLE_GYRO_H
#define VEHICLE_GYRO_H

#include "data/fileio.h"

class Vector3;
class vehDrivetrain;
class vehSim;

// Turns the car more than its tires would. The class name, Init, Reset and Update are from OpenMM2, code/midtown2/veh/vehgyro.h
// (GPL-3.0); FileIO names the settings. The rest is ours.
class vehGyro : public parFileIO {
public:
	enum { FLAG_1 = 1, FLAG_SPIN = 0x10000, FLAG_DRIFT = 0x20000, FLAG_LEAN = 0x40000 };

	vehGyro();
	~vehGyro();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();                            // empty; that it exists is a guess, for the jump in mcCarGyro::AfterLoad
	virtual const char *GetDirName() { return "tune/vehicle"; }
	virtual const char *GetClassName() { return "vehGyro"; }
	virtual void Init(vehSim *carSim, const char *name);
	virtual void Reset();
	virtual void Update();
	virtual void Virtual2C() {}

	void ApplyTorqueAt(const Vector3 &torque, const Vector3 &arm, float scale);
	void ApplyTorqueAt(const Vector3 &torque, const Vector3 &arm, const Vector3 &axis);
	void ApplyForceAt(const Vector3 &force, const Vector3 &position);

	vehSim *CarSim;
	vehDrivetrain *Drivetrain;
	short PitchSign;
	short RollSign;
	int Flags;
	float Turn;
	float Drift;
	float Spin180;
	float Reverse180;
	float Yaw;
	float Pitch;
	float Roll;
	float Lean;
	float Wheelie;
};

#endif
