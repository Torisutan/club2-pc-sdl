// #line gives an allocation its original line number, which the exe holds.
#include "automgr.h"
#include "aero.h"
#include "autocar.h"
#include "axle.h"
#include "driver.h"
#include "drivetrain.h"
#include "engine.h"
#include "feedback.h"
#include "gyro.h"
#include "input.h"
#include "sim.h"
#include "splash.h"
#include "stuck.h"
#include "suspension.h"
#include "transmission.h"
#include "wheel.h"
#include "core/new.h"


// 0x0056BC90
vehAutoMgr::vehAutoMgr(int maxCars)
{
	int i;
	MaxCars = maxCars;

#line 60
	CarCount = 0;
	Cars = NEW vehAutoCar *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Cars[i] = 0;

#line 64
	SimCount = 0;
	Sims = NEW vehSim *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Sims[i] = 0;

#line 67
	EngineCount = 0;
	Engines = NEW vehEngine *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Engines[i] = 0;

#line 70
	TransmissionCount = 0;
	Transmissions = NEW vehTransmission *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Transmissions[i] = 0;

#line 73
	AeroCount = 0;
	Aeros = NEW vehAero *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Aeros[i] = 0;

#line 76
	FluidCount = 0;
	Fluids = NEW vehSplash *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Fluids[i] = 0;

#line 79
	DrivetrainCount = 0;
	Drivetrains = NEW vehDrivetrain *[MaxCars * 2];
	for (i = 0; i < MaxCars * 2; i++)
		Drivetrains[i] = 0;

#line 82
	WheelCount = 0;
	Wheels = NEW vehWheel *[MaxCars * 4];
	for (i = 0; i < MaxCars * 4; i++)
		Wheels[i] = 0;

#line 85
	SuspensionCount = 0;
	Suspensions = NEW vehSuspension *[MaxCars * 8];
	for (i = 0; i < MaxCars * 8; i++)
		Suspensions[i] = 0;

#line 88
	AxleCount = 0;
	Axles = NEW vehAxle *[MaxCars * 2];
	for (i = 0; i < MaxCars * 2; i++)
		Axles[i] = 0;

#line 93
	InputCount = 0;
	Inputs = NEW vehInput *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Inputs[i] = 0;

#line 96
	StuckCount = 0;
	Stucks = NEW vehStuck *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Stucks[i] = 0;

#line 99
	GyroCount = 0;
	Gyros = NEW vehGyro *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Gyros[i] = 0;

#line 102
	FeedbackCount = 0;
	Feedbacks = NEW vehFeedback *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Feedbacks[i] = 0;

#line 105
	DriverCount = 0;
	Drivers = NEW vehDriver *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Drivers[i] = 0;
}

// 0x0056C000
vehAutoMgr::~vehAutoMgr()
{
}

// 0x0056C010
void vehAutoMgr::Add(vehAutoCar *car)
{
	int i;
	vehSim *sim = car->Sim;
	Cars[CarCount++] = car;
	Sims[SimCount++] = sim;
	Engines[EngineCount++] = sim->Engine;
	Transmissions[TransmissionCount++] = sim->Transmission;
	Aeros[AeroCount++] = sim->Aero;
	Fluids[FluidCount++] = sim->Fluid;
	for (i = 0; i < sim->DrivetrainCount; i++)
		Drivetrains[DrivetrainCount++] = &sim->Drivetrains[i];
	for (i = 0; i < sim->WheelCount; i++)
		Wheels[WheelCount++] = &sim->Wheels[i];
	for (i = 0; i < sim->AxleCount; i++)
		Axles[AxleCount++] = &sim->Axles[i];
	for (i = 0; i < sim->SuspensionCount; i++)
		Suspensions[SuspensionCount++] = &sim->Suspensions[i];
	if (car->Gyro)
		Gyros[GyroCount++] = car->Gyro;
	if (car->Stuck)
		Stucks[StuckCount++] = car->Stuck;
	if (car->Feedback)
		Feedbacks[FeedbackCount++] = car->Feedback;
	if (car->Input)
		Inputs[InputCount++] = car->Input;
	if (car->Driver)
		Drivers[DriverCount++] = car->Driver;
}

