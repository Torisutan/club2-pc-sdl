#include "mcgame/racer.h"

#include "core/new.h"
#include "data/memory.h"
#include "data/resource.h"
#include "mcai/manager.h"
#include "mcai/opponent.h"
#include "mceffects/slipstream.h"
#include "mcgame/car.h"
#include "mcgame/carmodel.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "ph/bound.h"
#include "ph/collider.h"


mcRacerList *RACERS;

// 0x00469EB0
mcRacer::mcRacer()
{
	StartPosition.Zero();
	Resources = 0;
	ResourceNames = 0;
	Team = 0;
	Unknown28 = 0;
}

// 0x00469EE0
mcRacer::~mcRacer()
{
	if (RAILNETWORK)
		RAILNETWORK->Obstacles->Remove(this);
	delete Car;
	if (ResourceNames)
		ResourceNames->FUN_00614d90();
	ResourceNames = 0;
	if (Resources)
		FreeAligned(Resources);
	Resources = 0;
}

// 0x00469F40
void mcRacer::SetStartPosition(const Vector4 &start)
{
	StartPosition = start;

	Vector3 position, rotation;
	position.Set(start.x, start.y, start.z);
	Car->Sim->SetResetPosition(position);
	rotation.Set(0.0f, start.w, 0.0f);
	Car->Sim->SetResetRotation(rotation);
	Car->GetSim()->PlaceOnGround();
}

// 0x00469FD0
const Matrix34 &mcRacer::GetMatrix()
{
	return Car->Sim->GetICS()->Matrix;
}

// 0x00469FE0
const Vector3 &mcRacer::GetVelocity()
{
	return Car->Sim->GetICS()->Velocity;
}

// 0x00469FF0
float mcRacer::GetSize(Vector2 &size)
{
	const phBound *bound = Car->Sim->GetBound();
	size.x = bound->Max.x;
	size.y = bound->Max.z;
	return bound->GetRadius();
}

// 0x0046A020
int mcRacer::GetMode()
{
	return Car->GetSim()->Mode;
}

// 0x0046A030
void mcRacer::SetMode(int mode)
{
	Car->GetSim()->SetMode(mode);
}

// 0x0046A040
mcRacerList::mcRacerList()
{
	Count = 0;
}

// 0x0046A050
void mcRacerList::Init()
{
	Count = 0;
	for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
		if (PLAYERMGR->IsValid(i))
			Append(PLAYERMGR->GetPlayer(i));
		else
			Append(0);
	}
	mcRaceBase *race = RACEMGR->Race;
	for (i = 0; i < OPPONENTMGR->GetNumOpponents(); i++)
		if (race->OpponentInfo[i].Competitor)
			Append(OPPONENTMGR->GetOpponent(i));
}

// 0x0046A120
void mcRacerList::Remove(mcRacer *racer)
{
	Racers[Find(racer)] = 0;
}

// 0x0046A170
void mcRacer::Reset()
{
	Car->GetModel()->ResetDamage();
	Car->GetSim()->SSTurbo->Effect->Unknown118 = 0;
	SetStartPosition(StartPosition);
	Car->Reset();
	SetMode(vehCarSim::MODE_DRIVE);
	if (RAILNETWORK)
		RAILNETWORK->Obstacles->Remove(this);
}

// 0x0046A1D0
mcRacerList *mcRacerList::Create()
{
#line 34
	RACERS = NEW mcRacerList;
	return RACERS;
}

// 0x0046A200
void mcRacerList::Destroy()
{
	delete RACERS;
	RACERS = 0;
}
