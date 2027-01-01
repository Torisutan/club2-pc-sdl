// Names: see stuck.h.
#include "stuck.h"
#include "sim.h"
#include "transmission.h"
#include "data/parser.h"
#include "data/timemgr.h"


// Our name.
// 0x00570190
static void ComputeConstants(vehStuck *stuck)
{
	stuck->PosThreshSqr = stuck->PosThresh * stuck->PosThresh;
	stuck->MoveThreshSqr = stuck->MoveThresh * stuck->MoveThresh;
}

// 0x00570680
vehStuck::vehStuck() : InertialCS(0), CarSim(0)
{
	PosThresh = 1.25f;
	MoveThresh = 1.75f;
	TimeThresh = 0.3f;
	Turn = 1.57f;
	Rotation = 0.39f;
	Translation = 0.1f;
	LastImpactPos.Zero();
	ComputeConstants(this);
	Reset();
}

// 0x005701B0
vehStuck::~vehStuck()
{
}

// 0x004BA580
void vehStuck::Reset()
{
	State = STATE_FREE;
	StuckTime = 0.0f;
}

// 0x005701C0
void vehStuck::Init(vehSim *carSim, const char *name)
{
	CarSim = carSim;
	InertialCS = CarSim->Collider->InertialCS;
	SetName(name);
	Unknown08 |= 1;
	Load();
	ComputeConstants(this);
}

// 0x00570200
void vehStuck::Impact(const phImpact *impact, const phInst *other)
{
	if (State == STATE_FREE) {
		LastImpactPos = InertialCS->Matrix.d;
		State = STATE_IMPACT;
	}
}

// 0x00570230
int vehStuck::Pegged()
{
	if (CarSim->Transmission->CurrentGear != vehTransmission::GEAR_NEUTRAL && CarSim->Throttle > 0.0f)
		return 1;
	return 0;
}

// 0x00570260
void vehStuck::Update()
{
	float dist2 = InertialCS->Matrix.d.Dist2(LastImpactPos);
	if (dist2 > MoveThreshSqr) {
		State = STATE_FREE;
		StuckTime = 0.0f;
		return;
	}

	if (State == STATE_IMPACT) {
		StuckTime += datTimeManager::GetSeconds();
		if (dist2 <= PosThreshSqr && CarSim->GetMatrix().b.y < 0.25f && StuckTime >= TimeThresh
			&& (Translation != 0.0f || Rotation != 0.0f)) {
			if (Rotation == 0.0f)
				State = STATE_FLIP;
			else
				State = STATE_ROLL;
		} else if (dist2 <= PosThreshSqr && StuckTime >= TimeThresh && Pegged()) {
			State = STATE_PEGGED;
		} else if (dist2 > MoveThreshSqr || StuckTime >= TimeThresh) {
			Reset();
		}
	} else if (State == STATE_FLIP) {
		Matrix34 matrix;
		matrix = InertialCS->Matrix;
		matrix.b.Set(0.0f, 1.0f, 0.0f);
		matrix.a.Cross(matrix.b, InertialCS->Matrix.c);
		matrix.a.Normalize();
		matrix.c.Cross(matrix.a, matrix.b);
		matrix.d.y += Translation;
		InertialCS->SetMatrix(matrix);
		if (CarSim->Transmission->CurrentGear >= vehTransmission::GEAR_FIRST)
			CarSim->Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
		Reset();
	} else if (State == STATE_ROLL) {
		if (InertialCS->Matrix.b.y > 0.7f) {
			Reset();
		} else {
			Vector3 impulse(0.0f, fabsf(CarSim->Steering) * InertialCS->GetMass() * Translation, 0.0f);
			InertialCS->AddImpulse(impulse);
			impulse.Scale(InertialCS->Matrix.c, InertialCS->GetMass() * CarSim->Steering * Rotation);
			InertialCS->AddAngImpulse(impulse);
			if (CarSim->Transmission->CurrentGear >= vehTransmission::GEAR_FIRST)
				CarSim->Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
		}
	} else if (State == STATE_PEGGED) {
		if (LastImpactPos.Dist2(InertialCS->Matrix.d) > MoveThreshSqr || !Pegged()) {
			Reset();
		} else {
			float turn = fabsf(CarSim->Steering) * Turn * CarSim->Steering;
			if (CarSim->Transmission->CurrentGear == vehTransmission::GEAR_REVERSE)
				turn = -turn;
			else if (CarSim->Transmission->CurrentGear >= vehTransmission::GEAR_FIRST)
				CarSim->Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
			Matrix34 matrix;
			matrix = InertialCS->Matrix;
			matrix.Rotate(YAXIS, -(datTimeManager::GetSeconds() * turn));
			InertialCS->SetMatrix(matrix);
		}
	}
}

// 0x005705E0
void vehStuck::FileIO(datParser &parser)
{
	parser.AddValue("Turn", &Turn);
	parser.AddValue("Rotation", &Rotation);
	parser.AddValue("Translation", &Translation);
	parser.AddValue("TimeThresh", &TimeThresh);
	parser.AddValue("PosThresh", &PosThresh);
	parser.AddValue("MoveThresh", &MoveThresh);
}
