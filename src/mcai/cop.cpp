// The names are ours, and so is the name of the file: the exe has the code after that of opponent.cpp.
#include "mcai/cop.h"

#include "data/random.h"
#include "data/timemgr.h"
#include "mcai/opponent.h"
#include "mcai/pathgraph.h"
#include "mcai/railnetwork.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcgame/caraudio.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/racestate.h"
#include "vector/mathutil.h"
#include "vector/vector2.h"


float aiCop::TurnSpeed = 2.0f;
float aiCop::ChaseScanRadius = 20.0f;
float aiCop::ScanRadius = 70.0f;
float aiCop::LoseDistance = 150.0f;
float aiCop::AttackDistance = 20.0f;
float aiCop::StopSpeed = 1.0f;
float aiCop::SurpriseLoseDistance = 1000.0f;
float aiCop::SurpriseLoseTime = 20.0f;
float aiCop::RemoveDistance = 500.0f;

// 0x004B12C0
aiCop::~aiCop()
{
	aiCopMgr::RemoveCop(this);
}

// 0x004B12F0
void aiCop::Init()
{
	Mode = MODE_IDLE;
	NumSightings = 0;
	Pursuit.Clear();
}

// 0x004B1310
void aiCop::Idle()
{
	Mode = MODE_IDLE;
	SetState(STATE_IDLE, 0);
}

// 0x004B1330
void aiCop::Wait()
{
	Mode = MODE_WAIT;
	SetState(STATE_IDLE, 0);
}

// 0x004B1350
void aiCop::PatrolRoads()
{
	Mode = MODE_PATROL_ROUTE;
	SetState(STATE_PATROL_ROUTE, 0);
}

// 0x004B1370
void aiCop::FUN_004b1370()
{
	if (PathGraph) {
		Mode = MODE_RACE;
		SetState(STATE_RACE, 0);
		PathGraph->Reset();
		State->Restart();
	} else {
		Mode = MODE_CHASE;
		SetState(STATE_CHASE, 0);
	}
}

// 0x004B13C0
void aiCop::StartPatrol()
{
	Mode = MODE_PATROL;
	Pursuit.Clear();
	Scanner.Reset();
	SetState(STATE_PATROL, 0);
}

// 0x004B1400
void aiCop::UpdateCar()
{
	if (Mode == MODE_RACE) {
		if (State->AtEnd)
			PatrolRoads();
		return;
	}
	LightTime += (int)(datTimeManager::GetSeconds() * 1000.0f);
	mcCarModel *model = GetCar()->GetModel();
	mcCarAudio *audio = GetCar()->GetAudio();
	switch (Mode) {
	case MODE_CHASE:
	case MODE_ATTACK:
		if (LightTime & 0x100) {
			model->SetLights(1, true);
			model->SetLights(2, false);
		} else {
			model->SetLights(1, false);
			model->SetLights(2, true);
		}
		if (LightTime & 0x40) {
			if (LightTime & 0x100)
				model->SetLights(0x400, true);
			else
				model->SetLights(0x800, true);
		} else {
			model->SetLights(0x400, false);
			model->SetLights(0x800, false);
		}
		model->UnknownA164 = true;
		audio->SetSiren(true);
		break;
	default:
		model->UnknownA164 = false;
		audio->SetSiren(false);
		break;
	}
}

// 0x004B1520
bool aiCop::IsNear(const aiPursuit *pursuit)
{
	return Mode != MODE_WAIT && GetPosition().FlatDist(pursuit->Racer->GetPosition()) < SurpriseLoseDistance;
}

// 0x004B1580
void aiCop::ResetLights()
{
	mcCarModel *model = GetCar()->GetModel();
	model->SetLights(3, true);
	model->SetLights(0x400, false);
	model->SetLights(0x800, false);
}

// 0x004B15C0
bool aiCop::GetPatrolTarget(Vector3 &position)
{
	if (Mode != MODE_PATROL_ROUTE) {
		position.Set(0.0f, 0.0f, 0.0f);
		return true;
	}
	return PatrolRoute->GetTarget(position);
}

// 0x004B15F0
aiObstacle *aiCop::GetTarget()
{
	switch (Mode) {
	case MODE_SURPRISE:
	case MODE_RESPAWNED:
	case MODE_CHASE:
	case MODE_ATTACK:
		return Pursuit.Racer;
	}
	return 0;
}

