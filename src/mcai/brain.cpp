// The file name and EnterPersonality are in the messages of the exe, the other names are ours.
#include "mcai/brain.h"

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "mcai/carinput.h"
#include "mcai/manager.h"
#include "mcai/shortcut.h"
#include "mcgame/car.h"
#include "mcgame/carpickups.h"
#include "mcgame/mcdata.h"
#include "mcgame/pickupmgr.h"
#include "mcgame/playermgr.h"
#include "mcgame/powerup.h"
#include "mcgame/racebase.h"
#include "mcgame/racestate.h"
#include "mcfe/cheatcodes.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vector/mathutil.h"


static const float PowerupDelay = 0.75f;                 // before a new one is used

float aiBrain::DefaultMinDist = 10000.0f;
float aiBrain::DefaultMaxDist = 11000.0f;
float aiBrain::DefaultMinThrottle = 0.7f;
float aiBrain::DefaultBehindMinDist = 10000.0f;
float aiBrain::DefaultBehindMaxDist = 11000.0f;
float aiBrain::DefaultBehindMaxThrottle = 1.0f;
float aiBrain::DefaultMinSpeed = 223.69f;                // 0x00662968, 500 miles per hour would be 223.52

bool aiBrain::DrawSpheres;

// 0x004B2880
void aiBrain::ResetRubberBand()
{
	RubberBandMinDist = DefaultMinDist;
	RubberBandMaxDist = DefaultMaxDist;
	RubberBandMinThrottle = DefaultMinThrottle;
	ThrottleLimit = 1.0f;
}

// 0x004B28B0
void aiBrain::ClearGoal()
{
	Goal.Clear();
}

// 0x004B28C0
void aiBrain::SetThrottleLimit(float limit)
{
	ThrottleLimit = limit;
}

// 0x004B28D0
void aiBrain::SetMaxSpeed(float speed)
{
	if (speed > 0.0f)
		MaxSpeed = speed < 250.0f * MPH + 1.0f ? speed : 250.0f * MPH + 1.0f;
}

// 0x004B2910
void aiBrain::SaveGoal()
{
	LastGoal.Copy(Goal);
}

// 0x004B2930
void aiBrain::UseNitro()
{
	WantsNitro = true;
}

// 0x004B2940
bool aiBrain::TakeUseSST()
{
	if (WantsSST) {
		WantsSST = false;
		return true;
	}
	return false;
}

// 0x004B2960
bool aiBrain::TakeUseNitro()
{
	if (WantsNitro) {
		WantsNitro = false;
		return true;
	}
	return false;
}

// 0x004B2980
int aiBrain::TakeUsePowerup()
{
	if (WantsPowerup != 0) {
		int direction = WantsPowerup;
		WantsPowerup = 0;
		PowerupTime = 0.0f;
		return direction;
	}
	return 0;
}

// 0x004B29A0
aiState *aiBrain::GetState(int state)
{
	switch (state) {
	case STATE_IDLE:
		return Idle;
	case STATE_RACE:
		return Race;
	case STATE_SHORTCUT:
		return Shortcut;
	case STATE_PATROL:
		return Patrol;
	case STATE_PATROL_ROUTE:
		return PatrolRoute;
	case STATE_CHASE:
		return Chase;
	case STATE_ATTACK:
		return Attack;
	case STATE_BLOCK:
		return Block;
	case STATE_AVOID_SST:
		return AvoidSST;
	}
	return 0;
}

// 0x004B2A30
void aiBrain::EnterState(int state, int param)
{
	if (State)
		State->Exit();
	State = GetState(state);
	if (State) {
		State->Param = param;
		State->Enter();
	}
}

// 0x004B2A70
const Vector3 &aiBrain::GetPosition()
{
	return Opponent->Car->GetPosition();
}

// 0x004B2A80
const Vector3 &aiBrain::GetVelocity()
{
	return Opponent->Velocity;
}

// 0x004B2A90
float aiBrain::GetSpeed()
{
	return Opponent->Speed;
}

// 0x004B2AA0
const Vector3 &aiBrain::GetBackward()
{
	return Opponent->Car->Matrix.c;
}

// 0x004B2AB0
const Vector3 &aiBrain::GetDirection()
{
	return Opponent->Direction;
}

// 0x004B2AC0
const Matrix34 &aiBrain::GetMatrix()
{
	return Opponent->Car->Matrix;
}

