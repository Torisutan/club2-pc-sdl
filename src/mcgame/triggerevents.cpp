// The kinds of things that a trigger does. The names are ours, and so is the file name.
#include "mcgame/triggerevent.h"

#include "core/output.h"
#include "mcai/ambienttraffic.h"
#include "mcai/cop.h"
#include "mcai/copheli.h"
#include "mcai/manager.h"
#include "mcai/railnetwork.h"
#include "mcai/trafficcontrol.h"
#include "mcaudio/mcsoundfxarea.h"
#include "mcbanger/bangermgr.h"
#include "mcgame/mcdata.h"
#include "mcgame/racebase.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mcped/ped.h"
#include "mcped/pedmgr.h"


// 0x005165A0
void mcTrafficTriggerEvent::FireTrigger()
{
	mcTriggerEvent::FireTrigger();
	switch (Type) {
	case CROSS_TRAFFIC:
		if (Control->CrossTraffic != -1) {
			Control->StartCrossTraffic(LightTime, Sequence, 0);
		} else {
			Errorf("mcTrafficTriggerEvent:FireTrigger - cross traffic selected where it can't happen, road %d", Control->Intersection);
			Control->StartRoundRobin(LightTime, Sequence, 0);
		}
		Displayf(" FIREE Cross Traffic Light Seq:%d , Id : %d , Xtraf %d, Time %f", Sequence, Control->Indices[Sequence],
			Control->CrossLights[Sequence], LightTime);
		break;
	case ROUND_ROBIN:
		Control->StartRoundRobin(LightTime, Sequence, 0);
		Displayf(" FIREE Round Robbin Light Seq:%d , Id : %d , Xtraf %d, Time %f", Sequence, Control->Indices[Sequence],
			Control->CrossLights[Sequence], LightTime);
		break;
	}
}

// 0x00516670
void mcTrafficTriggerEvent::Update(float time)
{
	if (Time <= time) {
		FireTrigger();
		Done = 1;
	}
}

// 0x005166A0
void mcAmbientTriggerEvent::FireTrigger()
{
	mcTriggerEvent::FireTrigger();
	if (CurrentRace.AmbientDensity != 0 && CurrentRace.Unknown162)
		TRAFFIC->RaceVehicles[Index + FirstVehicle].Trigger();
	Displayf(" FIREEEEEEEEEEEEEEE Ambient Vehicle loudly...........");
}

// 0x00516670
void mcAmbientTriggerEvent::Update(float time)
{
	if (Time <= time) {
		FireTrigger();
		Done = 1;
	}
}

// 0x005166F0
void mcBangerTriggerEvent::FireTrigger()
{
	mcTriggerEvent::FireTrigger();
	mcBangerManager::Get()->GetRaceBanger(Index).PlayAnimation(0);
	Displayf(" FIREE Banger %d, Anim ", Index);
}

// 0x00516730
void mcBangerTriggerEvent::Update(float time)
{
	Time -= time;
	if (Time <= 0.0f) {
		FireTrigger();
		Done = 1;
	}
}

// 0x00516760
bool mcOpponentTriggerEvent::IsValid()
{
	return OPPONENTMGR->NumOpponents > Index;
}

// 0x00516780
void mcOpponentTriggerEvent::FireTrigger()
{
	mcTriggerEvent::FireTrigger();
	Displayf(" FIREE Opponent %d ", Index);
	if (IsValid()) {
		aiBrain *brain = OPPONENTMGR->GetOpponent(Index)->Brain;
		int state = aiBrain::STATE_IDLE;
		switch (brain->Type) {
		case aiBrain::TYPE_COP:
			switch (Type) {
			case PATROL_ROUTE:
				((aiCop *)brain)->FUN_004b1370();
				return;
			default:
				((aiCop *)brain)->PatrolRoads();
				return;
			}
		case aiBrain::TYPE_HOOKMAN:
		case aiBrain::TYPE_RACE:
			switch (Type) {
			case NITRO:
				brain->UseNitro();
				return;
			default:
				state = aiBrain::STATE_RACE;
				break;
			}
			break;
		}
		brain->SetState(state, 0);
	}
}

// 0x00516730
void mcOpponentTriggerEvent::Update(float time)
{
	Time -= time;
	if (Time <= 0.0f) {
		FireTrigger();
		Done = 1;
	}
}

// 0x00516800
void mcOpponentTriggerEvent::Reset()
{
	SetDone();
	ResetTime();
	if (IsValid()) {
		aiBrain *brain = OPPONENTMGR->GetOpponent(Index)->Brain;
		switch (brain->Type) {
		case aiBrain::TYPE_COP:
			((aiCop *)brain)->Idle();
			break;
		}
	}
}

// 0x00516840
void mcSoundTriggerEvent::FireTrigger()
{
	mcTriggerEvent::FireTrigger();
	mcRaceBase *race = RACEMGR->Race;
	mcSoundFxArea *sound = race->GetSoundArea(Index);
	if (sound)
		sound->Play();
	Displayf(" FIREE Sound %d ", Index);
}

// 0x00516730
void mcSoundTriggerEvent::Update(float time)
{
	Time -= time;
	if (Time <= 0.0f) {
		FireTrigger();
		Done = 1;
	}
}

// 0x00516880
void mcSoundTriggerEvent::Reset()
{
	SetDone();
	ResetTime();
	mcRaceBase *race = RACEMGR->Race;
	mcSoundFxArea *sound = race->GetSoundArea(Index);
	if (sound)
		sound->SetOnDemand();
}

// 0x005168B0
void mcCopHeliTriggerEvent::FireTrigger()
{
	if (!CurrentRace.Unknown159) {
		mcTriggerEvent::FireTrigger();
		mcRaceBase *race = RACEMGR->Race;
		race->GetHelicopter(Index)->Enable();
		Displayf(" FIREEEEEEEEEEEEEEE CopHeli Vehicle loudly...........");
	}
}

// 0x00516670
void mcCopHeliTriggerEvent::Update(float time)
{
	if (Time <= time) {
		FireTrigger();
		Done = 1;
	}
}

// 0x005168F0
mcPedTriggerEvent::mcPedTriggerEvent()
{
	Index = -1;
}

// 0x00516910
void mcPedTriggerEvent::FireTrigger()
{
	mcTriggerEvent::FireTrigger();
	if (CurrentRace.Unknown164 && CurrentRace.PedestrianDensity != 0)
		PEDMGR->RacePeds[Index]->ResetControlled();
	Displayf(" FIREEEEEEEEEEEEEEE Ped loudly...........");
}

// 0x00516670
void mcPedTriggerEvent::Update(float time)
{
	if (Time <= time) {
		FireTrigger();
		Done = 1;
	}
}

// 0x00516950
void mcTrafficTriggerEvent::Reset()
{
	SetDone();
	ResetTime();
}

// 0x00516950
void mcAmbientTriggerEvent::Reset()
{
	SetDone();
	ResetTime();
}

// 0x00516950
void mcBangerTriggerEvent::Reset()
{
	SetDone();
	ResetTime();
}

// 0x00516950
void mcCopHeliTriggerEvent::Reset()
{
	SetDone();
	ResetTime();
}

// 0x00516950
void mcPedTriggerEvent::Reset()
{
	SetDone();
	ResetTime();
}
