#include "mcgame/carpickups.h"
#include "data/timemgr.h"
#include "gfx/rstate.h"
#include "mcai/manager.h"
#include "mcai/opponent.h"
#include "mcgame/car.h"
#include "mcgame/caraudio.h"
#include "mcgame/carsim.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/pickupmgr.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/powerup.h"
#include "mcgame/racebase.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/splash.h"
#include "ph/collider.h"
#include "text/stringdata.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"


// 0x004CEB90
mcCarPickups::~mcCarPickups()
{
}

// 0x004CEBA0
void mcCarPickups::Init(int player, mcCar *car, const char *name)
{
	Player = (short)player;
	Car = car;
}

// 0x004CEBC0
void mcCarPickups::Activate(int powerup)
{
	mcPowerUp *active = POWERUPMGR->PowerUps[powerup];
	if (active && active->Activate(Car, 0)) {
		Active = active;
		Time = active->GetActiveTime();
		Shooting = false;
	}
}

// 0x004CEC00
void mcCarPickups::Deactivate()
{
	if (Active) {
		if (Shooting) {
			Active->StopShooting(Car);
		} else {
			Active->Deactivate(Car);
			Last = Active;
			LastPosition = Position;
			LastFade = 1.0f;
		}
	}
	Active = 0;
	Time = 0.0f;
}

// 0x004CEC60
int mcCarPickups::GetActivePowerup()
{
	return Active ? Active->Kind : NoPowerup;
}

// 0x004CEC80
bool mcCarPickups::CanUsePowerup()
{
	return Powerup != NoPowerup && !Active && Car->GetSim()->Mode == vehCarSim::MODE_DRIVE;
}

// 0x004CECB0
void mcCarPickups::Hit(int powerup)
{
	if (Active && Active->Kind == PowerupShield) {
		((mcPowerUpShield *)Active)->Flash = 1.0f;
	} else {
		Deactivate();
		Activate(powerup);
	}
}

// How far a car is in front of this one, a large number if it is not on the way.
// 0x004CECF0
float mcCarPickups::GetDistance(mcCar *car, float width)
{
	Matrix34 matrix = Car->Matrix;
	Vector3 position = car->Matrix.d;
	if (car->Pickups->GetActivePowerup() == PowerupStealthMode)
		return 1000000.0f;
	matrix.Inverse();
	TransformInOrder<231, 123, 123>(position, position, matrix);
	if ((position.x < 0.0f ? -position.x : position.x) > width)
		return 1000000.0f;
	return -position.z;
}

// 0x004CEDD0
void mcCarPickups::ShootPlayer(mcCar *target, int powerup)
{
	mcCarPickups *pickups = target->Pickups;
	Deactivate();
	if (pickups)
		pickups->Hit(powerup);
}

// 0x004CEE00
void mcCarPickups::TakeFlag()
{
	HasFlag = true;
	FlagDelay = 3.0f;
}

// 0x004CEE10
void mcCarPickups::ReturnFlag()
{
	HasFlag = false;
}

// 0x004CEE20
void mcCarPickups::LoseFlag()
{
	HasFlag = false;
	LosesFlag = true;
}

// 0x004CEE30
void mcCarPickups::DropFlag()
{
	HasFlag = false;
	LosesFlag = false;
}

// 0x004CEE40
void mcCarPickups::Draw()
{
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	if (Active) {
		if (Shooting)
			Active->DrawShooting(Car, Backwards);
		else
			Active->Draw(Car, &Position);
	}
	if (Last)
		Last->DrawEnd(Car, &LastPosition, LastFade);
}

// 0x004CEEA0
void mcCarPickups::ShowText(int powerup)
{
	if (Player < PLAYERMGR->GetNumPlayers() && Player >= 0) {
		hudHud *hud = PLAYERMGR->GetPlayer(Player)->GetHud();
		if (hud) {
			hudSplashMgr *splash = hud->GetSplash();
			if (splash) {
				splash->SetText(hudSplashMgr::PICKUP, POWERUPMGR->PowerUps[powerup]->Text->GetText());
				splash->Start(hudSplashMgr::PICKUP);
			}
		}
	}
}