// 0x004B2AD0
aiOpponent *aiBrain::GetOpponent()
{
	return Opponent;
}

// 0x004B2AE0
mcCar *aiBrain::GetCar()
{
	return Opponent->Car;
}

// 0x004B2AF0
aiCarInput *aiBrain::GetInput()
{
	return (aiCarInput *)GetCar()->Input;
}

// 0x004B2B00
bool aiBrain::IgnoresObstacles()
{
	return State->IgnoresObstacles();
}

// 0x004B2B10
void aiBrain::Teleport(Matrix34 &matrix, const Vector3 &velocity)
{
	if (matrix.Determinant3x3() == 0.0f) {
		Warningf("Determinant==0 for player");
		matrix.FUN_00607280(0.99f);
	}
	mcCar *car = Opponent->Car;
	PHLEVEL->MoveActive(car->Sim->GetInst()->LevelIndex, matrix);
	car->Sim->GetICS()->SetVelocity(velocity);
}

// 0x004B2B80
void aiBrain::SetSpeed(float speed)
{
	mcCar *car = Opponent->Car;
	Vector3 velocity;
	velocity.Scale(car->Sim->GetMatrix().c, -speed);
	car->Sim->GetICS()->SetVelocity(velocity);
}

inline bool IsForPlayers(signed char personality)
{
	return personality == aiBrain::FOR_PLAYERS || personality == aiBrain::FOR_ALL;
}

inline bool IsForOpponents(signed char personality)
{
	return personality == aiBrain::FOR_OPPONENTS || personality == aiBrain::FOR_ALL || personality >= 0;
}

// 0x004B2BD0
void aiBrain::SetPersonality(const signed char *personality)
{
	for (int i = 0; i < NUM_PERSONALITY; i++)
		Personality[i] = personality[i];
	ReactsToPlayers = IsForPlayers(Personality[mcRaceOpponent::RAMS_PLAYER]) ||
		IsForPlayers(Personality[mcRaceOpponent::FISHTAIL_PLAYER]) ||
		IsForPlayers(Personality[mcRaceOpponent::BLOCK_PLAYER]) ||
		IsForPlayers(Personality[mcRaceOpponent::AVOID_SST]) ||
		IsForPlayers(Personality[mcRaceOpponent::USE_SST]) ||
		IsForPlayers(Personality[mcRaceOpponent::ATTACK_COPS]) ||
		IsForPlayers(Personality[mcRaceOpponent::PERSONALITY_7]) ? true : false;
	ReactsToOpponents = IsForOpponents(Personality[mcRaceOpponent::RAMS_PLAYER]) ||
		IsForOpponents(Personality[mcRaceOpponent::FISHTAIL_PLAYER]) ||
		IsForOpponents(Personality[mcRaceOpponent::BLOCK_PLAYER]) ||
		IsForOpponents(Personality[mcRaceOpponent::AVOID_SST]) ||
		IsForOpponents(Personality[mcRaceOpponent::USE_SST]) ||
		IsForOpponents(Personality[mcRaceOpponent::ATTACK_COPS]) ||
		IsForOpponents(Personality[mcRaceOpponent::PERSONALITY_7]) ? true : false;
}

// 0x004B2D40
void aiBrain::ClearPersonality()
{
	for (int i = 0; i < NUM_PERSONALITY; i++)
		Personality[i] = NEVER;
}

// 0x004B2D60
void aiBrain::EnterPersonality(int personality, float time, mcRacer *racer)
{
	Displayf("aiBrain:EnterPersonality - %d", personality);
	ActivePersonality = personality;
	PersonalityTime = time;
	PersonalityTarget = racer;
	switch (personality) {
	case mcRaceOpponent::RAMS_PLAYER:
		EnterState(STATE_ATTACK, aiStateAttack::RAM);
		break;
	case mcRaceOpponent::FISHTAIL_PLAYER:
		EnterState(STATE_ATTACK, aiStateAttack::FISHTAIL);
		break;
	case mcRaceOpponent::BLOCK_PLAYER:
		EnterState(STATE_BLOCK, aiStateAttack::BLOCK);
		break;
	case mcRaceOpponent::AVOID_SST:
		EnterState(STATE_AVOID_SST, 0);
		break;
	case mcRaceOpponent::USE_SST:
		WantsSST = true;
		break;
	case mcRaceOpponent::PERSONALITY_5:
		WantsNitro = true;
		break;
	case mcRaceOpponent::ATTACK_COPS:
		EnterState(STATE_ATTACK, 0);
		break;
	case mcRaceOpponent::PERSONALITY_7:
		Displayf("Using powerup");
		WantsPowerup = 1;
		break;
	case mcRaceOpponent::PERSONALITY_8:
		Displayf("Using powerup (firing backwards)");
		WantsPowerup = -1;
		break;
	case mcRaceOpponent::USE_BURNOUT_START:
		Displayf("should burnout");
		WantsBurnout = true;
		break;
	}
}

