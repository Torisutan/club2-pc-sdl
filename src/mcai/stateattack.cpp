// "Attack" is what GetName returns. The file name and the other names are ours.
#include "mcai/state.h"
#include "data/random.h"
#include "mcai/brain.h"
#include "mcai/distance.h"
#include "mcai/opponent.h"
#include "mcai/racebrains.h"
#include "mcaudio/mcaudiomgr.h"


// 0x004C1550
aiStateAttack::aiStateAttack(aiBrain *brain) : aiState(brain)
{
	Over = false;
}

// 0x004C1570
const char *aiStateAttack::GetName()
{
	return "Attack";
}

// 0x004C1580
bool aiStateAttack::IsOver()
{
	return Over;
}

// 0x004C1590
aiStateAttack::~aiStateAttack()
{
}

// 0x004C15A0
void aiStateAttack::Enter()
{
	if (Param & BLOCK)
		Unknown14 = Random.frand(5.0f, 15.0f);
	else
		Unknown14 = 1.0f;
}

inline float FlatDot(const Vector3 &a, const Vector3 &b)
{
	return a.x * b.x + a.z * b.z;
}

// 0x004C15F0
bool aiStateAttack::GetGoal(Vector3 &position, Vector3 &direction, float &speed)
{
	aiObstacle *target = Brain->GetTarget();
	Vector3 raceDirection = ORIGIN;
	Vector3 racePosition = ORIGIN;
	bool races = false;
	if (Brain->Type == aiBrain::TYPE_RACE) {
		float raceSpeed;
		races = Brain->Race->GetGoal(racePosition, raceDirection, raceSpeed);
	}
	if (!target)
		return false;

	Vector3 targetDirection = target->GetVelocity();
	float targetSpeed = targetDirection.Length();
	if (targetSpeed < 1.0f)
		targetDirection = -target->GetObstacleMatrix().c;
	else
		targetDirection.Normalize();
	const Vector3 &center = Brain->GetPosition();
	const Vector3 &targetCenter = target->GetObstacleMatrix().d;
	Vector3 way;
	way.x = targetCenter.x - center.x;
	way.z = targetCenter.z - center.z;
	float distance = sqrtf(way.z * way.z + way.x * way.x);
	float scale = 1.0f / distance;
	way.x *= scale;
	way.z *= scale;

	if (Param & (NOT_FIRST | FIRST)) {
		if (target->GetObstacleMatrix().d.FlatDist2(Brain->GetPosition()) < 200.0f) {
			if (targetSpeed < 10.0f) {
				if (Brain->Type == aiBrain::TYPE_COP && target->Virtual14() == 0)
					AUDIOMGR->FUN_0052b3d0();
				return false;
			}
			if (Brain->Type == aiBrain::TYPE_COP && target->Virtual14() == 0)
				AUDIOMGR->FUN_0052b3e0(0);
		}
	}

	const Vector3 &backward = Brain->GetBackward();
	float across = -FlatDot(targetDirection, backward);
	if (across < -0.1f) {
		// It comes: to where they meet.
		position = target->GetObstacleMatrix().d;
		float share = Brain->GetSpeed() * 0.25f + targetSpeed;
		if (share > 0.1f)
			share = targetSpeed / share;
		float ahead = -(share * across * distance);
		Vector3 offset;
		offset.Scale(targetDirection, ahead);
		position.Add(offset);
		position.x += targetDirection.z * distance * 0.05f;
		position.z -= targetDirection.x * distance * 0.05f;
		float goalDistance = position.Dist(Brain->GetPosition());
		if (goalDistance < 50.0f)
			speed = (goalDistance + goalDistance) * 0.44704f;
		else
			speed = 100.0f * 0.44704f;
	} else if (Param & (ALONGSIDE | BLOCK | NUDGE)) {
		position = target->GetObstacleMatrix().d;
		position.AddScaled(targetDirection, Unknown14 * 0.5f);
		if (targetDirection.z * way.x - targetDirection.x * way.z > 0.0f)
			across = -across;
		if (targetDirection.z * way.z + targetDirection.x * way.x < 0.0f) {
			if (Param & NUDGE) {
				speed = 0.0f;
			} else if (Param & ALONGSIDE) {
				speed = 0.0f;
				position.x += targetDirection.z * across * 2.0f;
				position.z -= targetDirection.x * across * 2.0f;
			} else {
				speed = targetSpeed;
			}
		} else {
			position.x += targetDirection.z * across * 2.0f;
			position.z -= targetDirection.x * across * 2.0f;
			speed = 250.0f * 0.44704f;
		}
		if (Param & BLOCK)
			position.AddScaled(targetDirection, Unknown14 * 0.5f);
		else
			position.AddScaled(targetDirection, 50.0f);
	} else if (Param & FISHTAIL) {
		Over = false;
		Over = !aiRaceBrain::CanFishtail(Brain->GetPosition(), Brain->GetVelocity(), target->GetObstacleMatrix().d, target->GetVelocity(), false);
		if (!races)
			return false;
		Vector3 toGoal;
		const Vector3 &carPosition = Brain->GetPosition();
		toGoal.x = racePosition.x - carPosition.x;
		toGoal.z = racePosition.z - carPosition.z;
		toGoal.y = 0.0f;
		toGoal.Normalize();
		targetDirection.Set(-toGoal.z, 0.0f, toGoal.x);
		if (way.x * targetDirection.x + way.z * targetDirection.z < 0.0f)
			targetDirection.Set(-targetDirection.x, 0.0f, -targetDirection.z);
		position.Scale(toGoal, 10.0f);
		position.AddScaled(targetDirection, 3.0f);
		position.Add(target->GetObstacleMatrix().d);
		direction.Subtract(position, Brain->GetPosition());
		direction.Normalize();
		speed = 300.0f * 0.44704f;
		return true;
	} else if (Param & RAM) {
		Over = false;
		Over = !aiRaceBrain::CanRam(Brain->GetPosition(), Brain->GetVelocity(), target->GetObstacleMatrix().d, target->GetVelocity(), true);
		if (!races)
			return false;
		Vector3 toGoal;
		const Vector3 &carPosition = Brain->GetPosition();
		toGoal.x = racePosition.x - carPosition.x;
		toGoal.z = racePosition.z - carPosition.z;
		toGoal.y = 0.0f;
		toGoal.Normalize();
		targetDirection.Set(-toGoal.z, 0.0f, toGoal.x);
		if (way.x * targetDirection.x + way.z * targetDirection.z < 0.0f)
			targetDirection.Set(-targetDirection.x, 0.0f, -targetDirection.z);
		position.Scale(toGoal, 8.0f);
		position.AddScaled(targetDirection, 2.0f);
		position.Add(target->GetObstacleMatrix().d);
		direction.Subtract(position, Brain->GetPosition());
		direction.Normalize();
		speed = 300.0f * 0.44704f;
		return true;
	} else {
		bool comes = targetDirection.z * way.z + targetDirection.x * way.x < -0.1f;
		direction = -target->GetObstacleMatrix().c;
		direction.Normalize();
		position = target->GetVelocity();
		position.Add(target->GetObstacleMatrix().d);
		if (comes) {
			speed = 0.0f;
			return true;
		}
		speed = 250.0f * 0.44704f;
		return true;
	}
	direction = targetDirection;
	return true;
}