// 0x004B1610
void aiCop::Scan()
{
	NumSightings = 0;
	Vector3 center = GetPosition();
	switch (Mode) {
	case MODE_WAIT:
		Scanner.Offset = ScanRadius;
		Scanner.Radius = ScanRadius;
		break;
	case MODE_PATROL:
	case MODE_PATROL_ROUTE:
		Scanner.Offset = ScanRadius;
		Scanner.Radius = ScanRadius;
		break;
	case MODE_SURPRISE:
	case MODE_RESPAWNED:
	case MODE_CHASE:
		Scanner.Offset = 0.0f;
		Scanner.Radius = ChaseScanRadius;
		if (Pursuit.Racer->GetObstacleMatrix().d.FlatDist(GetPosition()) < ChaseScanRadius * 2.0f + 5.0f) {
			center = Pursuit.Racer->GetPosition();
		} else {
			center = GetPosition();
			Vector3 offset;
			offset.Scale(GetMatrix().c, ChaseScanRadius);
			center.Subtract(offset);
		}
		break;
	case MODE_ATTACK:
		Scanner.Offset = 0.0f;
		Scanner.Radius = 0.0f;
		center = Pursuit.Racer->GetPosition();
		break;
	default:
		return;
	}
	Scanner.TurnSpeed = TurnSpeed;
	Scanner.Update(GetMatrix(), center);

	int i;
	for (i = 0; i < CurrentRace.NumPlayers && NumSightings < MaxSightings; i++) {
		if (PLAYERMGR->IsValid(i)) {
			mcPlayer *player = GetPlayer(i);
			if (player->Car->GetSim()->Mode == vehCarSim::MODE_DRIVE && player->Car->Pickups->GetActivePowerup() != 4 &&
				Scanner.IsInside(player->GetPosition())) {
				Sightings[NumSightings].Racer = player;
				Sightings[NumSightings].IsPlayer = true;
				NumSightings++;
			}
		}
	}
	if (!AttackPlayersOnly) {
		for (i = 0; i < OPPONENTMGR->GetNumOpponents() && NumSightings < MaxSightings; i++) {
			aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
			if (opponent->Kind != aiOpponent::KIND_COP && opponent->Car->GetSim()->Mode == vehCarSim::MODE_DRIVE) {
				mcRacer *racer = opponent;
				if (Scanner.IsInside(racer->GetPosition())) {
					Sightings[NumSightings].Racer = racer;
					Sightings[NumSightings].IsPlayer = false;
					NumSightings++;
				}
			}
		}
	}

	mcRacer *last = Pursuit.Racer;
	for (i = 0; i < NumSightings; i++) {
		int level = aiCopMgr::GetLevel(&Sightings[i]);
		if (level > Pursuit.Level) {
			Pursuit.Racer = Sightings[i].Racer;
			Pursuit.Level = level;
			aiCopMgr::AddPursuit(&Pursuit);
		} else {
			aiPursuit *pursuit = aiCopMgr::FindPursuit(Sightings[i].Racer);
			if (pursuit && pursuit->Level > Pursuit.Level) {
				Pursuit.Racer = Sightings[i].Racer;
				Pursuit.Level = level;
			}
		}
	}
	if (Pursuit.Racer != last)
		ModeTime = 0.0f;
	else
		ModeTime += datTimeManager::GetSeconds();
}

// 0x004B19E0
void aiCop::CallOthers()
{
	aiPursuit *pursuit = aiCopMgr::FindPursuit(Pursuit.Racer);
	if (pursuit && pursuit->Racer)
		aiCopMgr::CallCops(this, pursuit);
}

// 0x004B1A10
bool aiCop::Join(const aiPursuit *pursuit)
{
	if (Pursuit.Racer == pursuit->Racer)
		return true;
	if (Pursuit.Level < pursuit->Level && Mode != MODE_ATTACK && Opponent->Car->GetSim()->Mode == vehCarSim::MODE_DRIVE) {
		if (pursuit->Racer && pursuit->Racer->Virtual14() == 0)
			AUDIOMGR->FUN_0052b3a0(true);
		Pursuit = *pursuit;
		return true;
	}
	return false;
}

