// "assertOnReallyStuck" is an option of the exe. The file name and the other names are ours.
#include "mcai/carstuck.h"
#include "data/args.h"
#include "data/timemgr.h"
#include "mcgame/racestate.h"
#include "mcgame/carsim.h"
#include "vehicle/transmission.h"
#include "vector/mathutil.h"


static const float MaxStuckTime = 15.0f;                 // between two times in the list
static const float MaxStuckDistance = 60.0f;
static const float MinReverseSpeed = -1.34112f;          // 3 miles per hour
static const float MaxStuckSpeed = 1.34112f;
static const float MaxSideUp = 0.25882f;                 // 15 degrees

// 0x004BB590
void aiCarStuck::Reset()
{
	NextMode = MODE_NONE;
	Mode = MODE_NONE;
	ModeTime = 0.0f;
	NextModeTime = 0.0f;
	Teleport = false;
	NumStuck = 0;
	IsCounted = false;
	for (int i = 0; i < MaxStuck; i++) {
		StuckTimes[i] = 0.0f;
		StuckPositions[i].Zero();
	}
}

// 0x004BB5D0
void aiCarStuck::SetNextMode(int mode)
{
	if (mode == MODE_NONE) {
		Mode = MODE_NONE;
		NextModeTime = 0.0f;
		return;
	}
	if (NextMode == mode && NextMode != Mode) {
		NextModeTime += datTimeManager::GetSeconds();
	} else {
		NextMode = mode;
		NextModeTime = 0.0f;
	}
	if (NextModeTime > 1.5f && Mode != NextMode) {
		Mode = NextMode;
		ModeTime = 0.0f;
		NextModeTime = 0.0f;
	}
}

// Whether to look for another mode.
// 0x004BB630
bool aiCarStuck::UpdateMode()
{
	if (Mode == MODE_NONE)
		return true;
	const Matrix34 &matrix = CarSim->Collider->GetMatrix();
	ModeTime += datTimeManager::GetSeconds();
	if (Mode == MODE_ON_SIDE || Mode == MODE_ON_SIDE_RIGHT) {
		if (matrix.b.y < 0.5f)
			return false;
	} else if (ModeTime < 2.0f) {
		return false;
	}
	IsCounted = false;
	Mode = MODE_NONE;
	NextMode = MODE_NONE;
	NextModeTime = 0.0f;
	return true;
}

// 0x004BB690
bool aiCarStuck::TakeTeleport()
{
	if (Teleport) {
		Teleport = false;
		Reset();
		return true;
	}
	return false;
}

// 0x004BB6B0
void aiCarStuck::AddStuck()
{
	for (int i = MaxStuck - 1; i > 0; i--) {
		StuckTimes[i] = StuckTimes[i - 1];
		StuckPositions[i] = StuckPositions[i - 1];
	}
	StuckTimes[0] = RACESTATE->GetTime();
	StuckPositions[0] = CarSim->Collider->GetMatrix().d;
	NumStuck = Min(NumStuck + 1, (int)MaxStuck);
	IsCounted = true;
	if (NumStuck > 1 && (StuckTimes[1] - StuckTimes[0] > MaxStuckTime || StuckPositions[1].Dist(StuckPositions[0]) > MaxStuckDistance))
		NumStuck = 1;
}

// 0x004BB780
bool aiCarStuck::IsReallyStuck()
{
	if (Mode == MODE_NONE && NumStuck > 0) {
		if (RACESTATE->GetTime() - StuckTimes[0] > MaxStuckTime
			|| CarSim->Collider->GetMatrix().d.Dist(StuckPositions[0]) > MaxStuckDistance)
			NumStuck = 0;
		return false;
	}
	if (NumStuck < MaxStuck)
		return false;
	datArgParser::Get("assertOnReallyStuck");
	return true;
}

// 0x004BB810
aiCarStuck::aiCarStuck(vehCarSim *carSim)
{
	CarSim = carSim;
	NextMode = MODE_NONE;
	Mode = MODE_NONE;
	ModeTime = 0.0f;
	NextModeTime = 0.0f;
}

// 0x004BB830
void aiCarStuck::FindMode()
{
	const Matrix34 &matrix = CarSim->Collider->GetMatrix();
	Vector3 velocity(matrix.d);
	velocity.Subtract(CarSim->Collider->LastMatrix.d);
	velocity.Scale(datTimeManager::GetInvSeconds());
	int mode;
	if (matrix.b.y < MaxSideUp && sqrtf(velocity.x * velocity.x + velocity.z * velocity.z) < MaxStuckSpeed) {
		if (CarSim->Steering < 0.0f)
			mode = MODE_ON_SIDE_RIGHT;
		else
			mode = MODE_ON_SIDE;
	} else if (CarSim->Throttle > 0.1f && CarSim->Transmission->CurrentGear > vehTransmission::GEAR_NEUTRAL
			&& velocity.Dot(matrix.c) > MinReverseSpeed) {
		mode = MODE_1;
	} else if (CarSim->Throttle > 0.1f && CarSim->Transmission->CurrentGear < vehTransmission::GEAR_NEUTRAL
			&& velocity.Dot(matrix.c) < MaxStuckSpeed) {
		mode = MODE_REVERSE;
	} else {
		mode = MODE_NONE;
	}
	SetNextMode(mode);
}

// 0x004BB9A0
void aiCarStuck::UpdateStuck()
{
	if (Teleport)
		return;
	if (Mode != MODE_NONE && !IsCounted && RACESTATE->GetTime() > 3.0f)
		AddStuck();
	if (IsReallyStuck())
		Teleport = true;
}

// 0x004BB9F0
void aiCarStuck::Update()
{
	if (UpdateMode()) {
		FindMode();
		UpdateStuck();
	}
}