// 0x004B2E80
bool aiBrain::WantsToUsePowerup()
{
	mcCarPickups *pickups = GetCar()->Pickups;
	if (pickups->Powerup == mcCarPickups::NoPowerup || pickups->Active)
		return false;
	PowerupTime += datTimeManager::GetSeconds();
	if (PowerupTime < PowerupDelay)
		return false;
	if (PowerupTime > 30.0f)
		return true;
	mcPowerUp *powerup = POWERUPMGR->PowerUps[pickups->Powerup];
	float chance = 0.03f;
	if (powerup->Shootable)
		chance = 0.0f;
	switch (powerup->Kind) {
	case mcPowerUpMgr::STEALTH:
	case mcPowerUpMgr::SHIELD:
		return false;
	}
	if (chance > 0.0f && Random.frand() < chance)
		return true;
	return false;
}

// 0x004B2F30
bool aiBrain::TryUsePowerup()
{
	if (!WantsPowerup && WantsToUsePowerup() && Personality[mcRaceOpponent::PERSONALITY_7] != NEVER) {
		EnterPersonality(mcRaceOpponent::PERSONALITY_7, 0.0f, 0);
		return true;
	}
	return false;
}


// 0x004B2F70
int GetShootSide(const Vector3 &position, const Vector3 &velocity, const Vector3 &other, const Vector3 &otherVelocity)
{
	Vector2 direction(velocity.x, velocity.z);
	direction.Normalize();
	Vector2 offset(other.x - position.x, other.z - position.z);
	float ahead = offset.Dot(direction);
	if (fabsf(ahead) < 10.0f && fabsf(direction.y * offset.x - direction.x * offset.y) < 4.0f)
		return ahead < 0.0f ? 1 : -1;
	return 0;
}


// 0x004B3030
int aiBrain::GetShootDirection(mcRacer *racer)
{
	mcCarPickups *pickups = GetCar()->Pickups;
	if (pickups->Powerup == mcCarPickups::NoPowerup || pickups->Active || PowerupTime < PowerupDelay)
		return 0;
	mcPowerUp *powerup = POWERUPMGR->PowerUps[pickups->Powerup];
	float chance = 0.05f;
	int side = GetShootSide(GetPosition(), GetVelocity(), racer->GetObstacleMatrix().d, racer->GetVelocity());
	if (!side || !powerup->Shootable)
		chance = 0.0f;
	else if (side < 0) {
		chance = 0.01f;
		if (PowerupDelay * 2.0f > PowerupTime)
			chance = 0.0f;
	}
	switch (powerup->Kind) {
	case mcPowerUpMgr::GO:
		if (side <= 0)
			chance = 0.0f;
		break;
	case mcPowerUpMgr::STEALTH:
	case mcPowerUpMgr::SHIELD:
	case mcPowerUpMgr::PULSE:
		chance = 0.05f;
		break;
	case mcPowerUpMgr::ICE:
	case mcPowerUpMgr::REVERSE_STEER:
		float cosine = -GetBackward().Dot(Goal.Unknown28);
		if (cosine > 0.98f) {
			chance = 0.0f;
			if (GetCar()->Input->Brakes >= 0.98f && powerup->Kind == mcPowerUpMgr::ICE)
				chance = 0.1f;
		}
		break;
	}
	if (chance > 0.0f && irand() * (1.0f / 32768.0f) < chance)
		return side;
	return 0;
}

// 0x004B31F0
bool aiBrain::TryShoot(mcRacer *racer)
{
	if (!WantsPowerup && Personality[mcRaceOpponent::PERSONALITY_7] != NEVER) {
		int direction = GetShootDirection(racer);
		if (direction) {
			if (direction < 0)
				EnterPersonality(mcRaceOpponent::PERSONALITY_7, 0.0f, racer);
			else
				EnterPersonality(mcRaceOpponent::PERSONALITY_8, 0.0f, racer);
			return true;
		}
	}
	return false;
}

