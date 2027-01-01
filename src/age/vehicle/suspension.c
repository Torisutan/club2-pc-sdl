// Class and member names: vehSuspension in OpenMM2, code/midtown2/veh/vehsuspension.h (GPL-3.0).
#include "suspension.h"
#include "sim.h"
#include "wheel.h"
#include "core/new.h"
#include "data/parser.h"
#include "model/getpivot.h"


enum { MODE_NONE = -1, MODE_ARM, MODE_STRUT, MODE_FORK };

// 0x00574AD0
vehSuspension::vehSuspension()
{
	Wheel = 0;
	SuspensionPivot = 0;
	SuspensionMatrix.Identity();
	InvLength = 1.0f;
	Mode = MODE_NONE;
}

// 0x00574840
vehSuspension::~vehSuspension()
{
	delete SuspensionPivot;
}

// 0x00574860
void vehSuspension::Init(vehSim *carSim, const char *baseName, const char *pivotName, vehWheel *wheel)
{
	CarSim = carSim;
	Wheel = wheel;

	Matrix34 pivot;
	if (GetPivot(pivot, baseName, pivotName)) {
#line 32
		SuspensionPivot = NEW Matrix34;
		SuspensionPivot->Set(pivot);

		Vector3 arm;
		arm.Subtract(Wheel->Center, SuspensionPivot->d);
		InvLength = 1.0f / arm.Dot(SuspensionPivot->c);

		if (fabsf(SuspensionPivot->c.y) < 0.5f) {
			if (Wheel->SteeringLimit > 0.0f && fabsf(Wheel->Center.x) < 0.1f)
				Mode = MODE_FORK;
			else
				Mode = MODE_ARM;
		} else {
			Mode = MODE_STRUT;
		}
	} else {
		Mode = MODE_NONE;
	}

	SuspensionMatrix.Dot(*SuspensionPivot, CarSim->GetMatrix());
}

// 0x005749B0
void vehSuspension::Update()
{
	int mode = Mode;
	if (mode == MODE_NONE)
		return;

	float disp = Wheel->SuspensionDisp + Wheel->HeightOffset - Wheel->GetVisualDispVert();
	switch (mode) {
	case MODE_ARM:
	case MODE_FORK:
		SuspensionPivot->c.y = disp * InvLength;
		break;
	case MODE_STRUT:
		SuspensionPivot->c.y = disp * InvLength + 1.0f;
		break;
	}

	if (Mode == MODE_FORK) {
		Vector3 axis;
		axis.Subtract(Wheel->Center, SuspensionPivot->d);
		axis.Normalize();

		Matrix34 pivot;
		pivot.Set(*SuspensionPivot);
		pivot.RotateUnitAxis(axis, -Wheel->SteeringAngle);
		SuspensionMatrix.Dot(pivot, CarSim->GetMatrix());
	} else {
		SuspensionMatrix.Dot(*SuspensionPivot, CarSim->GetMatrix());
	}
}

// 0x00574AB0
void vehSuspension::FileIO(datParser &parser)
{
	parser.AddValue("Mode", &Mode);
}
