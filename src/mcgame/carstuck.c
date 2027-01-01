// Names: see carstuck.h.
#include "carstuck.h"
#include "mcgame/carsim.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "vehicle/input.h"
#include "vehicle/transmission.h"

#include <math.h>


// 0x004DBA20
mcCarStuck::mcCarStuck()
{
	TimeThresh = 0.3f;
	PosThresh = 2.5f;
	MoveThresh = 3.0f;
	TimeFlipThresh = 0.3f;
	FlipInterval = 5.0f;
	FlipTimer = 0.0f;
	Translation = 0.3f;
	vehStuck::Reset();
}

// 0x004DBA80
void mcCarStuck::Init(vehCarSim *carSim, vehInput *input, const char *name)
{
	vehStuck::Init(carSim, name);
	Input = input;
}

// 0x004DBAA0
void mcCarStuck::Reset()
{
	vehStuck::Reset();
	FlipTimer = 0.0f;
}

// 0x004DBAC0
vehCarSim *mcCarStuck::GetCarSim()
{
	return (vehCarSim *)CarSim;
}

// Much of this is vehStuck::Update.
// 0x004DBAD0
void mcCarStuck::Update()
{
	if (FlipTimer > 0.0f)
		FlipTimer -= datTimeManager::GetSeconds();

	float dist2 = LastImpactPos.Dist2(InertialCS->Matrix.d);
	if (dist2 > MoveThreshSqr && State != STATE_PEGGED) {
		State = STATE_FREE;
		StuckTime = 0.0f;
		return;
	}

	if (State == STATE_IMPACT) {
		StuckTime += datTimeManager::GetSeconds();
		if (dist2 <= PosThreshSqr && StuckTime >= TimeThresh && Pegged() && CarSim->OnGround()) {
			State = STATE_PEGGED;
		} else if (dist2 <= PosThreshSqr && StuckTime >= TimeFlipThresh && InertialCS->Matrix.b.y < 0.5f
			&& (Translation != 0.0f || Rotation != 0.0f) && FlipTimer <= 0.0f) {
			State = STATE_FLIP;
		} else if (dist2 > MoveThreshSqr || (StuckTime >= TimeFlipThresh && StuckTime >= TimeThresh)) {
			State = STATE_FREE;
			StuckTime = 0.0f;
		}
	} else if (State == STATE_FLIP && GetCarSim()->Mode == vehCarSim::MODE_DRIVE) {
		Matrix34 matrix;
		matrix = InertialCS->Matrix;
		matrix.b.Set(0.0f, 1.0f, 0.0f);
		matrix.a.Cross(matrix.b, InertialCS->Matrix.c);
		matrix.a.Normalize();
		matrix.c.Cross(matrix.a, matrix.b);
		matrix.d.y += Translation;
		InertialCS->SetMatrix(matrix);
		InertialCS->SetVelocity(ORIGIN);
		InertialCS->SetAngVelocity(ORIGIN);
		if (CarSim->Transmission->CurrentGear >= vehTransmission::GEAR_FIRST)
			CarSim->Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
		Reset();
		CarSim->Collider->InertialCS->Freeze();
		CarSim->Collider->SetLastMatrix(matrix);
		FlipTimer = FlipInterval;
	} else if (State == STATE_ROLL && GetCarSim()->Mode == vehCarSim::MODE_DRIVE) {
		if (InertialCS->Matrix.b.y > 0.9f) {
			Reset();
		} else {
			Vector3 impulse(0.0f, fabsf(Input->GetSteering()) * InertialCS->GetMass() * Translation, 0.0f);
			InertialCS->AddImpulse(impulse);
			impulse.Scale(InertialCS->Matrix.c, -(InertialCS->GetMass() * Input->GetSteering() * Rotation));
			InertialCS->AddAngImpulse(impulse);
			if (CarSim->Transmission->CurrentGear >= vehTransmission::GEAR_FIRST)
				CarSim->Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
		}
	} else if (State == STATE_PEGGED) {
		if (LastImpactPos.Dist2(InertialCS->Matrix.d) > MoveThreshSqr || !Pegged()) {
			Reset();
		} else {
			float turn = Input->GetSteering() * Turn;
			if (CarSim->Transmission->CurrentGear == vehTransmission::GEAR_REVERSE)
				turn = -turn;
			Matrix34 matrix;
			matrix = InertialCS->Matrix;
			matrix.Rotate(YAXIS, -(datTimeManager::GetSeconds() * turn));
			InertialCS->SetMatrix(matrix);
		}
	}
}

// 0x004DBEE0
void mcCarStuck::FileIO(datParser &parser)
{
	vehStuck::FileIO(parser);
	parser.AddValue("TimeFlipThresh", &TimeFlipThresh);
}
