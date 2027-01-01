// The file name is ours. The classes are in carsim.h.
#include "mcgame/carsim.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "vehicle/input.h"


// 0x004E5450
mcCarAero::mcCarAero()
{
	Input = 0;
	DragSlipstream = 0.0f;
	NormalDrag = 0.0f;
	ExtraDrag = 0.0f;
}

// 0x004E54A0
mcCarAero::~mcCarAero()
{
}

// 0x004E5480
void mcCarAero::SetInput(vehSim *carSim, vehInput *input)
{
	CarSim = (vehChassis *)carSim;
	Input = input;
}

// 0x004E54B0
void mcCarAero::Update()
{
	if (Input) {
		if (Input->Flags & 1 && Input->Pitch < -0.5f)
			Drag = DragSlipstream;
		else
			Drag = NormalDrag;
	} else {
		Drag = NormalDrag;
	}
	Drag += ExtraDrag;
	vehAero::Update();
}

// 0x004E5510
void mcCarAero::FileIO(datParser &parser)
{
	parser.AddValue("AngCDamp", &AngCDamp);
	parser.AddValue("AngVelDamp", &AngVelDamp);
	parser.AddValue("AngVel2Damp", &AngVel2Damp);
	parser.AddValue("Drag", &NormalDrag);
	parser.AddValue("DragSlipstream", &DragSlipstream);
	parser.AddValue("Down", &Down);
}