// 0x004B1A90
void aiCop::FindRespawnRail(int depth, const aiRoad *road, const Matrix34 &matrix, const Vector2 &position, const Vector2 &direction,
	float minCos, unsigned short *rail, float *distance, int *tries)
{
	for (int i = 0; i < road->NumNeighbors; i++) {
		aiRoad *neighbor = RAILNETWORK->GetRoad(road->Neighbors[i]);
		Vector2 way(neighbor->Center.x - position.x, neighbor->Center.y - position.y);
		float invLength = way.InvMag();
		way.Scale(invLength);
		float cos = -(way.x * direction.x + way.y * direction.y);
		if (minCos < 0.0f)
			cos = 1.0f;
		if (cos > minCos) {
			for (int j = 0; j < neighbor->NumRails; j++) {
				unsigned short index = neighbor->Rails[j];
				aiRail *next = RAILNETWORK->GetRail(index);
				if (!(next->Flags & aiRail::FLAG_SIDEWALK)) {
					if (--*tries <= 0)
						return;
					const Vector3 &start = RAILNETWORK->GetNode(next->StartNode)->Position;
					if (matrix.d.Dist2(start) > 300.0f * 300.0f && aiCopMgr::IsRespawnAllowed(start)) {
						float nextDistance = RAILNETWORK->Router->FindDistance(next, matrix.d) / cos;
						if (nextDistance < *distance) {
							*distance = nextDistance;
							*rail = index;
						}
					}
				}
			}
			if (depth)
				FindRespawnRail(depth - 1, neighbor, matrix, position, direction, minCos, rail, distance, tries);
			if (*tries <= 0)
				return;
		}
	}
}

// 0x004B1CB0
aiCop::aiCop(aiOpponent *opponent, aiPathGraph *pathGraph, aiShortcut *preRacePath, bool respawn, bool attackPlayersOnly, bool alongside,
	bool block, bool nudge, bool ram)
	: aiBrain(opponent, pathGraph, preRacePath)
{
	Type = TYPE_COP;
	Mode = MODE_IDLE;
	NumSightings = 0;
	Pursuit.Clear();
	LightTime = 0;
	RespawnCop = respawn;
	AttackPlayersOnly = attackPlayersOnly;
	Behaviours[ALONGSIDE] = alongside;
	Behaviours[BLOCK] = block;
	Behaviours[NUDGE] = nudge;
	Behaviours[RAM] = ram;
	NumBehaviours = 0;
	for (int i = 0; i < NUM_BEHAVIOURS; i++)
		if (Behaviours[i])
			NumBehaviours++;
	aiCopMgr::AddCop(this);
}

// 0x004B1DE0
void aiCop::Reset()
{
	if (PathGraph)
		PathGraph->Reset();
	if (PreRacePath) {
		Mode = MODE_SHORTCUT;
		SetState(STATE_SHORTCUT, 0);
		State->Restart();
		SetSpeed(GetOpponent()->GetInitialSpeed());
	} else if (GetOpponent()->Enabled) {
		Mode = MODE_PATROL_ROUTE;
		SetState(STATE_PATROL_ROUTE, 0);
		SetSpeed(GetOpponent()->GetInitialSpeed());
	} else {
		Mode = MODE_WAIT;
		SetState(STATE_IDLE, 0);
	}
	NumSightings = 0;
	Pursuit.Clear();
	Scanner.Reset();
	LightTime = 0;
	ResetLights();
	Clear();
	RaceLine = 0;
}

// 0x004B1EA0
void aiCop::UpdateBeforeStart()
{
	if (Mode == MODE_RACE || Mode == MODE_PATROL_ROUTE) {
		aiBrain::UpdateGoal();
	} else if (Mode == MODE_IDLE || Mode == MODE_WAIT) {
		aiBrain::UpdateBeforeStart();
	} else if (Mode == MODE_SHORTCUT) {
		float time = RACESTATE->GetTime();
		aiBrain::UpdateGoal();
		if (Shortcut->AtEnd || time > -0.1f)
			Wait();
	}
}

// The position on the map.
inline void SetFlat(Vector2 &out, const Vector3 &v)
{
	out.x = v.x;
	out.y = v.z;
}

