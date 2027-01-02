#include "sim.h"
#include "model/getpivot.h"
#include "vector/sumorder.h"
#include <stdio.h>
#include "vehicle/sim.h"


// How many of the numbered pivots baseName0, baseName1... a model has, counting up to max. Our name.
// 0x00574E40
int CountPivots(const char *baseName, const char *pivotName, int max)
{
	int count = 0;
	for (int i = 0; i < max; i++) {
		char name[64];
		sprintf(name, "%s%d", pivotName, i);
		if (PivotExists(baseName, name))
			count++;
	}
	return count;
}

// 0x00574EA0
vehSim::vehSim()
{
	Collider = 0;
	ModelOffset.Set(0.0f, -0.75f, 0.0f);
	CenterOfMass.Set(0.0f, 0.2f, 0.0f);
	InertiaScale = Vector3::One;
	Steering = 0.0f;
	Throttle = 0.0f;
	Brakes = 0.0f;
	Handbrake = 0.0f;
	Speed = 0.0f;
	Aero = 0;
	Fluid = 0;
	Engine = 0;
	Transmission = 0;
	WheelCount = 0;
	Wheels = 0;
	DrivetrainCount = 0;
	Drivetrains = 0;
	AxleCount = 0;
	Axles = 0;
	SuspensionCount = 0;
	Suspensions = 0;
	ResetRotation.Zero();
	ResetPosition.Zero();
	ResetVelocity.Zero();
	ResetAngVelocity.Zero();
	Unknown3C.Zero();
}

// 0x00574F90
vehSim::~vehSim()
{
}

// 0x00574FA0
void vehSim::Reset()
{
	Unknown3C.Zero();
	Steering = 0.0f;
	Throttle = 0.0f;
	Brakes = 0.0f;
	Handbrake = 0.0f;
	Speed = 0.0f;
	if (GetICS())
		GetICS()->Reset();
}

// 0x00574FD0
void vehSim::Update()
{
	Speed = GetICS()->Velocity.Length();
}

// 0x00575010
void vehSim::UpdateForces()
{
	Unknown3C.Add(GetICS()->LastFramePush);
	Unknown3C.Scale(0.8f);
}

// 0x00575060
void vehSim::ApplyPush()
{
	GetInst()->Matrix.d.Add(GetICS()->LastPush);
}

// 0x00575090
void vehSim::SetResetPosition(const Vector3 &position)
{
	ResetPosition = position;
}

// 0x005750B0
void vehSim::SetResetRotation(const Vector3 &rotation)
{
	ResetRotation = rotation;
}

// Moves the instance to where the inertial coordinate system is. Our name.
// 0x005750D0
void vehSim::UpdateInstMatrix()
{
	phInertialCS *ics = GetICS();
	if (ics) {
		Vector3 offset;
		Transform3x3InOrder<231, 132, 132>(offset, ModelOffset, ics->Matrix);
		GetInst()->Matrix.Set(ics->Matrix);
		GetInst()->Matrix.d.Add(offset);
	}
}

// 0x005751A0
void vehSim::SetInstMatrix(const Matrix34 &matrix)
{
	phInertialCS *ics = GetICS();
	if (ics) {
		GetInst()->Matrix.Set(matrix);
		Vector3 offset;
		{
			offset.x = (ModelOffset.x * matrix.a.x + ModelOffset.z * matrix.c.x) + ModelOffset.y * matrix.b.x;
			offset.y = (ModelOffset.y * matrix.b.y + ModelOffset.z * matrix.c.y) + ModelOffset.x * matrix.a.y;
			offset.z = (ModelOffset.y * matrix.b.z + ModelOffset.z * matrix.c.z) + ModelOffset.x * matrix.a.z;
		}
		Matrix34 center;
		center.Set(matrix);
		center.d.Subtract(offset);
		ics->SetMatrix(center);
	}
}

