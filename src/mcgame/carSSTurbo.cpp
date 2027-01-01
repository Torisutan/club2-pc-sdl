// Names: see carsim.h. #line gives an allocation its original line number, which the exe holds.
#include "mcgame/carsim.h"
#include "core/new.h"
#include "data/parser.h"
#include "mceffects/slipstream.h"
#include "mcgame/car.h"
#include "mcgame/caraudio.h"
#include "vector/mathutil.h"
#include "cam/viewcs.h"
#include "data/timemgr.h"
#include "gfx/viewport.h"
#include "mceffects/turboblurx.h"
#include "mcgame/mcdata.h"
#include "mcgame/playercamera.h"
#include "mcgame/playermgr.h"


#define MPS_TO_MPH 2.237f

// 0x004D3FF0
void carSSTurbo::Reset()
{
	Active = false;
	Charge = 0.0f;
	Charged = false;
	FullTime = 0.0f;
	FOV = 0.0f;
	Unknown64 = false;
	Effect->Reset();
}

// 0x004D4010
void carSSTurbo::Init(int player, mcCar *car, const char *name)
{
	Player = player;
	Car = car;
#line 110
	Effect = NEW mcSlipstreamEffect;
	Effect->Init(car->GetSim());
	Effect->LoadModels(name);
}

// How good the slipstream of another car is here. It gets wider with the distance.
// 0x004D4070
float carSSTurbo::GetDraft(mcCar *leader)
{
	Matrix34 matrix;
	matrix.Set(leader->Matrix);
	float speed = leader->GetSim()->GetSpeed() * MPS_TO_MPH;
	float minSpeed = leader->GetSim()->SSTurbo->MinSpeed;
	float maxSpeed = leader->GetSim()->SSTurbo->MaxSpeed;
	if (speed < minSpeed)
		return 0.0f;
	float strength;
	if (speed >= maxSpeed)
		strength = 1.0f;
	else
		strength = (speed - minSpeed) / maxSpeed;

	Vector3 position;
	position.Set(Car->Matrix.d);
	matrix.Inverse();
	matrix.Transform(position);
	float length = leader->GetSim()->SSTurbo->EnvelopeD1;
	float nearWidth = leader->GetSim()->SSTurbo->EnvelopeD2;
	float farWidth = leader->GetSim()->SSTurbo->EnvelopeD3;
	if (position.z < 0.0f || position.z > length || Abs(position.x) > farWidth)
		return 0.0f;
	float distance = position.z / length;
	float side = Abs(position.x / ((farWidth - nearWidth) * distance + nearWidth));
	return (1.0f - side) * (1.0f - distance) * strength;
}

// 0x004D4220
void carSSTurbo::Stop()
{
	Active = false;
	Charge = 0.0f;
	Charged = false;
	FullTime = 0.0f;
}

// 0x004D4230
void carSSTurbo::Start()
{
	Active = true;
	Charge = 1.0f;
	Unknown34 = 0.0f;
	if (Car->GetAudio()->BoostSound)
		Car->GetAudio()->Boost = 1;
}

// 0x004D4260
bool carSSTurbo::CanActivate()
{
	vehCarSim *sim = Car->GetSim();
	if (!(sim->Locked & vehCarSim::LOCKED_BOOST) && sim->Mode == vehCarSim::MODE_DRIVE && Charged && Charge >= 1.0f && !Active)
		return true;
	return false;
}

// 0x004D42A0
void carSSTurbo::Activate()
{
	if (CanActivate())
		Start();
}

// 0x004D42B0
void carSSTurbo::FileIO(datParser &parser)
{
	parser.AddValue("turboBoostExp", &TurboBoostExp);
	parser.AddValue("turboBoostAmount", &TurboBoostAmount);
	parser.AddValue("turboUseTime", &TurboUseTime);
	parser.AddValue("turboRegenTime", &TurboRegenTime);
	parser.AddValue("turboFalloffTime", &TurboFalloffTime);
	parser.AddValue("chargedFalloffTime", &ChargedFalloffTime);
	parser.AddValue("fovOutTime", &FovOutTime);
	parser.AddValue("fovInTime", &FovInTime);
	parser.AddValue("turboFOV", &TurboFOV);
	parser.AddValue("blurOffTime", &BlurOffTime);
	parser.AddValue("blurStartAmount", &BlurStartAmount);
	parser.AddValue("stayFullTime", &StayFullTime);
	parser.AddValue("loseCHargeSpeed", &LoseChargeSpeed);
	parser.AddValue("envelopeD1", &EnvelopeD1);
	parser.AddValue("envelopeD2", &EnvelopeD2);
	parser.AddValue("envelopeD3", &EnvelopeD3);
	parser.AddValue("flameTime", &FlameTime);
	parser.AddValue("flameSize", &FlameSize);
	Effect->FileIO(parser);
}