// 0x004B3240
bool aiBrain::IsNitroUseful()
{
	if (GetSpeed() < 60.0f * MPH || Goal.Unknown34 < 1.0f)
		return false;
	if (-GetBackward().Dot(Goal.Unknown28) > 0.98f) {
		float distance = Goal.Unknown34;
		if (Goal.Unknown1C < 0.0f)
			distance += 50.0f;
		else
			distance += Goal.Unknown20 * 0.1f;
		if (distance > 200.0f)
			return true;
	}
	return false;
}

// 0x004B32E0
bool aiBrain::TryUseNitro()
{
	vehCarSim *carSim = GetCar()->GetSim();
	carSSTurbo *turbo = carSim->SSTurbo;
	carNitro *nitro = carSim->Nitro;
	bool canUseSST = turbo->CanActivate();
	bool canUseNitro = nitro->CanActivate();
	if (!WantsSST && !canUseSST && canUseNitro && IsNitroUseful()) {
		EnterPersonality(mcRaceOpponent::PERSONALITY_5, 0.0f, 0);
		return true;
	}
	return false;
}

// 0x004B3340
void aiBrain::UpdateUnknown377()
{
	Unknown376 = true;
	Unknown377 = true;
	while (Unknown378 > 16.0f)
		Unknown378 -= 16.0f;
	Unknown377 = Unknown378 < 10.0f ? true : false;
}

// 0x004B33B0
aiSteerSpheres::aiSteerSpheres()
{
}

// 0x004B3410
aiBrain::~aiBrain()
{
	delete Idle;
	delete Race;
	delete Shortcut;
	delete Patrol;
	delete PatrolRoute;
	delete Chase;
	delete Attack;
	delete Block;
	delete AvoidSST;
}


// 0x004B34B0
void aiBrain::Clear()
{
	ClearGoal();
	Line.Clear();
	Spheres.Clear();
	DistanceToPlayer = 0.0f;
	Spheres.Clear();
	WantsSST = false;
	WantsNitro = false;
	WantsPowerup = 0;
	WantsBurnout = false;
	Unknown375 = false;
	PowerupTime = 0.0f;
	Unknown376 = false;
	Unknown377 = false;
	Throttle = 1.0f;
	Unknown378 = irand() * (100.0f / 32768.0f);
	Unknown02C = false;
	LastMatrix.Identity();
	LastPosition.Zero();
	GoalNeeded = true;
	MaxSpeed = 250.0f * MPH;
	StateIndex = STATE_IDLE;
}

// 0x004B35A0
void aiBrain::ResetGoal()
{
	Clear();
}


// 0x004B35B0
void aiBrain::SkipPreRacePath()
{
	if (!PreRacePath || PreRacePath->NumPoints <= 1)
		return;
	Vector3 velocity;
	velocity.Set(0.0f, 0.0f, 0.0f);
	Vector2 last = PreRacePath->Points[PreRacePath->NumPoints - 1].Position;
	Vector2 previous = PreRacePath->Points[PreRacePath->NumPoints - 2].Position;
	Vector3 start(last.x, PLAYERMGR->GetPlayer(0)->GetCar()->Sim->ResetPosition.y + 1.0f, last.y);
	Vector3 end(last.x, -200.0f, last.y);
	phSegment segment;
	phIntersection intersection;
	segment.Set(start, end);
	float height = 0.0f;
	if (PHLEVEL->TestSegment(&segment, &intersection, 0, 0x10001))
		height = intersection.Position.y + 0.05f;
	Vector3 from;
	Vector3 to;
	from.Set(last.x, height, last.y);
	Vector2 delta(last.x - previous.x, last.y - previous.y);
	to.x = delta.x + last.x;
	to.z = delta.y + last.y;
	to.y = height;
	Matrix34 matrix;
	matrix.LookAt(from, to);
	Teleport(matrix, velocity);
	Shortcut->FUN_004c11f0();
}

// 0x004B3710
void aiBrain::ApplyDifficulty()
{
	float difficulty = AIDifficulty;
	if (difficulty > 0.0f) {
		float scale = Clamp((1.0f - difficulty) * 2.0f, 0.0f, 2.0f);
		float throttle = 1.0f - (1.0f - Throttle) * scale;
		if (difficulty < 0.49f && GetSpeed() > (difficulty * 100.0f + 40.0f) * MPH) {
			float limit = difficulty * 1.25f + 0.4f;
			throttle = Min(throttle, limit);
		}
		Throttle = Clamp(throttle, 0.2f, 1.0f);
	}
}