// 0x0056C220
void vehAutoMgr::Remove(vehAutoCar *car)
{
	int i;
	vehSim *sim = car->Sim;
	DelElement(Cars, CarCount, car);
	DelElement(Sims, SimCount, sim);
	DelElement(Engines, EngineCount, sim->Engine);
	DelElement(Transmissions, TransmissionCount, sim->Transmission);
	DelElement(Aeros, AeroCount, sim->Aero);
	DelElement(Fluids, FluidCount, sim->Fluid);
	for (i = 0; i < sim->DrivetrainCount; i++)
		DelElement(Drivetrains, DrivetrainCount, &sim->Drivetrains[i]);
	for (i = 0; i < sim->WheelCount; i++)
		DelElement(Wheels, WheelCount, &sim->Wheels[i]);
	for (i = 0; i < sim->AxleCount; i++)
		DelElement(Axles, AxleCount, &sim->Axles[i]);
	for (i = 0; i < sim->SuspensionCount; i++)
		DelElement(Suspensions, SuspensionCount, &sim->Suspensions[i]);
	if (car->Gyro)
		DelElement(Gyros, GyroCount, car->Gyro);
	if (car->Stuck)
		DelElement(Stucks, StuckCount, car->Stuck);
	if (car->Feedback)
		DelElement(Feedbacks, FeedbackCount, car->Feedback);
	if (car->Input)
		DelElement(Inputs, InputCount, car->Input);
	if (car->Driver)
		DelElement(Drivers, DriverCount, car->Driver);
}

// 0x0056C3E0
void vehAutoMgr::Reset()
{
	int i;
	for (i = 0; i < InputCount; i++)
		Inputs[i]->Reset();
	for (i = 0; i < SimCount; i++)
		Sims[i]->Reset();
	for (i = 0; i < EngineCount; i++)
		Engines[i]->Reset();
	for (i = 0; i < TransmissionCount; i++)
		Transmissions[i]->Reset();
	for (i = 0; i < AeroCount; i++)
		Aeros[i]->Reset();
	for (i = 0; i < FluidCount; i++)
		Fluids[i]->Reset();
	for (i = 0; i < DrivetrainCount; i++)
		Drivetrains[i]->Reset();
	for (i = 0; i < WheelCount; i++)
		Wheels[i]->Reset();
	for (i = 0; i < AxleCount; i++)
		Axles[i]->Reset();
	for (i = 0; i < SuspensionCount; i++)
		Suspensions[i]->Reset();
	for (i = 0; i < GyroCount; i++)
		Gyros[i]->Reset();
	for (i = 0; i < StuckCount; i++)
		Stucks[i]->Reset();
	for (i = 0; i < DriverCount; i++)
		Drivers[i]->Reset();
	for (i = 0; i < CarCount; i++)
		Cars[i]->Reset();
}

// 0x0056C5B0
void vehAutoMgr::Update()
{
	int i;
	for (i = 0; i < InputCount; i++)
		Inputs[i]->Update();
	for (i = 0; i < SimCount; i++)
		Sims[i]->UpdateInputs();
	for (i = 0; i < EngineCount; i++)
		Engines[i]->Update();
	for (i = 0; i < TransmissionCount; i++)
		Transmissions[i]->Update();
	for (i = 0; i < AeroCount; i++)
		Aeros[i]->Update();
	for (i = 0; i < FluidCount; i++)
		Fluids[i]->Update();
	for (i = 0; i < WheelCount; i++)
		Wheels[i]->FUN_0056d870();
	for (i = 0; i < SimCount; i++)
		Sims[i]->ProbeGround();
	for (i = 0; i < DrivetrainCount; i++)
		Drivetrains[i]->Update();
	for (i = 0; i < WheelCount; i++)
		Wheels[i]->Update();
	for (i = 0; i < AxleCount; i++)
		Axles[i]->Update();
	for (i = 0; i < SuspensionCount; i++)
		Suspensions[i]->Update();
	for (i = 0; i < SimCount; i++)
		Sims[i]->ApplyPush();
	for (i = 0; i < GyroCount; i++)
		Gyros[i]->Update();
	for (i = 0; i < StuckCount; i++)
		Stucks[i]->Update();
	for (i = 0; i < FeedbackCount; i++) {
		if (Feedbacks[i])
			Feedbacks[i]->Update();
	}
	for (i = 0; i < DriverCount; i++)
		Drivers[i]->Update();
	for (i = 0; i < CarCount; i++)
		Cars[i]->Update();
}
