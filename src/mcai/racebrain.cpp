// The file name and the names are ours. The brain of an opponent in a race: it adds what its personality lets it do to others.
#include "mcai/racebrains.h"

#include "core/output.h"
#include "data/random.h"
#include "mcai/manager.h"
#include "mcai/pathgraph.h"
#include "mcgame/car.h"
#include "mcgame/racebase.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "vector/vector2.h"


float aiRaceBrain::LastRamTime;

const float aiRaceBrain::BlockMaxDistance = 15.0f;
const float aiRaceBrain::BlockMaxSide = 1.5f;
const float aiRaceBrain::BlockMinCos = 0.93f;
const float aiRaceBrain::BlockMinSpeedRatio = 0.95f;
const float aiRaceBrain::BlockMinSpeed = 17.88f;
const float aiRaceBrain::BlockChance = 0.3f;
const float aiRaceBrain::RamMaxDistance = 0.5f;
const float aiRaceBrain::RamMinDistance = -3.0f;
const float aiRaceBrain::RamMaxSide = 5.0f;
const float aiRaceBrain::RamMinSide = 0.5f;
const float aiRaceBrain::RamMinCos = 0.935f;
const float aiRaceBrain::RamMinCosTowards = 0.8f;
const float aiRaceBrain::RamMaxSpeedRatio = 1.3f;
const float aiRaceBrain::RamMinSpeedRatio = 0.7f;
const float aiRaceBrain::RamMinSpeed = 17.88f;
const float aiRaceBrain::RamChance = 1.0f;
const float aiRaceBrain::RamDelay = 1.5f;
const float aiRaceBrain::RamTime = 0.3f;
const float aiRaceBrain::FishtailMaxDistance = 4.0f;
const float aiRaceBrain::FishtailMinDistance = 0.5f;
const float aiRaceBrain::FishtailMaxSide = 3.0f;
const float aiRaceBrain::FishtailMinSide = 0.5f;
const float aiRaceBrain::FishtailMinCos = 0.935f;
const float aiRaceBrain::FishtailMinCosTowards = 0.77f;
const float aiRaceBrain::FishtailMaxSpeedRatio = 1.3f;
const float aiRaceBrain::FishtailMinSpeedRatio = 0.95f;
const float aiRaceBrain::FishtailMinSpeed = 17.88f;
const float aiRaceBrain::FishtailChance = 1.0f;

// 0x004BE510
aiRaceBrain::~aiRaceBrain()
{
}

// 0x004BE520
bool aiRaceBrain::HasEscaped()
{
	return Finished;
}

// 0x004BE530
void aiRaceBrain::SetIndex(int index)
{
	Type = TYPE_RACE;
	Index = index;
	Reset();
}

// 0x004BE550
void aiRaceBrain::Reset()
{
	aiBrain::Reset();
	Finished = false;
	PathGraph->Reset();
	LeavePersonality();
	if (PreRacePath)
		SetState(STATE_SHORTCUT, 0);
	else
		SetState(STATE_RACE, 0);
	SetSpeed(GetOpponent()->GetInitialSpeed());
	State->Restart();
	LastRamTime = -RamDelay - 0.01f;
}

// 0x004BE5C0
void aiRaceBrain::ResetGoal()
{
	if (State == Race)
		Race->Rewind();
	aiBrain::ResetGoal();
}

// 0x004BE5E0
void aiRaceBrain::UpdateBeforeStart()
{
	float time = RACESTATE->GetTime();
	if (State == Shortcut) {
		aiBrain::UpdateGoal();
		GoalNeeded = true;
		if (Shortcut->AtEnd || time > -0.1f) {
			SetState(STATE_RACE, 0);
			MaxSpeed = 250.0f * 0.44704f;
			State->Restart();
		}
	} else {
		aiBrain::UpdateBeforeStart();
	}
}

// 0x004BE660
void aiRaceBrain::UpdateState()
{
	if (HasEscaped())
		SetState(STATE_IDLE, 0);
	UpdatePersonality();
}

// 0x004BE680
void aiRaceBrain::UpdateCar()
{
	if (!Finished && RACEMGR->Race->Opponents[Index].Finished)
		Finished = true;
	aiBrain::UpdateCar();
}

// 0x004BE6C0
aiObstacle *aiRaceBrain::GetTarget()
{
	return PersonalityTarget;
}