// 0x004B3810
void aiBrain::StopAtPosition()
{
	Goal.Position.Set(GetPosition());
	Goal.Direction.Set(ORIGIN);
	Goal.Speed = 0.0f;
}

// 0x004B3860
void aiBrain::PushToRaceLine()
{
	if (!PushToLine || !Line.Valid)
		return;
	const Vector3 &position = GetCar()->GetPosition();
	float distance = -Line.GetDistance(position);
	if (distance > 0.2f) {
		Vector3 direction;
		if (Line.FUN_004b7b00(direction, position)) {
			Vector3 &velocity = GetCar()->Sim->GetICS()->Velocity;
			float speed = -(direction.z * velocity.z + direction.x * velocity.x);
			if (speed > 0.0f) {
				float correction = Min((Clamp((distance - 0.2f) / (5.0f - 0.2f), 0.0f, 1.0f) * 0.4f + 0.05f) * speed,
					datTimeManager::GetSeconds() * PushScale * 9.8f);
				Displayf("velCorrection %f", correction);
				velocity.AddScaled(direction, correction);
			}
		}
	}
}


void FUN_004b70c0(Vector2 &position, const Vector2 &place, const Vector2 &way, float radius);

inline void SetFlat(Vector2 &out, const Vector3 &v)
{
	out.x = v.x;
	out.y = v.z;
}

// 0x004B3980
void aiBrain::FUN_004b3980()
{
	bool hasLast = false;
	bool hasNext = false;
	Vector2 center(0.0f, 0.0f);
	Vector2 nextCenter(0.0f, 0.0f);
	float lastRadius = 0.0f;
	float nextRadius = 0.0f;
	Vector2 vp(0.0f, 0.0f);
	Vector2 vn(0.0f, 0.0f);
	Vector2 up(0.0f, 0.0f);
	Vector2 un(0.0f, 0.0f);
	if (!Spheres.NumNext)
		return;

	aiSteerPlace place;
	center.Set(Spheres.Next[0].GetPlace().Center);
	float radius = Spheres.Next[0].GetPlace().RightRadius;
	if (Spheres.NumNext > 1) {
		nextCenter.Set(Spheres.Next[1].GetPlace().Center);
		vn.Subtract(nextCenter, center);
		hasNext = true;
		place = Spheres.Next[1].GetPlace();
		nextRadius = place.RightRadius;
		un.Scale(vn, 1.0f / vn.Mag());
	}
	if (Spheres.HasLast) {
		vp.Subtract(Spheres.Last.GetPlace().Center, center);
		hasLast = true;
		place = Spheres.Last.GetPlace();
		lastRadius = place.RightRadius;
		up.Scale(vp, 1.0f / vp.Mag());
	}

	Vector3 forward;
	forward.Scale(GetBackward(), -1.0f);
	forward.y = 0.0f;
	forward.Normalize();
	Vector3 position = GetPosition();
	position.y = 0.0f;

	bool back;
	if (un.Dot(up) > 0.8f) {
		back = true;
	} else {
		back = false;
		Line.FUN_004b77c0(position, forward, GetSpeed(), GetCar()->GetSim()->AIInfo->GetHandbrakeEarlyTime(), vp, up, lastRadius, Spheres.Last.Type,
			Spheres.Next[0].GetPlace(), Spheres.Next[0].Type, vn, un, nextRadius, Spheres.Next[1].Type, hasLast, hasNext, GetPosition().y, GetCar());
		Line.Valid = true;
		Line.FUN_004b5610();
	}

	float speed = Goal.Speed;
	if (!back && Line.FUN_004b71d0()) {
		Line.GetGoal(Goal);
	} else if (hasLast && hasNext) {
		float cosine = -(un.Dot(up) / (up.Mag() * un.Mag()));
		if (cosine > 0.8f) {
			Line.FUN_004b73f0();
			Line.GetGoal(Goal);
		} else if (cosine < -0.8f) {
			Goal.Position.Set(center.x, 0.0f, center.y);
			Goal.Direction.Set(un.x, 0.0f, un.y);
		} else {
			Line.FUN_004b74e0();
			Line.GetGoal(Goal);
		}
	} else if (hasLast) {
		Vector2 target;
		SetFlat(target, GetPosition());
		FUN_004b70c0(target, center, vp, radius - 1.5f);
		Goal.Position.Set(target.x, 0.0f, target.y);
		Vector3 direction;
		direction.Subtract(GetPosition(), Goal.Position);
		direction.Normalize();
		Goal.Direction.Set(direction);
		Goal.Direction.Scale(0.45f);
	} else if (hasNext) {
		Vector2 target;
		SetFlat(target, GetPosition());
		FUN_004b70c0(target, center, vn, radius - 1.5f);
		Goal.Position.Set(target.x, 0.0f, target.y);
		Goal.Direction.Subtract(Vector3(nextCenter.x, 0.0f, nextCenter.y), Goal.Position);
		Goal.Direction.Normalize();
		Goal.Direction.Scale(0.45f);
	} else {
		Goal.Position.Set(center.x, 0.0f, center.y);
		Vector3 direction;
		direction.Subtract(GetPosition(), Goal.Position);
		direction.Normalize();
		Goal.Direction.Set(direction);
		Goal.Direction.Scale(0.45f);
	}
	Goal.Position.y = GetPosition().y;
	Goal.Direction.y = 0.0f;
	Goal.Speed = Min(speed, Goal.Speed);
}

