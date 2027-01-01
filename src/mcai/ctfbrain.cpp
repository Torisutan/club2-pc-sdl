// The file name and the names are ours. The brain of an opponent in the race to capture the flag.
#include "mcai/racebrains.h"

#include <float.h>

#include "data/timemgr.h"
#include "mcai/carstuck.h"
#include "mcai/manager.h"
#include "mcai/pathgraph.h"
#include "mcgame/car.h"
#include "mcgame/carpickups.h"
#include "mcgame/racectf.h"
#include "mcgame/racemgr.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vector/mathutil.h"


// 0x004BCF80
aiTargetPlace::aiTargetPlace()
{
	Matrix.Zero();
	Velocity.Zero();
}

// 0x004BCFD0
aiCTFBrain::~aiCTFBrain()
{
}

// 0x004BD020
void aiCTFBrain::Init()
{
	RaceCTF = (mcRaceCTF *)RACEMGR->Race;
	Reset();
}

// 0x004BD040
void aiCTFBrain::Reset()
{
	aiBrain::Reset();
	Target = 0;
	StealthTime = 0.0f;
	SetState(STATE_CHASE, 0);
	Chase->FUN_004ba7b0(true);
	EscapeTime = -1.0f;
	EscapePosition.Zero();
	TargetAbove = false;
	OnFreeway = false;
	Place.SetPosition(Vector3(0.0f, 0.0f, 0.0f));
}

// Merged by LINK with aiDetonateBrain::CountCloser.
// 0x004BDA80
int aiCTFBrain::CountCloser(const Vector3 &position)
{
	int count = 0;
	float distance2 = GetPosition().Dist2(position);
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
		if (opponent->Brain->Type == TYPE_CTF) {
			aiObstacle *target = opponent->Brain->GetTarget();
			if (target && target->GetObstacleMatrix().d == position) {
				float distance = opponent->GetMatrix().d.Dist(position);
				if (distance < 10000.0f && distance < distance2)
					count++;
			}
		}
	}
	return count;
}

// 0x004BD0C0
const Vector3 &aiCTFBrain::FindFreeNode()
{
	unsigned short nodes[20];
	if (RAILNETWORK->GetRouter()->FindNodes(RaceCTF->FlagPosition, RaceCTF->GoalPosition, nodes)) {
		for (unsigned short *node = nodes; *node != 0xffff; node++)
			if (!CountCloser(RAILNETWORK->GetNode(*node)->Position))
				return RAILNETWORK->GetNode(*node)->Position;
	}
	return RaceCTF->GoalPosition;
}

// 0x004BD150
aiCTFBrain::aiCTFBrain(aiOpponent *opponent) : aiBrain(opponent, 0, 0)
{
	Type = TYPE_CTF;
	RaceCTF = 0;
	Reset();
}

// 0x004BD1B0
void aiCTFBrain::UpdateState()
{
	if (GetCar()->Pickups->HasFlag) {
		Place.SetPosition(RaceCTF->GoalPosition);
		Target = &Place;
		ChangeState(STATE_CHASE, 0);
	} else if (RaceCTF->FlagVisible) {
		Place.SetPosition(RaceCTF->FlagPosition);
		Target = &Place;
		ChangeState(STATE_CHASE, 0);
	} else {
		mcRacer *racer = RaceCTF->GetCarrier();
		Target = racer;
		if (Target) {
			int team = RaceCTF->UnknownAC();
			if (RaceCTF->IsTeamRace() && team == GetOpponent()->GetTeam()) {
				// The flag is with the own team: look for someone who is near it and whom nobody else follows.
				const Vector3 &position = Target->GetObstacleMatrix().d;
				Target = 0;
				racer = 0;
				for (int i = 0; i < RACERS->Count; i++) {
					mcRacer *other = RACERS->Racers[i];
					if (other->Team != team && other->Car->Matrix.d.Dist2(position) < 10000.0f
						&& !CountCloser(other->GetObstacleMatrix().d)) {
						Target = other;
						racer = other;
						break;
					}
				}
				if (!Target) {
					Place.SetPosition(FindFreeNode());
					Target = &Place;
				}
			} else if (CountCloser(Target->GetObstacleMatrix().d) > 2) {
				Place.SetPosition(FindFreeNode());
				Target = &Place;
			}
			if (racer && racer->Car->Pickups->GetActivePowerup() == mcCarPickups::PowerupStealthMode) {
				StealthTime -= datTimeManager::GetSeconds();
				if (StealthTime < 0.0f) {
					StealthTime = 2.0f;
					Place.SetPosition(Target->GetObstacleMatrix().d);
				}
				Target = &Place;
			} else {
				StealthTime = 0.0f;
			}
			Vector3 offset;
			offset.Subtract(GetPosition(), Target->GetObstacleMatrix().d);
			if (offset.Mag2() < 2500.0f)
				ChangeState(STATE_ATTACK, aiStateAttack::COP_RAM);
			else
				ChangeState(STATE_CHASE, 0);
		}
	}
	UpdatePersonality();
}