// 0x004BE6D0
bool aiRaceBrain::CanBlock(const Vector3 &position, const Vector3 &velocity, const Vector3 &otherPosition, const Vector3 &otherVelocity)
{
	float speed = velocity.Mag();
	float otherSpeed = otherVelocity.Mag();
	if (Random.frand() > BlockChance)
		return false;
	if (speed == 0.0f || otherSpeed < BlockMinSpeed)
		return false;
	float invSpeed = 1.0f / speed;
	if (velocity.Dot(otherVelocity) / otherSpeed * invSpeed < BlockMinCos)
		return false;
	if (otherSpeed * invSpeed < BlockMinSpeedRatio)
		return false;
	Vector2 direction(velocity.x, velocity.z);
	direction.Normalize();
	float distance = (otherPosition.x - position.x) * direction.x + (otherPosition.z - position.z) * direction.y;
	if (distance < 0.0f && distance > -BlockMaxDistance
		&& fabsf((otherPosition.x - position.x) * direction.y - (otherPosition.z - position.z) * direction.x) < BlockMaxSide)
		return true;
	return false;
}

// 0x004BE870
bool aiRaceBrain::TryBlock(mcRacer *racer)
{
	if (CanBlock(GetPosition(), GetVelocity(), racer->GetObstacleMatrix().d, racer->GetVelocity())) {
		EnterPersonality(mcRaceOpponent::BLOCK_PLAYER, 0.05f, racer);
		return true;
	}
	return false;
}


// 0x004BE8D0
bool aiRaceBrain::CanRam(const Vector3 &position, const Vector3 &velocity, const Vector3 &otherPosition, const Vector3 &otherVelocity, bool always)
{
	if (!always) {
		if (RACESTATE->GetTime() - LastRamTime < RamDelay)
			return false;
		if (Random.frand() > RamChance)
			return false;
	}
	float speed = velocity.Mag();
	float otherSpeed = otherVelocity.Mag();
	if (speed == 0.0f || otherSpeed < RamMinSpeed)
		return false;
	float invSpeed = 1.0f / speed;
	float cosine = (float)fabs(velocity.Dot(otherVelocity) / otherSpeed * invSpeed);
	float sideX = -otherVelocity.z;
	float sideZ = otherVelocity.x;
	if (sideX * position.x + sideZ * position.z - (sideX * otherPosition.x + sideZ * otherPosition.z) < 0.0f) {
		sideX = -sideX;
		sideZ = -sideZ;
	}
	if (sideX * velocity.x + sideZ * velocity.z < 0.0f) {
		if (cosine < RamMinCosTowards || cosine < RamMinCos)
			return false;
	} else if (cosine < RamMinCos) {
		return false;
	}
	float ratio = invSpeed * otherSpeed;
	if (ratio > RamMaxSpeedRatio || ratio < RamMinSpeedRatio)
		return false;
	Vector2 direction(velocity.x, velocity.z);
	direction.Normalize();
	float side = (otherPosition.x - position.x) * direction.y - (otherPosition.z - position.z) * direction.x;
	float distance = (otherPosition.x - position.x) * direction.x + (otherPosition.z - position.z) * direction.y;
	if (distance > RamMinDistance && distance < RamMaxDistance
		&& fabsf(side) > RamMinSide && fabsf(side) < RamMaxSide)
		return true;
	return false;
}

// 0x004BEB30
bool aiRaceBrain::TryRam(mcRacer *racer)
{
	float time = RamTime;
	if (CanRam(GetPosition(), GetVelocity(), racer->GetObstacleMatrix().d, racer->GetVelocity(), false)) {
		LastRamTime = RACESTATE->GetTime();
		EnterPersonality(mcRaceOpponent::RAMS_PLAYER, time, racer);
		return true;
	}
	return false;
}


