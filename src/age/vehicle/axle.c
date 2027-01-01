// Class and member names: vehAxle in OpenMM2, code/midtown2/veh/vehaxle.h (GPL-3.0).
#include "axle.h"
#include "sim.h"
#include "wheel.h"
#include "core/new.h"
#include "data/parser.h"
#include "model/getpivot.h"


// 0x005747E0
vehAxle::vehAxle()
{
	CarSim = 0;
	LeftWheel = 0;
	RightWheel = 0;
	AxlePivot = 0;
	AxleMatrix.Identity();
	InvHalfWidth = 1.0f;
	InvLength = 1.0f;
	ScaledTorqueCoef = 0.0f;
	ScaledDampCoef = 0.0f;
	TorqueCoef = 2.5f;
	DampCoef = 0.25f;
}

// 0x005743F0
vehAxle::~vehAxle()
{
	delete AxlePivot;
}

// 0x00574410
void vehAxle::ComputeConstants()
{
	ScaledTorqueCoef = TorqueCoef;
	ScaledDampCoef = 2.0f * sqrtf(ScaledTorqueCoef) * DampCoef;
}

// 0x00574430
void vehAxle::Init(vehSim *carSim, const char *baseName, const char *pivotName, vehWheel *left, vehWheel *right)
{
	CarSim = carSim;
	LeftWheel = left;
	RightWheel = right;

	Matrix34 pivot;
	if (GetPivot(pivot, baseName, pivotName)) {
#line 47
		AxlePivot = NEW Matrix34;
		AxlePivot->Set(pivot);
	} else {
		pivot.Identity();
	}

	Vector3 arm;
	arm.Subtract(LeftWheel->Center, pivot.d);
	InvLength = 1.0f / arm.Dot(pivot.c);
	arm.Subtract(LeftWheel->Center, pivot.d);
	InvHalfWidth = 1.0f / arm.Dot(pivot.a);
	ComputeConstants();

	if (AxlePivot)
		AxleMatrix.Dot(*AxlePivot, CarSim->GetMatrix());
	else
		AxleMatrix.c = CarSim->GetMatrix().c;
}

// 0x00574610
void vehAxle::Update()
{
	float left = LeftWheel->SuspensionDisp;
	float right = RightWheel->SuspensionDisp;
	float difference = left - right;
	float roll = difference * InvHalfWidth * 0.5f;

	if (ScaledTorqueCoef != 0.0f && LeftWheel->OnGround && RightWheel->OnGround) {
		float leftRate = LeftWheel->SuspensionRate;
		float rightRate = RightWheel->SuspensionRate;
		LeftWheel->InertialCS->AddRollAcceleration(-(difference * ScaledTorqueCoef + (leftRate - rightRate) * ScaledDampCoef));
	}

	if (AxlePivot) {
		AxlePivot->c.y = (left + right) * InvLength * 0.5f;
		AxlePivot->a.y = difference * InvHalfWidth * 0.5f;
		AxleMatrix.Dot(*AxlePivot, CarSim->GetMatrix());
	} else {
		AxleMatrix.c = CarSim->GetMatrix().c;
	}

	if (LeftWheel->CamberLimit <= -0.99f || RightWheel->CamberLimit <= -0.99f) {
		LeftWheel->WheelMatrix.Rotate(AxleMatrix.c, roll);
		RightWheel->WheelMatrix.Rotate(AxleMatrix.c, roll);
	} else if (LeftWheel->CamberLimit != 0.0f || RightWheel->CamberLimit != 0.0f) {
		LeftWheel->WheelMatrix.Rotate(AxleMatrix.c, LeftWheel->CamberAngle);
		RightWheel->WheelMatrix.Rotate(AxleMatrix.c, RightWheel->CamberAngle);
	}
}

// 0x005747A0
void vehAxle::FileIO(datParser &parser)
{
	parser.AddValue("TorqueCoef", &TorqueCoef);
	parser.AddValue("DampCoef", &DampCoef);
}