// 0x004CEF20
void mcCarPickups::Reset()
{
	Deactivate();
	Time = 0.0f;
	Active = 0;
	Shooting = false;
	Powerup = NoPowerup;
	Target = 0;
	TargetTime = 0.0f;
	HasFlag = false;
	LosesFlag = false;
	FlagDelay = 0.0f;
	FlagRace = CurrentRace.RaceType == mcRaceConfig::TYPE_CTF;
	MoveTime = 0.0f;
	Last = 0;
	LastFade = 0.0f;
	WeaponMode = CurrentRace.WeaponMode;
	Backwards = false;
}

// 0x004CEF70
void mcCarPickups::Update()
{
	if (Active) {
		Time -= datTimeManager::GetSeconds();
		if (Time <= 0.0f) {
			Deactivate();
		} else if (Shooting) {
			Active->UpdateShooting(Car);
			Car->GetAudio()->SetPowerupAimed(Target != 0);
		} else {
			Active->Update(Car);
			Car->GetAudio()->SetPowerupOn(Active->Virtual04() && Active->Kind != PowerupShield);
		}
	}
	if (FlagDelay > 0.0f)
		FlagDelay -= datTimeManager::GetSeconds();
	if (MoveTime > 0.0f) {
		MoveTime -= datTimeManager::GetSeconds();
		if (MoveTime <= 0.0f)
			MoveTime = 0.0f;
		Position.Add(Car->Sim->GetICS()->Velocity * datTimeManager::GetSeconds());
		Position.Approach(Car->Sim->GetInst()->Matrix.d, 1.0f, 1.0f - MoveTime);
	} else {
		Position = Car->Sim->GetInst()->Matrix.d;
	}
	if (LastFade > 0.0f) {
		LastFade -= datTimeManager::GetSeconds();
		if (LastFade <= 0.0f) {
			LastFade = 0.0f;
			Last = 0;
		}
	}
	if (CurrentRace.Unknown02C) {
		if (HasFlag)
			Car->GetSim()->GetAero()->ExtraDrag = 2.5f;
		else
			Car->GetSim()->GetAero()->ExtraDrag = 0.0f;
	}
}

// 0x004CF160
void mcCarPickups::Trigger()
{
	if (NETMGR->IsActive()) {
		if (Player == NETMGR->GetMyIndex())
			POWERUPMGR->PowerUps[Powerup]->Shoot(Car, Car, Powerup);
	} else {
		Activate(Powerup);
	}
	Powerup = NoPowerup;
}

// 0x004CF1B0
bool mcCarPickups::TakePowerup(int powerup, bool replace, const Vector3 *position)
{
	if (powerup == mcPowerUpMgr::NITRO) {
		carNitro *nitro = Car->GetSim()->Nitro;
		if (nitro) {
			int charges = nitro->Charges;
			if (charges >= nitro->MaxCharges)
				return false;
			nitro->Charges = (short)(charges + 1);
			Car->GetAudio()->PlayPickup();
			ShowText(mcPowerUpMgr::NITRO);
		}
		return true;
	}
	if ((Powerup != NoPowerup && !replace) || powerup == NoPowerup)
		return false;
	mcPowerUp *kind = POWERUPMGR->PowerUps[powerup];
	kind->Taken(Car);
	if ((kind->Unknown09 || WeaponMode == MODE_2) && !Active) {
		ShowText(powerup);
		Position = *position;
		MoveTime = 1.0f;
		Powerup = powerup;
		Deactivate();
		Trigger();
	} else if (WeaponMode != MODE_2) {
		ShowText(powerup);
		Powerup = powerup;
		MoveTime = 0.0f;
	}
	Car->GetAudio()->PlayPickup();
	return true;
}

