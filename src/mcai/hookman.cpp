// The names are ours, and so is the name of the file: the exe has the code after that of copheli.cpp.
#include "mcai/hookman.h"

#include "core/output.h"
#include "data/timemgr.h"
#include "mcai/carinput.h"
#include "mcai/cop.h"
#include "mcai/manager.h"
#include "mcai/opponent.h"
#include "mcai/pathgraph.h"
#include "mcaudio/mcaudiomgr.h"
#include "mceffects/mcspotlight.h"
#include "mcgame/car.h"
#include "mcgame/carmodel.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/progressmanager.h"


// How close a player has to come before he can follow.
static float MaxFollowDistance = 50.0f;
static float MaxFollowHeight = 5.0f;

bool aiHookman::NobodyFollows;

// 0x004AF310
aiHookman::aiHookman(aiOpponent *opponent, aiPathGraph *cruiseGraph, aiPathGraph *followGraph)
	: aiBrain(opponent, cruiseGraph, 0)
{
	Type = TYPE_HOOKMAN;
	CruiseGraph = cruiseGraph;
	FollowGraph = followGraph;
	Follower = 0;
	FollowState = FOLLOW_NONE;
	FollowMaxDist2 = 200.0f * 200.0f;
	FollowCountdown = 5.0f;
	OnlyFollow = false;
	CatchUpTime = 0.0f;
	CopTime = 0.0f;
	Race->Unknown0A8 = false;
}

// 0x004AF3B0
aiHookman::~aiHookman()
{
}

// 0x004AF3D0
void aiHookman::Init()
{
	Scanner.Offset = 40.0f;
	Scanner.Radius = 40.0f;
	Scanner.TurnSpeed = 3.0f;
	Chase->FUN_004ba790(false);
	PushToLine = true;
	PushScale = 7.5f;
}

// 0x004AF410
bool aiHookman::IsOnMap()
{
	return NobodyFollows || FollowState != FOLLOW_NONE ? true : false;
}

// 0x004AF430
void aiHookman::UpdateBeforeStart()
{
	StopAtPosition();
	SaveGoal();
}

// 0x004AF440
void aiHookman::UpdateGoal()
{
	aiBrain::UpdateGoal();
	if (OnlyFollow && FollowState != FOLLOW_STARTS && FollowState != FOLLOW_RACE)
		StopAtPosition();
}

// 0x004AF470
void aiHookman::UpdateState()
{
	Scanner.Update(GetMatrix());
	CopTime -= datTimeManager::GetSeconds();
	if (CopTime < 0.0f)
		CopTime = 0.0f;
	for (int i = 0; i < aiCopMgr::GetNumCops(); i++) {
		if (Scanner.IsInside(aiCopMgr::GetCop(i)->GetPosition())) {
			CopTime = 5.0f;
			break;
		}
	}
	GetCar()->GetModel()->Unknown965C = IsOnMap();

	if (Follower && FollowState != FOLLOW_NONE) {
		if (FollowState == FOLLOW_STARTS) {
			bool ready = true;
			if (!OnlyFollow)
				ready = State->AtEnd;
			if (ready) {
				Displayf("follow start found, go to follow race");
				Race->SetPathGraph(FollowGraph);
				SetState(STATE_RACE, 0);
				GetInput()->HandbrakeAllowed = true;
				FollowGraph->Reset();
				State->Restart();
				FollowState = FOLLOW_RACE;
			}
		}
		if (FollowState == FOLLOW_RACE && State->AtEnd)
			FollowState = FOLLOW_DONE;

		float distance = GetPosition().FlatDist(Follower->GetMatrix().d);
		if (distance * distance > FollowMaxDist2) {
			CatchUpTime -= datTimeManager::GetSeconds();
			if (CatchUpTime < 0.0f) {
				Lost = true;
				if (!NobodyFollows) {
					AUDIOMGR->LeaveRace();
					NobodyFollows = true;
					PROGRESSMGR->ForgetHookman();
					Follower->Car->GetSim()->UpdateLocks();
				}
			}
		} else {
			CatchUpTime = FollowCountdown;
		}
		DistanceToPlayer = distance;
	} else if (FollowState == FOLLOW_NONE) {
		for (int i = 0; i < CurrentRace.NumPlayers; i++) {
			if (!PLAYERMGR->IsValid(i))
				continue;
			mcPlayer *player = GetPlayer(i);
			if (GetPosition().FlatDist2(player->GetMatrix().d) < MaxFollowDistance * MaxFollowDistance &&
				fabsf(GetPosition().y - player->GetMatrix().d.y) < MaxFollowHeight &&
				player->Car->GetModel()->GetHeadlight(0)->HighBeam && NobodyFollows) {
				PROGRESSMGR->SelectHookman((unsigned char)Opponent->Index);
				player->Car->GetSim()->UpdateLocks();
				NobodyFollows = false;
				if (!FollowGraph) {
					FollowState = FOLLOW_DONE;
				} else if (CopTime == 0.0f) {
					Follower = GetPlayer(i);
					PathGraph = FollowGraph;
					PathGraph->Reset();
					if (CruiseGraph) {
						Chase->SetRoads(FollowGraph->GetCurrentIsect(), FollowGraph->GetNextIsect());
						SetState(STATE_CHASE, 0);
						GetInput()->HandbrakeAllowed = true;
						FollowState = FOLLOW_STARTS;
						CatchUpTime = FollowCountdown;
					} else {
						Race->SetPathGraph(FollowGraph);
						SetState(STATE_RACE, 0);
						GetInput()->HandbrakeAllowed = true;
						FollowGraph->Reset();
						State->Restart();
						FollowState = FOLLOW_RACE;
						CatchUpTime = FollowCountdown;
					}
				}
				break;
			}
		}
	}
}