// 0x004B1F20
bool aiCop::Respawn()
{
	int index = 0;
	if (CurrentRace.NumPlayers > 1)
		index = irand() % CurrentRace.NumPlayers;
	mcPlayer *player = GetPlayer(index);
	const Vector3 &playerPosition = player->GetObstacleMatrix().d;
	if (!(playerPosition.Dist2(GetPosition()) < 300.0f * 300.0f) && aiCopMgr::IsRespawnAllowed(player->GetMatrix().d)) {
		const Vector3 &back = player->GetObstacleMatrix().c;
		Vector2 position;
		SetFlat(position, playerPosition);
		Vector2 direction;
		SetFlat(direction, back);
		float speed = player->GetVelocity().Length();
		float minCos;
		if (speed < 60.0f * MPH)
			minCos = -1.0f;
		else
			minCos = speed / sqrtf(speed * speed + (60.0f * MPH) * (60.0f * MPH));

		int playerRail = RAILNETWORK->FindRail(playerPosition);
		if (playerRail >= 0) {
			aiRail *lastRail = RAILNETWORK->GetRail(playerRail);
			aiRoad *road = RAILNETWORK->GetRoad(lastRail->Road);
			if (road->Type == aiRoad::TYPE_ROAD || road->Type == aiRoad::TYPE_FREEWAY) {
				int i;
				for (i = 0; i < road->NumRails; i++)
					if (!(RAILNETWORK->GetRail(road->Rails[i])->Flags & aiRail::FLAG_SIDEWALK))
						break;
				if (i != road->NumRails) {
					unsigned short rail = 0xffff;
					float distance = 500.0f;
					int tries = 100;
					FindRespawnRail(2, road, player->GetObstacleMatrix(), position, direction, minCos, &rail, &distance, &tries);
					if (rail != 0xffff) {
						aiRailNode *node = RAILNETWORK->GetNode(RAILNETWORK->GetRail(rail)->StartNode);
						Matrix34 matrix;
						matrix.Identity();
						matrix.d.Set(node->Position);
						matrix.RotateY((float)(atan2(node->Direction.x, node->Direction.z) + PI));
						Vector3 velocity = matrix.c * (-120.0f * MPH);
						Opponent->Car->Reset();
						Teleport(matrix, velocity);
						Pursuit.Racer = player;
						Mode = MODE_RESPAWNED;
						SetState(STATE_CHASE, 0);
						ModeTime = 0.0f;
						return true;
					}
				}
			}
		}
	}
	return false;
}


