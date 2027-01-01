// Names: see aero.h.
#include "aero.h"
#include "chassis.h"
#include "data/parser.h"
#include "vehicle/aero.h"
#include "vehicle/chassis.h"
#include "data/timemgr.h"
#include <math.h>



float GetSign(float value);

inline float SquareSigned(float x) { return fabsf(x) * x; }

// 0x00570F50
void vehAero::Update()
{
	phInertialCS *inertialCS = CarSim->GetICS();
	if (!(EnableAero & 1))
		return;

	float speed = CarSim->Speed;
	if (Scale > 0.0f) {
		Vector3 velocity;
		velocity.Set(inertialCS->AngVelocity.Dot(inertialCS->Matrix.a), inertialCS->AngVelocity.Dot(inertialCS->Matrix.b), inertialCS->AngVelocity.Dot(inertialCS->Matrix.c));

		float mag = fabsf(velocity.x);
		if (mag > 0.1f) {
			float damp = -(GetSign(velocity.x) * AngCDamp.x) - velocity.x * AngVelDamp.x - SquareSigned(velocity.x) * AngVel2Damp.x;
			if (fabsf(damp) * datTimeManager::GetSeconds() > mag)
				damp = -(datTimeManager::GetInvSeconds() * velocity.x);
			if (mag < 1.0f)
				damp *= mag;
			if (Scale != 1.0f)
				damp *= Scale;
			inertialCS->AddPitchAcceleration(damp);
		}

		mag = fabsf(velocity.y);
		if (mag > 0.1f) {
			float damp = -(GetSign(velocity.y) * AngCDamp.y) - velocity.y * AngVelDamp.y - SquareSigned(velocity.y) * AngVel2Damp.y;
			if (fabsf(damp) * datTimeManager::GetSeconds() > mag)
				damp = -(datTimeManager::GetInvSeconds() * velocity.y);
			if (mag < 1.0f)
				damp *= mag;
			if (Scale != 1.0f)
				damp *= Scale;
			inertialCS->AddYawAcceleration(damp);
		}

		mag = fabsf(velocity.z);
		if (mag > 0.1f) {
			float damp = -(GetSign(velocity.z) * AngCDamp.z) - velocity.z * AngVelDamp.z - SquareSigned(velocity.z) * AngVel2Damp.z;
			if (fabsf(damp) * datTimeManager::GetSeconds() > mag)
				damp = -(datTimeManager::GetInvSeconds() * velocity.z);
			if (mag < 1.0f)
				damp *= mag;
			if (Scale != 1.0f)
				damp *= Scale;
			inertialCS->AddRollAcceleration(damp);
		}
	}

	Vector3 force;
	if (speed > 15.0f) {
		force.Scale(inertialCS->Matrix.b, (speed * speed) * inertialCS->GetMass() * Down * -0.001f);
		int bottomedOut = CarSim->BottomedOut();
		if (bottomedOut)
			force.Scale(1.0f - (float)bottomedOut / CarSim->WheelCount);
		if (Scale < 1.0f)
			force.Scale(Scale);
		inertialCS->AddForce(force);
	}
	if (speed > 10.0f) {
		force.Scale(inertialCS->Velocity, inertialCS->GetMass() * Drag * speed * -0.001f);
		inertialCS->AddForce(force);
	}
}

// 0x005713D0
vehAero::vehAero()
{
	CarSim = 0;
	AngCDamp.Set(3.0f, 2.0f, 1.0f);
	AngVelDamp.Set(0.0f, 0.0f, 0.0f);
	AngVel2Damp.Set(0.3f, 0.2f, 0.1f);
	Drag = 0.4f;
	Down = 1.2f;
	EnableAero = 1;
	Scale = 1.0f;
}

// 0x00570F00
vehAero::~vehAero()
{
}

// 0x004E5470
void vehAero::Init(vehChassis *carSim)
{
	CarSim = carSim;
}

// 0x00570EF0
void vehAero::Reset()
{
	Scale = 1.0f;
}

// Our name.
// 0x00570F10
float GetSign(float value)
{
	if (value < 0.0f)
		return -1.0f;
	if (value > 0.0f)
		return 1.0f;
	return 0.0f;
}

// 0x00571350
void vehAero::FileIO(datParser &parser)
{
	parser.AddValue("AngCDamp", &AngCDamp);
	parser.AddValue("AngVelDamp", &AngVelDamp);
	parser.AddValue("AngVel2Damp", &AngVel2Damp);
	parser.AddValue("Drag", &Drag);
	parser.AddValue("Down", &Down);
}
