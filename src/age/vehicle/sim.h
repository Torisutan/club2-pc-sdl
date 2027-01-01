#ifndef VEHICLE_SIM_H
#define VEHICLE_SIM_H

#include "data/fileio.h"
#include "ph/collider.h"
#include "vector/matrix34.h"

class vehAero;
class vehAxle;
class vehDrivetrain;
class vehEngine;
class vehSplash;
class vehSuspension;
class vehTransmission;
class vehWheel;

// The class name is from the exe (GetClassName). FileIO of vehChassis names the parts, CenterOfMass and ModelOffset; the other names
// are ours. The file name is ours too.
class vehSim : public parFileIO {
public:
	vehSim();
	~vehSim();

	virtual const char *GetClassName() { return "vehSim"; }
	virtual void Reset();
	virtual void Update();
	virtual void UpdateForces();
	virtual void UpdateInputs() {}
	virtual void ApplyPush();
	virtual void ProbeGround() {}
	virtual void Virtual38() {}
	virtual void Virtual3C() {}
	virtual int OnGround() { return 0; }

	void SetResetPosition(const Vector3 &position);
	void SetResetRotation(const Vector3 &rotation);
	void UpdateInstMatrix();
	void SetInstMatrix(const Matrix34 &matrix);

	const Matrix34 &GetMatrix() const { return Collider->Inst->Matrix; }
	void SetMatrix(const Matrix34 &matrix) { Collider->InertialCS->SetMatrix(matrix); }	// not inlined at 0x004686C0
	phInst *GetInst() const { return Collider->Inst; }
	phInertialCS *GetICS() const { return Collider->InertialCS; }
	phBound *GetBound() const { return Collider->Bound; }
	float GetSteering() const { return Steering; } // our names
	float GetSpeed() const { return Speed; }
	float GetGroundContact() { return (float)OnGround() / WheelCount; }
	int AllOnGround() { return OnGround() / WheelCount; }

	vehAero *Aero;
	vehSplash *Fluid;
	vehEngine *Engine;
	vehTransmission *Transmission;
	int WheelCount;
	vehWheel *Wheels;
	int DrivetrainCount;
	vehDrivetrain *Drivetrains;
	int AxleCount;
	vehAxle *Axles;
	int SuspensionCount;
	vehSuspension *Suspensions;
	Vector3 Unknown3C;
	Vector3 Unknown48;
	Vector3 ModelOffset;
	Vector3 CenterOfMass;
	phCollider *Collider;
	float Steering;
	float Throttle;
	float Brakes;
	float Handbrake;
	Vector3 ResetPosition;
	Vector3 ResetRotation;
	Vector3 ResetVelocity;
	Vector3 ResetAngVelocity;
	float Speed;
};

int CountPivots(const char *baseName, const char *pivotName, int max);

#endif