// 0x004AF8B0
void aiHookman::ResetCar()
{
	GetCar()->Reset();
}

// 0x004AF8C0
void aiHookman::RestartCruise()
{
	Follower = 0;
	NobodyFollows = true;
	Lost = false;
	CatchUpTime = 0.0f;
	Clear();
	SetSpeed(GetOpponent()->GetInitialSpeed());
	GetCar()->GetModel()->GetHeadlight(0)->HighBeam = false;
	GetCar()->GetModel()->GetHeadlight(1)->HighBeam = false;
	CopTime = 0.0f;
	Scanner.Reset();
	if (CruiseGraph) {
		CruiseGraph->Reset();
		PathGraph = CruiseGraph;
	} else {
		PathGraph = FollowGraph;
	}
	if (FollowGraph)
		FollowGraph->Reset();
	FollowState = FOLLOW_NONE;
	SetState(STATE_PATROL_ROUTE, 0);
	GetInput()->HandbrakeAllowed = false;
	Race->Restart();
	Chase->Restart();
	Displayf("current path graph %p, isect %p", PathGraph, PathGraph->GetCurrentIsect());
	GetCar()->GetBackward().Print("c after restart cruise", true);
	GetCar()->GetPosition().Print("d after restart cruise", true);
}

// 0x004AF9F0
bool aiHookman::GetPatrolTarget(Vector3 &position)
{
	if (FollowState == FOLLOW_NONE) {
		PatrolRoute->GetTarget(position);
		return true;
	}
	return false;
}

// 0x004AFA20
bool aiHookman::HasEscaped()
{
	return FollowState == FOLLOW_DONE;
}

// 0x004AFA30
bool aiHookman::FUN_004afa30()
{
	return FollowState == FOLLOW_STARTS || FollowState == FOLLOW_RACE || FollowState == FOLLOW_DONE;
}

// 0x004AFA50
bool aiHookman::FUN_004afa50()
{
	return FollowState == FOLLOW_NONE;
}

// 0x004AFA60
bool aiHookman::FUN_004afa60()
{
	if (FUN_004afa30() && CatchUpTime < FollowCountdown)
		return true;
	return false;
}

// 0x004AFAB0
void aiHookman::Reset()
{
	RestartCruise();
}

// 0x004AFAC0
void aiHookman::Cruise()
{
	ResetCar();
	RestartCruise();
}
