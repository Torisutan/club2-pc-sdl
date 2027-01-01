#include "autocar.h"
#include "driver.h"
#include "gyro.h"
#include "input.h"
#include "damage.h"
#include "sim.h"
#include "stuck.h"


// 0x0056C820
vehAutoCar::vehAutoCar()
{
	Stuck = 0;
	Gyro = 0;
	Driver = 0;
}

// 0x0056C840
vehAutoCar::~vehAutoCar()
{
	delete Stuck;
	delete Gyro;
	delete Driver;
}

// 0x0056C880
void vehAutoCar::Reset()
{
	if (Input)
		Input->Reset();
	if (Sim)
		Sim->Reset();
	if (Damage)
		Damage->Reset();
	if (Stuck)
		Stuck->Reset();
	if (Gyro)
		Gyro->Reset();
	if (Driver)
		Driver->Reset();
}
