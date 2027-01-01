#ifndef VEHICLE_TRANSMISSION_H
#define VEHICLE_TRANSMISSION_H

#include "data/base.h"

class datParser;
class vehDrivetrain;
class vehEngine;
class vehSim;

class vehTransmission : public datBase {
public:
	enum { GEAR_REVERSE, GEAR_NEUTRAL, GEAR_FIRST, MaxGears = 8 };
	enum { MODE_MANUAL, MODE_AUTOMATIC };

	vehTransmission();
	~vehTransmission();

	virtual void Reset();
	virtual void Update();
	virtual void FileIO(datParser &parser);

	void Init(vehSim *carSim); // empty, merged with others at 0x004069C0. Our name.
	void ComputeConstants();
	int Upshift();
	int Downshift();
	void SetReverse();
	void SetNeutral();
	void SetForward();
	int SetCurrentGear(int gear);
	void FUN_005677e0(int direction);
	float GetRatio() const { return Mode ? AutoRatios[CurrentGear] : ManualRatios[CurrentGear]; }

	vehEngine *Engine;
	vehDrivetrain *Drivetrain;
	int ShiftDirection; // 1 up, -1 down, 0 when the engine is done with the shift
	float GearTime;     // seconds since the last gear change
	int Mode;
	int CurrentGear;
	float ManualRatios[MaxGears];
	int ManualNumGears;
	int AutoNumGears;
	float AutoRatios[MaxGears];
	float UpshiftRPM[MaxGears];
	float DownshiftMinRPM[MaxGears]; // with the throttle on
	float DownshiftMaxRPM[MaxGears]; // with the throttle off
	float GearChangeTime;
	float Reverse; // Reverse, Low and High are speeds in miles per hour
	float Low;
	float High;
	float UpshiftBias;
	float DownshiftBiasMin;
	float DownshiftBiasMax;
	int MaxDownshifts;
	float GearBias;
	bool Disengaged;

private:
	float GearRatioFromMPH(float mph);
};

#endif