// 0x004CF2C0
mcCar *mcCarPickups::FindTarget(float range, float width)
{
	float nearest = range;
	mcCar *found = 0;
	int i;
	for (i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
		if (PLAYERMGR->IsValid(i)) {
			mcCar *car = PLAYERMGR->GetPlayer(i)->GetCar();
			if (car != Car) {
				float distance = GetDistance(car, width);
				if (Backwards)
					distance = -distance;
				if (distance < nearest && distance > 0.0f) {
					nearest = distance;
					found = car;
				}
			}
		}
	}
	for (i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		mcCar *car = OPPONENTMGR->GetOpponent(i)->Car;
		if (car != Car) {
			float distance = GetDistance(car, width);
			if (Backwards)
				distance = -distance;
			if (distance < nearest && distance > 0.0f) {
				nearest = distance;
				found = car;
			}
		}
	}
	return found;
}

// 0x004CF3C0
void mcCarPickups::SwapAndTriggerPickup(int player, int target, int powerup)
{
	if (player > 0 && Powerup != NoPowerup) {
		if (NETMGR->IsActive()) {
			if (target == NETMGR->GetMyIndex())
				NETMGR->SendSwapAndTrigger(-1, player, Powerup, RACESTATE->GetTime());
		} else {
			SwapAndTriggerPickup(-1, player, Powerup);
		}
	}
	if (powerup != NoPowerup) {
		Deactivate();
		TakePowerup(powerup, true, 0);
		if (POWERUPMGR->PowerUps[powerup]->Shootable)
			Trigger();
	}
}

// 0x004CF450
bool mcCarPickups::TryLoseFlag()
{
	if (!CanLoseFlag())
		return false;
	LoseFlag();
	return true;
}

// 0x004CF480
mcCarPickups::mcCarPickups()
{
	HasFlag = false;
	Powerup = NoPowerup;
	Active = 0;
	Reset();
}

// 0x004CF4B0
void mcCarPickups::Shoot(bool backwards)
{
	mcPowerUp *powerup = POWERUPMGR->PowerUps[Powerup];
	if (powerup) {
		if (powerup->Shootable) {
			if (powerup->StartShooting(Car, backwards)) {
				Active = powerup;
				Time = powerup->GetShootTime();
				Target = 0;
				TargetTime = 0.0f;
				Shooting = true;
				Backwards = backwards;
			}
		} else {
			Trigger();
		}
	}
	Powerup = NoPowerup;
}

// 0x004CF530
void mcCarPickups::UsePowerup(bool backwards)
{
	if (CanUsePowerup())
		Shoot(backwards);
}

// 0x004CF550
void mcCarPickups::PassOn(int racer, int powerup)
{
	int index = Player;
	if (index & 0x80)
		index = (index & 0x7f) + PLAYERMGR->GetNumPlayers();
	Powerup = NoPowerup;
	if (NETMGR->IsActive()) {
		if (index == NETMGR->GetMyIndex() && index < racer)
			NETMGR->SendSwapAndTrigger(index, racer, powerup, RACESTATE->GetTime());
	} else {
		SwapAndTriggerPickup(index, racer, powerup);
	}
}

// 0x004CF5C0
void mcCarPickups::Bump(float impulse, const Vector3 &direction, int racer)
{
	int index = racer;
	if (index >= 0) {
		mcCar *car;
		if (index & 0x80) {
			index = index & 0x7f;
			car = OPPONENTMGR->GetOpponent(index)->Car;
			index += PLAYERMGR->GetNumPlayers();
		} else {
			car = PLAYERMGR->GetPlayer(index)->Car;
		}
		if (car->Pickups) {
			if (WeaponMode == MODE_3)
				PassOn(index, Powerup);
			if (HasFlag && FlagDelay <= 0.0f && Car->Pickups->GetActivePowerup() != PowerupShield) {
				int from = Player;
				if (from & 0x80)
					from = (from & 0x7f) + PLAYERMGR->GetNumPlayers();
				RACEMGR->Race->SwapFlag(from, index);
			}
		}
	} else if (HasFlag) {
		if (impulse > 30000.0f || (impulse > 15000.0f && Car->GetSim()->IsBike())) {
			const Vector3 &up = Car->Matrix.b;
			float scale = direction.Dot(up);
			if (scale < 0.0f)
				scale = 0.0f;
			if (impulse > scale + scale)
				TryLoseFlag();
		}
	}
}
