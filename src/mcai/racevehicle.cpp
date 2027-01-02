// The vehicles that a race brings with it. All names are ours, and so is the name of the file.
#include "mcai/ambienttraffic.h"
#include "mcai/ambientvehicle.h"

#include "core/output.h"
#include "mcai/railnetwork.h"


// 0x004F5560
aiRaceVehicle::aiRaceVehicle()
{
	Ambient = 0;
	Vehicle = 0;
	State = STATE_NONE;
	IsPathDone = false;
}

// 0x004F5590
aiRaceVehicle::~aiRaceVehicle()
{
	Ambient = 0;
	Vehicle = 0;
}

// 0x004F55A0
void aiRaceVehicle::SetAmbient(const mcControlledAmbient *ambient)
{
	Ambient = ambient;
	Path.Init(ambient);
}

// 0x004F55C0
void aiRaceVehicle::SetState(int state)
{
	State = state;
	switch (state) {
	case STATE_PLACED:
		if (Ambient->Unknown82)
			State = STATE_WAITING;
		else
			SetState(STATE_ACTIVE);
		break;
	case STATE_ACTIVE:
		SetState(Ambient->Unknown81 ? STATE_START : STATE_END);
		break;
	case STATE_END:
		SetState(Ambient->Unknown80 ? STATE_STOPPED : STATE_LEAVE);
		break;
	}
}

// 0x004F5630
bool aiRaceVehicle::Place()
{
	Vehicle->Place(Ambient->Position, Ambient->Direction);
	SetState(STATE_PLACED);
	return true;
}

// 0x004F5660
void aiRaceVehicle::Trigger()
{
	if (State == STATE_WAITING) {
		SetState(STATE_ACTIVE);
		Displayf(" Ambi Vehicle triggered to CONTROLLED_ACTIVE");
		if (State == STATE_START) {
			Vehicle->StartPath();
			IsPathDone = false;
			SetState(STATE_DRIVING);
		}
	}
}

// 0x004F56A0
bool aiRaceVehicle::IsAtEnd()
{
	return Path.IsAtEnd();
}

// 0x004F56B0
void aiRaceVehicle::EndPath()
{
	SetState(STATE_END);
}

// 0x004F56C0
void aiRaceVehicle::Leave()
{
	if (State == STATE_LEAVE)
		SetState(STATE_LEFT);
}

// 0x004F56D0
bool aiRaceVehicle::FindRail(int &rail, float maxDist)
{
	rail = RAILNETWORK->GetRouter()->FindRail(Vehicle->GetPosition(), maxDist);
	if (rail == 0xffff)
		return false;
	return true;
}

// 0x004F5710
bool aiRaceVehicle::Start()
{
	Place();
	return true;
}

// 0x004F5720
void aiRaceVehicle::Update()
{
	if (State != STATE_WAITING) {
		if (IsAtEnd() && !IsPathDone) {
			IsPathDone = true;
			EndPath();
		}
		if (State == STATE_LEAVE) {
			Leave();
			int rail;
			if (FindRail(rail, 3.0f))
				Vehicle->JoinTraffic((unsigned short)rail);
		}
		if (State == STATE_START) {
			Vehicle->StartPath();
			IsPathDone = false;
			SetState(STATE_DRIVING);
		}
	}
}

// 0x004F5790
void aiRaceVehicle::Reset()
{
	Vehicle->LeaveTraffic();
	IsPathDone = false;
	State = STATE_NONE;
	Path.Reset();
	Vehicle->SetRaceVehicle(this);
	Start();
}

// 0x004F57D0
void aiRaceVehicle::SetVehicle(aiAmbientVehicle *vehicle)
{
	Vehicle = vehicle;
	Start();
}

// 0x004F57E0
void aiRaceVehicle::Init(aiAmbientVehicle *vehicle, const mcControlledAmbient *ambient)
{
	SetAmbient(ambient);
	SetVehicle(vehicle);
}
