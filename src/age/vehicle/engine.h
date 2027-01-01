#ifndef VEHICLE_ENGINE_H
#define VEHICLE_ENGINE_H

#include "data/base.h"
#include "vector/matrix34.h"

class datParser;
class phInertialCS;
class vehSim;
class vehDrivetrain;
class vehTransmission;

// Speeds are in radians per second, RPMs in turns per minute. The order of the members is mostly that of vehEngine in OpenMM2,
// code/midtown2/veh/vehengine.h (GPL-3.0). FileIO names those from MaxHorsePower to AngInertia, except TorqueScale and Unknown1C.
class vehEngine : public datBase {
public:
	vehEngine();
	~vehEngine();

	virtual void Reset();
	virtual void Update();
	virtual void FileIO(datParser &parser);

	void Init(vehSim *carSim, const char *baseName, const char *pivotName);
	void ComputeConstants();
	float GetHorsePower();
	float CalcTorqueAtFullThrottle(float speed);
	float CalcPowerAtFullThrottle(float speed) { return CalcTorqueAtFullThrottle(speed) * speed; } // our name
	float CalcTorqueAtZeroThrottle();
	void StartBoost(float duration);
	void StopBoost();

	float MaxHorsePower;
	float IdleRPM;
	float OptRPM;
	float MaxRPM;
	float GCL;
	float TorqueScale;
	float Unknown1C;
	float BoostDuration;
	float BoostHP;
	float GearChangeThrottle;
	float AngInertia;
	float MaxSpeed;
	float OptSpeed;
	float IdleSpeed;
	float Unknown3C;
	float HighSpeedCoef; // scales the torque curve above OptSpeed
	float TorqueCoef;
	float sq5add1; // half of sqrt(5) + 1
	float sq5min1; // half of sqrt(5) - 1
	float GCLTimer; // seconds until the gear change is over
	short WaitingOnGCL;
	short Disabled; // the engine stands still
	float ThrottleInput;
	float BoostTimer;
	float Speed;
	float CurrentRPM;
	float CurrentHP;
	float Torque;
	float OptTorque;
	Matrix34 *EngineVisualMatrixRef;
	Matrix34 *EngineVisualMatrixPtr;
	float VisualAngle;
	vehDrivetrain *Drivetrain;
	vehTransmission *Transmission;
	phInertialCS *InertialCS;
	const Matrix34 *BodyMatrix;
};

#endif