// 0x004B2240
void aiCop::UpdateState()
{
	if (Mode == MODE_RACE || Mode == MODE_SHORTCUT)
		return;
	Scan();
	if (!Pursuit.Racer) {
		if (Mode == MODE_PATROL) {
			if (RespawnCop && Respawn())
				return;
			for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
				mcPlayerManager *players = PLAYERMGR;
				if (players->GetPlayer(i)->GetMatrix().d.FlatDist(GetPosition()) < RemoveDistance)
					return;
			}
			Opponent->Reset();
		}
		return;
	}

	mcCar *car = aiCopMgr::GetCar(&Pursuit);
	bool wrecked = true;
	bool hidden = false;
	if (car && (car->GetSim()->Mode == vehCarSim::MODE_DRIVE || car->GetSim()->Mode == vehCarSim::MODE_WIPEOUT)) {
		wrecked = false;
		if (car->Pickups)
			hidden = car->Pickups->GetActivePowerup() == 4;
	}
	switch (Mode) {
	case MODE_WAIT:
	case MODE_PATROL:
	case MODE_PATROL_ROUTE:
		if (RespawnCop && Respawn())
			return;
		if (!wrecked) {
			float distance = Pursuit.Racer->GetObstacleMatrix().d.FlatDist(GetPosition());
			if (distance > LoseDistance * 0.75f)
				Mode = MODE_SURPRISE;
			else
				Mode = MODE_CHASE;
			ChangeState(STATE_CHASE, 0);
			ModeTime = 0.0f;
		}
		break;
	case MODE_SURPRISE: {
		float distance = Pursuit.Racer->GetObstacleMatrix().d.FlatDist(GetPosition());
		if (wrecked || hidden || distance > SurpriseLoseDistance || ModeTime > SurpriseLoseTime) {
			StartPatrol();
		} else if (distance < LoseDistance * 0.5f) {
			Mode = MODE_CHASE;
			ModeTime = 0.0f;
		}
		break;
	}
	case MODE_RESPAWNED: {
		float distance = Pursuit.Racer->GetObstacleMatrix().d.FlatDist(GetPosition());
		if (wrecked || hidden || (distance > LoseDistance && ModeTime > 10.0f)) {
			StartPatrol();
		} else if (distance < LoseDistance * 0.75f) {
			Mode = MODE_CHASE;
			ModeTime = 0.0f;
		}
		break;
	}
	case MODE_CHASE: {
		float distance = Pursuit.Racer->GetObstacleMatrix().d.FlatDist(GetPosition());
		float speed = Pursuit.Racer->GetVelocity().Length();
		float range = (Max(speed, 160.0f * MPH) * 0.0044704732f + 1.0f) * AttackDistance;
		if (wrecked || hidden) {
			StartPatrol();
		} else if (distance > LoseDistance) {
			if (Pursuit.Racer->Virtual14() == 0)
				AUDIOMGR->FUN_0052b3c0(false);
			StartPatrol();
		} else if (distance < range) {
			if (Pursuit.Racer->Virtual14() == 0) {
				AUDIOMGR->FUN_0052b3b0(false);
				AUDIOMGR->FUN_0052b290(0);
			} else if (Pursuit.Racer->Virtual14() == 1 &&
				static_cast<aiOpponent *>(Pursuit.Racer)->Kind == aiOpponent::KIND_HOOKMAN) {
				AUDIOMGR->FUN_0052b2a0(0);
			}
			Mode = MODE_ATTACK;
			int index = aiCopMgr::GetPursuerIndex(&Pursuit, this);
			int side = index & 1 ? aiStateAttack::OTHER_SIDE : 0;
			int pick = 0;
			if (NumBehaviours > 1)
				pick = Random.irand() % NumBehaviours;
			int behaviour;
			for (behaviour = 0; behaviour < NUM_BEHAVIOURS && pick >= 0; behaviour++)
				if (Behaviours[behaviour])
					pick--;
			behaviour--;
			int flags = aiStateAttack::NOT_FIRST;
			if (index == 0)
				flags = aiStateAttack::FIRST;
			if (Pursuit.Racer->Virtual14() != 1) {
			switch (behaviour) {
			case ALONGSIDE:
				ChangeState(STATE_ATTACK, flags | (side | aiStateAttack::ALONGSIDE));
				break;
			case BLOCK:
				ChangeState(STATE_ATTACK, flags | (side | aiStateAttack::BLOCK));
				break;
			case NUDGE:
				ChangeState(STATE_ATTACK, flags | (side | aiStateAttack::NUDGE));
				break;
			default:
				ChangeState(STATE_ATTACK, flags | aiStateAttack::COP_RAM);
				break;
			}
			} else {
				ChangeState(STATE_ATTACK, flags | (side | aiStateAttack::ALONGSIDE));
			}
		}
		if (ModeTime > 5.0f && aiCopMgr::HasRoom(&Pursuit)) {
			CallOthers();
			ModeTime = 0.0f;
		}
		break;
	}
	case MODE_ATTACK: {
		float distance = Pursuit.Racer->GetObstacleMatrix().d.FlatDist(GetPosition());
		float speed = Pursuit.Racer->GetVelocity().Length();
		float range = (Max(speed, 160.0f * MPH) * 0.0044704732f + 1.0f) * AttackDistance;
		if (hidden) {
			StartPatrol();
		} else if (wrecked) {
			// The first cop stays with the only player.
			if (aiCopMgr::GetPursuerIndex(&Pursuit, this) != 0 || PLAYERMGR->GetNumPlayers() > 1 ||
				PLAYERMGR->GetPlayer(0) == Pursuit.Racer)
				StartPatrol();
		} else if (Pursuit.Racer->GetVelocity().Length() < StopSpeed && distance < AttackDistance * 2.0f) {
			Mode = MODE_ATTACK;
			if (aiCopMgr::GetPursuerIndex(&Pursuit, this) == 0)
				ChangeState(STATE_ATTACK, aiStateAttack::FIRST | aiStateAttack::NUDGE);
			else
				ChangeState(STATE_ATTACK, aiStateAttack::NOT_FIRST | aiStateAttack::NUDGE);
		} else if (distance > range * 1.1f) {
			Mode = MODE_CHASE;
			ChangeState(STATE_CHASE, 0);
		}
		break;
	}
	}
}