// 0x004BD490
void aiCTFBrain::UpdateEscape()
{
	unsigned short index = RAILNETWORK->GetRouter()->FindRoad(GetPosition(), 0, 0, FLT_MAX);
	aiRoad *road = 0;
	if (index != aiPathPoint::NoRoad) {
		road = RAILNETWORK->GetRoad(index);
		if (road->Type == aiRoad::TYPE_FREEWAY) {
			EscapeTime = 8.0f;
			OnFreeway = true;
		} else {
			road = 0;
		}
	}
	if (OnFreeway) {
		if (road) {
			for (int i = 0; i < road->NumNeighbors; i++) {
				aiRoad *neighbor = RAILNETWORK->GetRoad(road->Neighbors[i]);
				if (neighbor->Type != aiRoad::TYPE_FREEWAY) {
					EscapePosition.x = neighbor->Center.x;
					EscapePosition.y = 0.0f;
					EscapePosition.z = neighbor->Center.y;
					EscapePosition.y = GetPosition().y;
				}
			}
		}
		Goal.Clear();
		Goal.Position.Set(EscapePosition);
		Goal.Direction.Subtract(Goal.Position, GetPosition());
		Goal.Direction.Normalize();
	} else {
		bool isNew = false;
		if (Target && EscapeTime <= 0.0f) {
			Vector3 offset;
			offset.Subtract(GetPosition(), Target->GetObstacleMatrix().d);
			float distance = sqrtf(offset.z * offset.z + offset.x * offset.x);
			if (distance < 50.0f) {
				float height = Target->GetObstacleMatrix().d.y - GetPosition().y;
				if (height > 2.5f && height / distance > 0.5f) {
					EscapeTime = 6.0f;
					TargetAbove = true;
					isNew = true;
				}
			}
		}
		aiCarStuck *stuck = Opponent->Stuck;
		if (EscapeTime <= 0.0f && stuck->TakeTeleport())
			EscapeTime = 17.0f;
		if (!(EscapeTime > 0.0f))
			return;
		if (TargetAbove && !isNew) {
			EscapePosition.Set(EscapePosition);          // stays as it is
		} else {
			Vector3 best(ORIGIN);
			float bestDistance = -99999999.0f;
			for (int i = 0; i < 13; i++) {
				float angle = i * (2.0f * 3.14159265f / 13.0f);
				Vector3 direction((float)cos(angle), 0.0f, (float)sin(angle));
				Vector3 start(GetPosition());
				start.y += 1.0f;
				Vector3 end;
				end.AddScaled(start, direction, 150.0f);
				phSegment segment;
				segment.Set(GetPosition(), end);
				phIntersection intersection;
				if (PHLEVEL->TestSegment(&segment, &intersection, 0, 0x1f)) {
					float distance = intersection.Distance * 150.0f;
					// A slope that the car can drive up is better than a free way.
					if (TargetAbove && intersection.Normal.y > 0.5f && intersection.Normal.y < 0.91f)
						distance = 300.0f - distance;
					if (distance > bestDistance) {
						bestDistance = distance;
						best.AddScaled(start, direction, distance);
					}
				} else if (150.0f > bestDistance) {
					bestDistance = 150.0f;
					best = end;
				}
			}
			EscapePosition.Set(best);
		}
		Goal.Clear();
		Goal.Position.Set(EscapePosition);
		Goal.Direction.Subtract(Goal.Position, GetPosition());
		Goal.Direction.Normalize();
	}
	EscapeTime -= datTimeManager::GetSeconds();
	if (EscapeTime <= 0.0f) {
		TargetAbove = false;
		OnFreeway = false;
	}
}

// 0x004BD9B0
void aiCTFBrain::Virtual30()
{
	UpdateEscape();
}