// 0x004B4020
void aiBrain::SetState(int state, int param)
{
	EnterState(state, param);
	StateParam = param;
	StateIndex = state;
}

// 0x004B4050
void aiBrain::LeavePersonality()
{
	ActivePersonality = NO_PERSONALITY;
	PersonalityTime = 0.0f;
	PersonalityTarget = 0;
	SetState(StateIndex, 0);
}

// 0x004B4080
aiBrain::aiBrain(aiOpponent *opponent, aiPathGraph *pathGraph, aiShortcut *preRacePath)
{
	Type = TYPE_BASE;
	Opponent = opponent;
	Hookman = -1;
	PathGraph = pathGraph;
	PreRacePath = preRacePath;
#line 90
	Idle = NEW aiStateIdle(this);
	Race = NEW aiStateRace(this);
	Shortcut = NEW aiStateShortcut(this, PreRacePath);
	Patrol = NEW aiStatePatrol(this);
	PatrolRoute = NEW aiStatePatrolRoute(this);
	Chase = NEW aiStateChase(this);
	Attack = NEW aiStateAttack(this);
	Block = NEW aiStateBlock(this);
	AvoidSST = NEW aiStateAvoidSST(this);
	State = Idle;
	if (datArgParser::Get("brainspheres"))
		DrawSpheres = true;
	PushToLine = false;
	PushScale = 2.0f;
	RaceLine = DefaultRaceLine;
	datArgParser::Get("raceline", 0, RaceLine);
	GetInput()->HandbrakeAllowed = true;
	ResetRubberBand();
	Clear();
}

// 0x004B42D0
void aiBrain::Reset()
{
	SetState(STATE_IDLE, 0);
	Clear();
	BurnoutTime = Random.frand(-2.6f, -1.8f);
}

// 0x004B4330
void aiBrain::UpdateBeforeStart()
{
	Line.Valid = false;
	StopAtPosition();
	SaveGoal();
	float time = RACESTATE->GetTime();
	if (Personality[mcRaceOpponent::USE_BURNOUT_START] == ALWAYS && time > BurnoutTime)
		WantsBurnout = true;
	else if (time > GetOpponent()->UseEarlyStart - 2.0f)
		Unknown375 = true;
}

// 0x004B43A0
void aiBrain::UpdateCar()
{
	PushToRaceLine();
}


