#ifndef VEHICLE_CHASSIS_H
#define VEHICLE_CHASSIS_H

#include "vehicle/sim.h"

// A car on wheels. The class name and MakeCollider are from a message of the exe, FileIO names the settings, and the pivots of the
// model name the wheels, arms, shocks and shafts. The names of the other methods and members are ours.
class vehChassis : public vehSim {
public:
	enum { DRIVETRAIN_REAR, DRIVETRAIN_FRONT, DRIVETRAIN_ALL };
	enum { MaxWheels = 6 };

	vehChassis();
	~vehChassis();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual const char *GetDirName() { return "tune/vehicle"; }
	virtual const char *GetClassName() { return "vehCarSim"; }
	virtual void Reset();
	virtual void Update();
	virtual void UpdateForces();
	virtual void UpdateInputs();
	virtual void ApplyPush();
	virtual void ProbeGround();
	virtual int OnGround();
	virtual void MakeCollider(const char *name, phInst *inst);
	virtual void MakeAero(const char *name);
	virtual void MakeFluid(const char *name);
	virtual void MakeEngine(const char *name);
	virtual void MakeTransmission(const char *name);
	virtual void MakeWheels(const char *name);
	virtual void MakeDrivetrains(const char *name);
	virtual void MakeAxles(const char *name);
	virtual void MakeSuspensions(const char *name);

	void Init(const char *name);
	void ConnectDrivetrains();
	int BottomedOut();

	int ProbeFlags;
	float Mass;
	Vector3 Size;
	Vector3 InertiaBox;
	float BoundFriction;
	float BoundElasticity;
	float BoundGravity;
	float AirGravity;
	int DrivetrainType;
	vehDrivetrain *Freetrain; // the wheels that the engine does not drive
	vehWheel *WheelFrontLeft;
	vehWheel *WheelBackLeft;
	vehWheel *WheelFrontRight;
	vehWheel *WheelBackRight;
	vehWheel *WheelExtraLeft;
	vehWheel *WheelExtraRight;
	vehAxle *AxleFront;
	vehAxle *AxleBack;
	vehSuspension *ShaftBackLeft;
	vehSuspension *ShaftBackRight;
	vehSuspension *ArmFrontLeft;
	vehSuspension *ArmFrontRight;
	vehSuspension *ArmBackLeft;
	vehSuspension *ArmBackRight;
	vehSuspension *ShockFrontLeft;
	vehSuspension *ShockFrontRight;
	vehSuspension *ShockBackLeft;
	vehSuspension *ShockBackRight;
	Vector3 ProbeCenter; // the sphere around the probes of all wheels
	float ProbeRadius;
	Vector3 ProbeExtent; // half the size of the box around them
	bool HoldStill;

	static bool UpdatePushes; // move the car out of what it hit in UpdateForces
};

#endif
