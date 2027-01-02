// The file name is ours. The class is in carsim.h.
#include "mcgame/carsim.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "mceffects/exhaust.h"
#include "mcgame/car.h"
#include "mcgame/caraudio.h"
#include "mcgame/carmodel.h"
#include "mcgame/player.h"
#include "mcgame/playercamera.h"
#include "mcgame/playermgr.h"
#include "ph/collider.h"
#include "vector/mathutil.h"


// 0x004D20B0
carNitro::carNitro()
{
	MaxCharges = 0;
	NitrosMax = 10;
	NitroBoostExp = 2.0f;
	NitroBoostAmount = 50.0f;
	NitroBoostTime = 2.5f;
	NitroFOV = 30.0f;
	NormalFOV = 0.0f;
	FovOutTime = 1.0f;
	FovInTime = 2.0f;
	FlameTime = 1.5f;
	FlameSize = 1.0f;
	Charges = NitrosMax;
	TimeLeft = 0.0f;
	Active = false;
	FOV = 0.0f;
}

// 0x004D1ED0
carNitro::~carNitro()
{
}

// 0x004D1EE0
void carNitro::Reset()
{
	if (MaxCharges < NitrosMax)
		MaxCharges = NitrosMax;
	Charges = NitrosMax;
	TimeLeft = 0.0f;
	Active = false;
	FOV = 0.0f;
}

// 0x004D1F00
void carNitro::Refill()
{
	if (Charges < NitrosMax)
		Charges = NitrosMax;
}

// 0x004D1F10
void carNitro::Stop()
{
	Active = false;
	TimeLeft = 0.0f;
}

// 0x004D1F20
void carNitro::Start()
{
	Active = true;
	TimeLeft = 1.0f;
	if (Car->GetModel()->Exhaust)
		Car->GetModel()->Exhaust->Start(FlameTime, FlameSize);
	if (Car->GetAudio()->BoostSound)
		Car->GetAudio()->Boost = 0;
	Charges--;
}

// 0x004D1F70
bool carNitro::CanActivate()
{
	if (!(Car->GetSim()->Locked & vehCarSim::LOCKED_BOOST) && !Active && (InfiniteNitro || Charges > 0) &&
		Car->GetSim()->Mode == vehCarSim::MODE_DRIVE)
		return true;
	return false;
}

// 0x004D1FB0
void carNitro::Activate()
{
	if (CanActivate())
		Start();
}

// 0x004D1FD0
void carNitro::FileIO(datParser &parser)
{
	parser.AddValue("NitrosMax", &NitrosMax);
	parser.AddValue("NitroBoostExp", &NitroBoostExp);
	parser.AddValue("NitroBoostAmount", &NitroBoostAmount);
	parser.AddValue("NitroBoostTime", &NitroBoostTime);
	parser.AddValue("NitroFOV", &NitroFOV);
	parser.AddValue("FovOutTime", &FovOutTime);
	parser.AddValue("FovInTime", &FovInTime);
	parser.AddValue("FlameTime", &FlameTime);
	parser.AddValue("FlameSize", &FlameSize);
}

// 0x004D2130
void carNitro::Update()
{
	camViewCS *view = 0;
	if (Player != -1 && PLAYERMGR->IsValid(Player) && GetPlayer(Player)->GetCamera())
		view = GetPlayer(Player)->GetCamera()->View;
	if (Active) {
		TimeLeft -= datTimeManager::GetSeconds() * (1.0f / NitroBoostTime);
		if (TimeLeft <= 0.0f)
			Stop();

		vehCarSim *sim = Car->GetSim();
		float boost = Mul(pow(TimeLeft, NitroBoostExp), -NitroBoostAmount);
		Vector3 force;
		force.Scale(sim->GetInst()->Matrix.c, boost);
		force.Scale(sim->Throttle);
		force.Scale(sim->GetGroundContact());
		sim->GetICS()->AddAcceleration(force);

		if (view && FOV != NitroFOV)
			Approach(FOV, NitroFOV, NitroFOV / FovOutTime, datTimeManager::GetSeconds());
	} else if (view && FOV != NormalFOV) {
		Approach(FOV, NormalFOV, NitroFOV / FovInTime, datTimeManager::GetSeconds());
	}
}

// LINK merged what follows with functions of other files.
// 0x004CEBA0
void carNitro::Init(int player, mcCar *car, const char *)
{
	Player = (short)player;
	Car = car;
}