// 0x004B43B0
bool aiBrain::UpdateRaceLine()
{
	bool hasLast = false;
	bool hasNext = false;
	bool hasThird = false;
	Vector2 nextCenter(0.0f, 0.0f);
	float lastRadius = 0.0f;
	float nextRadius = 0.0f;
	float thirdRadius = 0.0f;
	Vector2 vp(0.0f, 0.0f);
	Vector2 vn(0.0f, 0.0f);
	Vector2 thirdWay(0.0f, 0.0f);
	Vector2 up(0.0f, 0.0f);
	Vector2 un(0.0f, 0.0f);
	Vector2 thirdDirection(0.0f, 0.0f);
	if (!Spheres.NumNext) {
		Displayf("none ahead");
		Line.Valid = false;
		return false;
	}

	aiSteerPlace place;
	Vector2 center = Spheres.Next[0].GetPlace().Center;
	SetMaxSpeed(Spheres.Next[0].GetSpeed());
	if (Spheres.NumNext > 1) {
		nextCenter = Spheres.Next[1].GetPlace().Center;
		vn.Subtract(nextCenter, center);
		hasNext = true;
		place = Spheres.Next[1].GetPlace();
		nextRadius = place.RightRadius;
		un.Set(vn);
		un.Normalize();
	}
	if (Spheres.HasLast) {
		vp.Subtract(Spheres.Last.GetPlace().Center, center);
		hasLast = true;
		place = Spheres.Last.GetPlace();
		lastRadius = place.RightRadius;
		up.Set(vp);
		up.Normalize();
	}
	if (Spheres.NumNext > 2) {
		thirdWay.Subtract(Spheres.Next[2].GetPlace().Center, nextCenter);
		hasThird = true;
		place = Spheres.Next[2].GetPlace();
		thirdRadius = place.RightRadius;
		thirdDirection.Set(thirdWay);
		thirdDirection.Normalize();
	}

	Vector3 forward;
	forward.Scale(GetBackward(), -1.0f);
	forward.y = 0.0f;
	forward.Normalize();
	Vector3 position = GetPosition();
	position.y = 0.0f;

	if (un.Dot(up) > 0.8f) {
		vp.Print("vp");
		vn.Print("vn");
		up.Print("up");
		un.Print("un");
		Line.Valid = false;
		return false;
	}

	if (Goal.Speed < 0.0f)
		Goal.Speed = 250.0f * MPH;
	float speed = Goal.Speed;
	place = Spheres.Next[0].GetPlace();
	Line.FUN_004b77c0(position, forward, GetSpeed(), GetCar()->GetSim()->AIInfo->GetHandbrakeEarlyTime(), vp, up, lastRadius, Spheres.Last.Type,
		place, Spheres.Next[0].Type, vn, un, nextRadius, Spheres.Next[1].Type, hasLast, hasNext, GetPosition().y, GetCar());
	Line.Valid = true;
	if (hasThird)
		Line.FUN_004b5300(thirdWay, thirdDirection, thirdRadius, Spheres.Next[2].Type);
	Line.FUN_004b5610();
	if (hasLast && hasNext) {
		Line.FUN_004b99e0();
		Line.GetGoal(Goal);
		Goal.Position.y = GetPosition().y;
		Goal.Direction.y = 0.0f;
	} else {
		FUN_004b3980();
	}
	Goal.Speed = Min(speed, Goal.Speed);
	Goal.Speed = Min(Goal.Speed, MaxSpeed);
	Goal.Unknown24 = true;
	return true;
}

// 0x004B4890
void aiBrain::ChangeState(int state, int param)
{
	if (GetState(state) != State)
		SetState(state, param);
}

