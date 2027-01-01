// The file name is ours. The class is in carsim.h.
#include "mcgame/carsim.h"
#include "data/parser.h"
#include "data/timemgr.h"


// 0x004E55D0
mcCarSplash::mcCarSplash()
{
	StartBuoyancy = 0.9f;
	Buoyancy = StartBuoyancy;
	SinkRate = 0.2f;
	MinBuoyancy = 0.5f;
	Damp = 0.25f;
	Delay = 0.0f;
}

// 0x004E5620
mcCarSplash::~mcCarSplash()
{
}

// 0x004E5630
void mcCarSplash::Reset()
{
	vehSplash::Reset();
	Delay = 1.0f;
}

// 0x004E5650
void mcCarSplash::Activate()
{
	if (Delay > 0.0f)
		return;
	vehSplash::Activate();
	Buoyancy = StartBuoyancy;
}

// 0x004E5680
void mcCarSplash::Update()
{
	if (Delay > 0.0f)
		Delay -= datTimeManager::GetSeconds();
	if (IsActive() && Buoyancy > 0.0f) {
		vehSplash::Update();
		Buoyancy -= datTimeManager::GetSeconds() * SinkRate;
		if (Buoyancy < MinBuoyancy)
			Buoyancy = MinBuoyancy;
	}
}

// 0x004E5700
void mcCarSplash::FileIO(datParser &parser)
{
	parser.AddValue("Damp", &Damp);
	parser.AddValue("Buoyancy", &StartBuoyancy);
	parser.AddValue("Current", &Current);
	parser.AddValue("SinkRate", &SinkRate);
	parser.AddValue("MinBuoyancy", &MinBuoyancy);
}
