// The file name is ours. The class is in car.h.
#include "mcgame/car.h"
#include "data/timemgr.h"
#include "vehicle/sim.h"


// 0x004E5340
void mcCarTimer::Reset()
{
	Times[0] = 0.0f;
	Times[1] = 0.0f;
	Times[2] = 0.0f;
	TopSpeed = 0.0f;
	Flags = 0;
}

// 0x004E5360
void mcCarTimer::Update()
{
	float speed = CarSim->GetICS()->Velocity.Length() * 2.237f;
	if (!(Flags & 1) && speed > 1.0f) {
		Times[0] += datTimeManager::GetSeconds();
		if (speed >= Speeds[0])
			Flags |= 1;
	}
	if (!(Flags & 2) && speed > 1.0f) {
		Times[1] += datTimeManager::GetSeconds();
		if (speed >= Speeds[1])
			Flags |= 2;
	}
	if (speed > TopSpeed)
		TopSpeed = speed;
	if (!(Flags & 4) && CarSim->Brakes > 0.0f) {
		Times[2] += datTimeManager::GetSeconds();
		if (speed < 1.0f)
			Flags |= 4;
	}
}