// 0x004B48B0
void aiBrain::UpdatePersonality()
{
	WantsBurnout = false;
	if (ActivePersonality != NO_PERSONALITY) {
		if (State->IsOver())
			LeavePersonality();
		else {
			PersonalityTime -= datTimeManager::GetSeconds();
			if (PersonalityTime < 0.0f) {
				LeavePersonality();
				return;
			}
		}
	}
	bool started = true;
	if (!(RACESTATE->GetTime() > 5.0f))
		started = false;
	bool teams = CurrentRace.Teams != 0;
	if (ReactsToPlayers && started) {
		for (int i = 0; i < CurrentRace.NumPlayers; i++) {
			if (!PLAYERMGR->IsValid(i))
				continue;
			mcPlayer *player = GetPlayer(i);
			mcCar *car = player->Car;
			if (GetPosition().FlatDist2(player->GetObstacleMatrix().d) < 50.0f * 50.0f &&
				car->Pickups->GetActivePowerup() != mcCarPickups::PowerupStealthMode) {
				if (Personality[mcRaceOpponent::RAMS_PLAYER] == FOR_PLAYERS)
					TryRam(player);
				if (IsForPlayers(Personality[mcRaceOpponent::FISHTAIL_PLAYER]))
					TryFishtail(player);
				if (IsForPlayers(Personality[mcRaceOpponent::BLOCK_PLAYER]))
					TryBlock(player);
				if (IsForPlayers(Personality[mcRaceOpponent::AVOID_SST]))
					TryAvoidSST(player->Car);
				if (IsForPlayers(Personality[mcRaceOpponent::ATTACK_COPS]))
					TryAttackCop(player);
				if (!teams || player->Team != GetOpponent()->Team)
					TryShoot(player);
			}
		}
	}
	if (ReactsToOpponents && started) {
		for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
			aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
			mcCar *car = opponent->Car;
			if (opponent == GetOpponent())
				continue;
			if (GetPosition().FlatDist2(opponent->GetObstacleMatrix().d) < 50.0f * 50.0f &&
				car->Pickups->GetActivePowerup() != mcCarPickups::PowerupStealthMode) {
				signed char ram = Personality[mcRaceOpponent::RAMS_PLAYER];
				if (ram == FOR_OPPONENTS || ram == FOR_ALL || ram == i)
					TryRam(opponent);
				signed char fishtail = Personality[mcRaceOpponent::FISHTAIL_PLAYER];
				if (fishtail == FOR_OPPONENTS || fishtail == FOR_ALL || fishtail == i)
					TryFishtail(opponent);
				signed char block = Personality[mcRaceOpponent::BLOCK_PLAYER];
				if (block == FOR_OPPONENTS || block == FOR_ALL || block == i)
					TryBlock(opponent);
				signed char avoid = Personality[mcRaceOpponent::AVOID_SST];
				if (avoid == FOR_OPPONENTS || avoid == FOR_ALL || avoid == i)
					TryAvoidSST(opponent->Car);
				signed char attack = Personality[mcRaceOpponent::ATTACK_COPS];
				if (attack == FOR_OPPONENTS || attack == FOR_ALL || attack == i)
					TryAttackCop(opponent);
				if (!teams || opponent->Team != GetOpponent()->Team)
					TryShoot(opponent);
			}
		}
	}
	if (Personality[mcRaceOpponent::USE_SST] != NEVER)
		TryUseSST();
	if (Personality[mcRaceOpponent::PERSONALITY_5] == ALWAYS)
		TryUseNitro();
	TryUsePowerup();
	if (Personality[mcRaceOpponent::USE_BURNOUT_START] == ALWAYS)
		TryBurnout();
}

static int NumGoalUpdates;                               // 0x00699068, nothing reads it

// 0x004B4C60
void aiBrain::UpdateGoal()
{
	if (!GoalNeeded && !OPPONENTMGR->NeedsGoal(GetOpponent()))
		return;
	Line.Valid = false;
	ClearGoal();
	GoalNeeded = false;
	Unknown375 = false;
	if (State) {
		float speed = 0.0f;
		if (State->GetSpheres(Spheres, speed)) {
			Goal.Speed = speed;
			if (RaceLine != DefaultRaceLine || !UpdateRaceLine())
				FUN_004b3980();
		} else {
			Vector3 position, direction;
			float goalSpeed;
			if (State->GetGoal(position, direction, goalSpeed)) {
				Goal.Clear();
				Goal.Position.Set(position);
				Goal.Direction.Set(direction);
				Goal.Speed = goalSpeed;
			} else {
				StopAtPosition();
			}
		}
	}

	// The rubber band: slower when far ahead of the player, faster when far behind.
	if (GetSpeed() > RubberBandMinSpeed) {
		if (DistanceToPlayer > 0.0f) {
			float t = Clamp((DistanceToPlayer - RubberBandMinDist) / (RubberBandMaxDist - RubberBandMinDist), 0.0f, 1.0f);
			Throttle = Lerp(t, ThrottleLimit, RubberBandMinThrottle);
			Throttle = Min(ThrottleLimit, Throttle);
		} else {
			float t = Clamp((-RubberBandBehindMinDist - DistanceToPlayer) / (RubberBandBehindMaxDist - RubberBandBehindMinDist), 0.0f, 1.0f);
			Throttle = Lerp(t, ThrottleLimit, RubberBandBehindMaxThrottle);
			Throttle = Min(Throttle, 1.0f);
		}
	} else {
		Throttle = 1.0f;
	}
	ApplyDifficulty();
	UpdateUnknown377();
	NumGoalUpdates++;
	if (Line.Valid && Line.GetDistance(GetPosition()) >= 0.0f) {
		Unknown02C = true;
		LastMatrix.Set(GetMatrix());
		const Vector2 &center = Line.Place.Center;
		LastPosition.x = center.x;
		LastPosition.y = 0.0f;
		LastPosition.z = center.y;
	}
	SaveGoal();
}