// 0x004BEBB0
bool aiRaceBrain::CanFishtail(const Vector3 &position, const Vector3 &velocity, const Vector3 &otherPosition, const Vector3 &otherVelocity,
	bool random)
{
	float speed = velocity.Mag();
	float otherSpeed = otherVelocity.Mag();
	if (random && Random.frand() > FishtailChance)
		return false;
	if (speed == 0.0f || otherSpeed < FishtailMinSpeed)
		return false;
	float invSpeed = 1.0f / speed;
	float cosine = (float)fabs(velocity.Dot(otherVelocity) / otherSpeed * invSpeed);
	float sideX = -otherVelocity.z;
	float sideZ = otherVelocity.x;
	if (sideX * position.x + sideZ * position.z - (sideX * otherPosition.x + sideZ * otherPosition.z) < 0.0f) {
		sideX = -sideX;
		sideZ = -sideZ;
	}
	if (sideX * velocity.x + sideZ * velocity.z < 0.0f) {
		if (cosine < FishtailMinCosTowards || cosine < FishtailMinCos)
			return false;
	} else if (cosine < FishtailMinCos) {
		return false;
	}
	float ratio = invSpeed * otherSpeed;
	if (ratio > FishtailMaxSpeedRatio || ratio < FishtailMinSpeedRatio)
		return false;
	Vector2 direction(velocity.x, velocity.z);
	direction.Normalize();
	float side = (otherPosition.x - position.x) * direction.y - (otherPosition.z - position.z) * direction.x;
	float distance = (otherPosition.x - position.x) * direction.x + (otherPosition.z - position.z) * direction.y;
	if (distance > FishtailMinDistance && distance < FishtailMaxDistance
		&& fabsf(side) > FishtailMinSide && fabsf(side) < FishtailMaxSide)
		return true;
	return false;
}

// 0x004BEDE0
bool aiRaceBrain::TryFishtail(mcRacer *racer)
{
	if (CanFishtail(GetPosition(), GetVelocity(), racer->GetObstacleMatrix().d, racer->GetVelocity(), true)) {
		Displayf("entering fishtail");
		EnterPersonality(mcRaceOpponent::FISHTAIL_PLAYER, 0.5f, racer);
		return true;
	}
	return false;
}

// 0x004BEE50
bool aiRaceBrain::CanAttackCop(const Vector3 &toCop, const Vector3 &toRacer, const Vector3 &direction, const Vector3 &, const Vector3 &,
	const Vector3 &velocity, const Vector3 &, const Vector3 &copVelocity)
{
	Printf("considering attack: ");
	if (toCop.Mag2() < 1000.0f && toRacer.Mag2() < 1000.0f) {
		Printf("near...");
		if (toRacer.Dot(direction) >= -7.0f) {
			Printf("not behind...");
			if (copVelocity.Mag() / (velocity.Mag() + 0.001f) > 0.8f) {
				Printf("fast...");
				Printf("attack!");
				return true;
			}
		}
	}
	Printf("reject\n");
	return false;
}

// 0x004BEFB0
bool aiRaceBrain::TryAttackCop(mcRacer *racer)
{
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
		if (opponent->Kind == aiOpponent::KIND_COP && opponent->Brain->GetTarget() == racer) {
			Vector3 toCop, toRacer, direction, copDirection, racerDirection;
			mcCar *car = opponent->Car;
			toCop.Subtract(car->Matrix.d, GetPosition());
			toRacer.Subtract(racer->GetObstacleMatrix().d, GetPosition());
			direction.Scale(GetBackward(), -1.0f);
			// The two directions are not used, and nothing sets the vectors for them.
			const Vector3 &copBackward = opponent->Brain->GetBackward();
			const Vector3 &racerBackward = racer->GetObstacleMatrix().c;
			if (CanAttackCop(toCop, toRacer, direction, copDirection, racerDirection, GetVelocity(), racer->GetVelocity(), opponent->Velocity)) {
				Displayf("I'll take out that cop");
				EnterPersonality(mcRaceOpponent::ATTACK_COPS, 0.5f, opponent);
				return true;
			}
		}
	}
	return false;
}

// 0x004BF140
bool aiRaceBrain::IsWayStraight()
{
	if (GetSpeed() < 60.0f * 0.44704f || Goal.Unknown34 < 1.0f)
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

// 0x004BF1F0
bool aiRaceBrain::TryUseSST()
{
	carSSTurbo *turbo = GetCar()->GetSim()->SSTurbo;
	float strength;
	mcCar *car;
	turbo->FindLeader(strength, car);
	if (turbo->CanActivate() && !WantsSST && IsWayStraight()) {
		EnterPersonality(mcRaceOpponent::USE_SST, 0.0f, 0);
		return true;
	}
	return false;
}

// 0x004BF260
aiRaceBrain::aiRaceBrain(aiOpponent *opponent, aiPathGraph *pathGraph, aiShortcut *preRacePath, int index)
	: aiBrain(opponent, pathGraph, preRacePath)
{
	ClearPersonality();
	SetIndex(index);
}