// 0x004D4460
carSSTurbo::carSSTurbo()
{
	TurboBoostExp = 3.0f;
	TurboBoostAmount = 100.0f;
	TurboUseTime = 1.5f;
	TurboRegenTime = 0.75f;
	TurboFalloffTime = 15.0f;
	ChargedFalloffTime = 0.9f;
	Charge = 0.0f;
	Active = false;
	Charged = false;
	TurboFOV = 30.0f;
	NormalFOV = 0.0f;
	FovOutTime = 1.0f;
	FovInTime = 2.0f;
	Unknown34 = 10000.0f;
	FOV = 0.0f;
	BlurOffTime = 0.25f;
	BlurStartAmount = 0.25f;
	Blur = 1.0f;
	EnvelopeD1 = 38.0f;
	EnvelopeD2 = 1.0f;
	EnvelopeD3 = 3.625f;
	FlameTime = 1.5f;
	FlameSize = 1.0f;
	AlwaysCharge = false;
	StayFullTime = 1.0f;
	FullTime = 0.0f;
	Unknown64 = false;
	MinSpeed = 20.0f;
	MaxSpeed = 100.0f;
	LoseChargeSpeed = 20.0f;
	Draft = 0.0f;
	Follower = 0;
	Leader = 0;
	Effect = 0;
	ShowBlur = true;
}

// 0x004D4530
carSSTurbo::~carSSTurbo()
{
	delete Effect;
}

// 0x004D4560
bool carSSTurbo::FindLeader(float &draft, mcCar *&leader)
{
	float best = 0.0f;
	leader = 0;
	float speed = Car->GetSim()->GetSpeed() * MPS_TO_MPH;
	float minSpeed = Car->GetSim()->SSTurbo->MinSpeed;
	if (speed < minSpeed) {
		draft = 0.0f;
		return false;
	}
	for (int i = 0; i < RACERS->Count; i++) {
		if (RACERS->Racers[i]) {
			mcCar *car = RACERS->Racers[i]->GetCar();
			if (car != Car) {
				float strength = GetDraft(car);
				if (strength > best && !car->GetSim()->IsBike()) {
					best = strength;
					leader = car;
				}
			}
		}
	}
	draft = best;
	if (best > 0.0f)
		return true;
	return false;
}


// 0x004D4630
void carSSTurbo::Update()
{
	gfxViewport *viewport = 0;
	camViewCS *view = 0;
	if (Player != -1 && CurrentRace.Players[Player].Unknown20 != -1) {
		view = GetPlayer(Player)->GetCamera()->View;
		viewport = GetPlayer(Player)->GetCamera()->Viewport;
	}
	mcCar *leader = 0;
	Draft = 0.0f;
	if (Active) {
		Charge -= datTimeManager::GetSeconds() * (1.0f / TurboUseTime);
		if (Charge <= 0.0f)
			Stop();

		vehCarSim *sim = Car->GetSim();
		float boost = powf(Charge, TurboBoostExp) * -TurboBoostAmount;
		Vector3 force;
		force.Scale(sim->GetInst()->Matrix.c, boost);
		force.Scale(sim->Throttle);
		force.Scale(sim->GetGroundContact());
		sim->GetICS()->AddAcceleration(force);

		if (viewport && view) {
			Blur = BlurStartAmount;
			if (ShowBlur && CurrentRace.Players[Player].Unknown20 >= 0)
				mcTurboBlur::Instance->Amounts[CurrentRace.Players[Player].Unknown20] = 1.0f - Blur;
			if (FOV != TurboFOV)
				Approach(FOV, TurboFOV, TurboFOV / FovOutTime, datTimeManager::GetSeconds());
		}
	} else if (!(Car->GetSim()->Locked & vehCarSim::LOCKED_SLIPSTREAM)) {
		float draft = 1.0f;
		float falloff;
		if (Charged)
			falloff = 1.0f / ChargedFalloffTime;
		else
			falloff = 1.0f / TurboFalloffTime;
		if (!FindLeader(draft, leader) && !AlwaysCharge) {
			FullTime -= datTimeManager::GetSeconds();
			if (FullTime <= 0.0f) {
				float alpha = Effect->Alpha - 0.1f;
				if (alpha < 0.0f)
					alpha = 0.0f;
				Effect->SetAlpha(alpha);
				Charge -= datTimeManager::GetSeconds() * falloff;
				if (Car->GetSim()->GetSpeed() * MPS_TO_MPH < LoseChargeSpeed)
					Charge -= datTimeManager::GetSeconds() * falloff * 10.0f;
				if (Charge <= 0.0f)
					Stop();
			}
		} else {
			Draft = draft;
			if (AlwaysCharge) {
				draft = 1.0f;
				Effect->SetAlpha(1.0f);
			} else if (leader) {
				leader->GetSim()->SSTurbo->Effect->SetAlpha(draft);
				leader->GetSim()->SSTurbo->Follower = Car;
				Leader = leader;
			}
			float regenTime = TurboRegenTime;
			Charge += (1.0f / regenTime + falloff) * datTimeManager::GetSeconds() * draft;
			if (Charge >= 1.0f) {
				Charge = 1.0f;
				Charged = true;
				FullTime = StayFullTime;
			}
		}
		Leader = leader;
		if (viewport && view) {
			if (Blur != 1.0f) {
				Blur += (1.0f - Blur) * (1.0f / BlurOffTime) * datTimeManager::GetSeconds();
				if (CurrentRace.Players[Player].Unknown20 >= 0)
					mcTurboBlur::Instance->Amounts[CurrentRace.Players[Player].Unknown20] = 1.0f - Blur;
			}
			if (FOV != NormalFOV)
				Approach(FOV, NormalFOV, TurboFOV / FovInTime, datTimeManager::GetSeconds());
		}
	}

	if (Player == -1 && PLAYERMGR->IsValid(0))
		Effect->Update(GetPlayer(0)->GetCar()->GetSim()->SSTurbo->Effect);
	else
		Effect->Update(0);
}

