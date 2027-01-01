#ifndef VEHICLE_AUTOMGR_H
#define VEHICLE_AUTOMGR_H

#include "core/output.h"
#include "vehicle/manager.h"

class vehAutoCar;
class vehAero;
class vehAxle;
class vehDriver;
class vehDrivetrain;
class vehEngine;
class vehFeedback;
class vehGyro;
class vehInput;
class vehSim;
class vehSplash;
class vehStuck;
class vehSuspension;
class vehTransmission;
class vehWheel;

// Updates the parts of all cars, one kind of part after the other. The class name and DelElement are from the exe, the other names
// are ours.
class vehAutoMgr : public vehManager {
public:
	vehAutoMgr(int maxCars);
	~vehAutoMgr();

	virtual void Add(vehAutoCar *car);
	virtual void Remove(vehAutoCar *car);
	virtual void Reset();
	virtual void Update();

protected:
	template <class T> int DelElement(T **list, int &count, T *element);

	int CarCount;
	vehAutoCar **Cars;
	int SimCount;
	vehSim **Sims;
	int EngineCount;
	vehEngine **Engines;
	int AeroCount;
	vehAero **Aeros;
	int FluidCount;
	vehSplash **Fluids;
	int TransmissionCount;
	vehTransmission **Transmissions;
	int DrivetrainCount;
	vehDrivetrain **Drivetrains;
	int WheelCount;
	vehWheel **Wheels;
	int SuspensionCount;
	vehSuspension **Suspensions;
	int AxleCount;
	vehAxle **Axles;
	int StuckCount;
	vehStuck **Stucks;
	int GyroCount;
	vehGyro **Gyros;
	int InputCount;
	vehInput **Inputs;
	int FeedbackCount;
	vehFeedback **Feedbacks;
	int DriverCount;
	vehDriver **Drivers;
	int MaxCars;
};

// 0x0056C1B0 for every type: LINK merges the identical functions. match.py cannot check a template, the bytes were compared by hand.
template <class T> int vehAutoMgr::DelElement(T **list, int &count, T *element)
{
	int index = -1;
	int i;
	for (i = 0; i < count; i++) {
		if (list[i] == element) {
			index = i;
			break;
		}
	}
	if (index >= 0) {
		for (i = index + 1; i < count; i++)
			list[i - 1] = list[i];
		count--;
	} else
		Warningf("vehAutoMgr::DelElement(list=0x%x, num=%d, element=0x%x)", list, count, element);
	return index;
}

#endif
