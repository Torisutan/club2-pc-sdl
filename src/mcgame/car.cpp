#include "mcgame/car.h"
#include "core/new.h"
#include "core/output.h"
#include "fx/track.h"
#include "mcai/brain.h"
#include "mcai/manager.h"
#include "mcai/opponent.h"
#include "mceffects/swptx.h"
#include "mcgame/caraudio.h"
#include "mcgame/cardamage.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "mcgame/input.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/pausemenu.h"
#include "mcgame/racebase.h"
#include "mcgame/racemgr.h"
#include "ph/archetype.h"
#include "ph/bound.h"
#include "ph/collider.h"
#include "ph/impact.h"
#include "ph/level.h"
#include "ph/material.h"
#include "vehicle/driver.h"
#include "vehicle/gyro.h"
#include "vehicle/manager.h"
#include "vehicle/stuck.h"
#include "vehicle/wheel.h"
#include "vehicle/wheelptx.h"


bool CarWeapons;                                         // 0x006993D8
bool InfiniteNitro;                                      // 0x006993D9

void operator delete[](void *block);

// 0x004D15B0
mcCar::mcCar()
{
	TrackCount = 0;
	Tracks = 0;
	WheelPtx = 0;
	Timer = 0;
	Pickups = 0;
	Player = 0;
	IsOpponent = false;
	Unknown7E = false;
	Removed = false;
}


// 0x004D1740
void mcCar::Update()
{
	for (int i = 0; i < TrackCount; i++)
		UpdateTracks(Tracks[i], Sim->Wheels[i]);
	if (WheelPtx && SWPTX->Birth)
		WheelPtx->Update();
	if (GetSim()->AirGravity != 0.0f && !Sim->OnGround() && Stuck && Stuck->State == vehStuck::STATE_FREE)
		Sim->GetICS()->Force.y += Sim->GetICS()->Mass * (GetSim()->AirGravity * -9.8f);
	if (Timer)
		Timer->Update();
	if (Pickups)
		Pickups->Update();
	if (GetSim()->Mode != vehCarSim::MODE_NEUTRAL) {
		if (GetSim()->Mode == vehCarSim::MODE_UNKNOWN2) {
			bool stays = false;
			if (IsOpponent) {
				aiBrain *brain = OPPONENTMGR->GetOpponent(Player)->Brain;
				if (brain && brain->Type == aiBrain::TYPE_COP)
					stays = true;
			}
			if (GetDamage()->Unknown60 <= 0.0f && !stays) {
				GetSim()->SetMode(vehCarSim::MODE_DRIVE);
				Damage->Reset();
				if (Driver)
					Driver->Reset();
				if (Audio)
					Audio->Reset();
				if (Stuck)
					Stuck->Reset();
				if (Gyro)
					Gyro->Reset();
				if (Sim->Fluid->IsActive()) {
					if (!IsOpponent) {
						mcRaceBase *race = RACEMGR->Race;
						if (!GAMESTATE->SimulationPaused && CurrentRace.NumViews < 2 && !IsDropRace(race->Type) && !NETMGR->IsActive() &&
							!race->Players[Player].Finished) {
							PAUSEMENU->Unknown62 = true;
							GAMESTATE->Post(mcGameStateBase::REQUEST_PAUSE_SIMULATION);
							PAUSEMENU->OpenPause(Player);
						} else {
							GetSim()->vehChassis::Reset();
						}
					} else {
						OPPONENTMGR->GetOpponent(Player)->Respawn();
					}
				} else {
					Matrix34 matrix;
					matrix.b.Set(YAXIS);
					matrix.a.Cross(GetSim()->Direction, matrix.b);
					matrix.a.Normalize();
					matrix.c.Cross(matrix.a, matrix.b);
					matrix.c.Normalize();
					phInertialCS *ics = Sim->GetICS();
					matrix.d.Set(ics->Matrix.d);
					ics->SetMatrix(matrix);
					GetSim()->StandUp();
				}
				Sim->Aero->Scale = 1.0f;
				Sim->Fluid->Reset();
				GetSim()->ProbeFlags |= 1;
			}
		} else if (GetSim()->Mode == vehCarSim::MODE_WIPEOUT) {
			if (GetDamage()->Unknown60 <= 0.0f) {
				GetSim()->SetMode(vehCarSim::MODE_DRIVE);
				if (Driver)
					Driver->Reset();
				if (Stuck)
					Stuck->Reset();
				if (Gyro)
					Gyro->Reset();
				Matrix34 matrix;
				matrix.b.Set(YAXIS);
				matrix.a.Cross(GetSim()->Direction, matrix.b);
				matrix.a.Normalize();
				matrix.c.Cross(matrix.a, matrix.b);
				matrix.c.Normalize();
				phInertialCS *ics = Sim->GetICS();
				matrix.d.Set(ics->Matrix.d);
				ics->SetMatrix(matrix);
				GetSim()->StandUp();
				Sim->Aero->Scale = 1.0f;
			}
		} else if (GetSim()->Mode == vehCarSim::MODE_DRIVE) {
			if (GetDamage()->Damage < GetDamage()->MaxDamage && GetSim()->IsBike() && Sim->GetICS()->Matrix.b.y < 0.3f) {
				GetSim()->SetMode(vehCarSim::MODE_WIPEOUT);
				if (Driver)
					Driver->Virtual2C(0);
				GetDamage()->Unknown60 = GetDamage()->WipeoutDelay;
				Displayf("mcCar::Update() -- WIPEOUT because of orientation");
			}
		}
	}
	if ((Input->Flags & mcInput::FLAG_HORN) && CarWeapons)
		GetModel()->FireMissile(false);
	if ((Input->Flags & mcInput::FLAG_HEADLIGHTS) && CarWeapons) {
		GetAudio()->GunFires = true;
		GetModel()->FireGuns(false);
	}
}


// 0x004D1D40
void mcCar::GetLocalVelocity(const Vector3 &position, Vector3 &velocity) const
{
	phInertialCS *ics;
	if (Sim && Sim->Collider && (ics = Sim->GetICS()) != 0)
		ics->GetLocalVelocity(position, velocity, 0);
	else
		velocity.Zero();
}

// 0x004D1DD0
mcCar::~mcCar()
{
	delete[] Tracks;
	delete WheelPtx;
	delete Timer;
	delete Pickups;
	if (vehManager::GetInstance() && !Removed)
		vehManager::GetInstance()->Remove(this);
}

// 0x004D1600
void mcCar::Reset()
{
	vehAutoCar::Reset();
	if (Model)
		Model->Reset();
	if (Damage)
		Damage->Reset();
	if (Audio)
		Audio->Reset();
	for (int i = 0; i < TrackCount; i++)
		Tracks[i].Reset();
	if (WheelPtx)
		WheelPtx->Reset();
	if (Timer)
		Timer->Reset();
	if (Pickups)
		Pickups->Reset();
}

// 0x004D1680
void mcCar::UpdateTracks(lvlTrackManager &tracks, const vehWheel &wheel)
{
	lvlTrackType type = lvlTrackNone;
	if (wheel.Sliding && wheel.Material && wheel.Material->GetPtxIndex(0) != vehWheelPtx::RULE_SPLASH)
		type = lvlTrackTire;
	if (GetSim()->IsBike()) {
		if (wheel.Slip < 0.9f)
			type = lvlTrackNone;
		else
			tracks.SetWheelWidth(wheel.Width * 0.33f);
	} else {
		tracks.SetWheelWidth(wheel.Width);
	}
	Vector3 position(wheel.ContactMatrix.d);
	position.y += 0.1f;
	tracks.Update(position, wheel.ContactMatrix.b, type);
}

// 0x004D1C70
bool mcCar::Virtual18(phImpact *impact, phInst *other)
{
	if (other) {
		if (Flags == other->Flags) {
			impact->NumContacts = 0;
			return false;
		}
		if (other->Archetype->Bound->IsForceField() && Sim->GetICS()->Velocity.y > 10.0f) {
			impact->NumContacts = 0;
			return false;
		}
	}
	if (Input)
		Input->Impact(impact, other);
	if (Driver && GetSim()->Mode == vehCarSim::MODE_DRIVE)
		Driver->Virtual30(impact, other);
	if (Damage) {
		if (!Unknown7E || (impact->ColliderA && (impact->ColliderA->Inst->Archetype->TypeFlags & 0x800)) ||
			(impact->ColliderB && (impact->ColliderB->Inst->Archetype->TypeFlags & 0x800)))
			Damage->Virtual28(impact, other);
	}
	return false;
}

// 0x004D1D80
void mcCar::Remove()
{
	PHLEVEL->DeleteObject(LevelIndex);
	GetModel()->Hide();
	if (vehManager::GetInstance())
		vehManager::GetInstance()->Remove(this);
	Removed = true;
}
