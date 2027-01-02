// The file name is in the exe, "Chase" is what GetName returns. The other names are ours.
#include "mcai/state.h"
#include "core/new.h"
#include "mcai/brain.h"
#include "mcai/steersources.h"
#include "mcgame/racer.h"
#include "vector/mathutil.h"


// The distance to stop from a speed, with 12 miles per hour (5.36448) less in each second.
inline float GetStoppingDistance(float speed)
{
	return Clamp(speed * speed * (1.0f / 10.72896f), 1.0f, 100.0f);
}

// 0x004BA6F0
aiStateChase::aiStateChase(aiBrain *brain) : aiStateSteer(brain)
{
	ChaseSource = NEW aiSteerSourceChase;
	Source = ChaseSource;
	Clear(true);
	From = 0;
	To = 0;
}

// 0x004BA760
const char *aiStateChase::GetName()
{
	return "Chase";
}

// 0x004BA770
aiStateChase::~aiStateChase()
{
}

// 0x004BA780
void aiStateChase::Enter()
{
	ChaseSource->Clear();
}

// 0x004BA790
void aiStateChase::FUN_004ba790(bool on)
{
	ChaseSource->Unknown500 = on;
}

// 0x004BA7B0
void aiStateChase::FUN_004ba7b0(bool on)
{
	ChaseSource->Unknown501 = on;
}

// 0x004BA7D0
void aiStateChase::SetRoads(aiRoad *from, aiRoad *to)
{
	From = from;
	To = to;
}

// 0x004BA7F0
void aiStateChase::UpdateRoads()
{
	if (From && To) {
		Vector3 direction(Brain->GetBackward());
		direction.Negate();
		ChaseSource->SetTarget(Brain->GetPosition(), direction, From, To);
	} else {
		aiObstacle *target = Brain->GetTarget();
		if (target) {
			ChaseSource->SetTarget(Brain->GetPosition(), ORIGIN, target->GetObstacleMatrix().d);
		} else {
			AtEnd = true;
			return;
		}
	}
	AtEnd = !ChaseSource->UpdateRoadPath();
	if (!AtEnd)
		Start(true);
}

// 0x004BA8D0
bool aiStateChase::GetSpheres(aiSteerSpheres &spheres, float &speed)
{
	bool behind = false;
	float distance = 0.0f;
	aiObstacle *target = Brain->GetTarget();
	if (target) {
		Vector3 offset;
		offset.Set(Brain->GetPosition());
		offset.Subtract(target->GetObstacleMatrix().d);
		distance = sqrtf(offset.x * offset.x + offset.z * offset.z);
		Vector3 direction;
		direction = target->GetVelocity();
		float targetSpeed = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
		if (targetSpeed < 1.0f)
			direction = -target->GetObstacleMatrix().c;
		else
			direction.Normalize();
		behind = direction.x * offset.x + direction.z * offset.z > 0.8f;
		if (distance < GetStoppingDistance(targetSpeed))
			return false;
	}
	UpdateRoads();
	if (!AtEnd) {
		Update();
		if (NumSpheres) {
			int count = Min(NumSpheres, (int)MaxSpheres);
			if (HasLast) {
				spheres.HasLast = true;
				spheres.Last.Copy(Last);
			} else {
				spheres.HasLast = false;
			}
			for (int i = 0; i < count; i++)
				spheres.Next[i].Copy(Spheres[i]);
			spheres.NumNext = (unsigned short)count;
			if (behind && distance < 500.0f) {
				speed = 62.5f * 0.44704f;
				return true;
			}
			speed = 250.0f * 0.44704f;
			return true;
		}
	}
	return false;
}


// 0x004BAB20
bool aiStateChase::GetGoal(Vector3 &position, Vector3 &direction, float &speed)
{
	aiObstacle *target = Brain->GetTarget();
	if (!target)
		return false;
	Vector3 targetDirection;
	targetDirection = target->GetVelocity();
	float targetSpeed = sqrtf((targetDirection.x * targetDirection.x + targetDirection.y * targetDirection.y) + targetDirection.z * targetDirection.z);
	if (targetSpeed < 1.0f)
		targetDirection = -target->GetObstacleMatrix().c;
	else
		targetDirection.Normalize();
	Vector3 offset;
	offset.Set(target->GetObstacleMatrix().d);
	offset.Subtract(Brain->GetPosition());
	Vector3 way;
	way.Normalize(offset);
	float across = targetDirection.x * way.x + targetDirection.z * way.z;
	bool comes = across < -0.1f;
	float distance = sqrtf(offset.x * offset.x + offset.z * offset.z);
	float stoppingDistance = GetStoppingDistance(targetSpeed);
	if (comes && distance < stoppingDistance) {
		position = target->GetObstacleMatrix().d;
		float share = Brain->GetSpeed() * 0.25f + targetSpeed;
		if (share > 0.1f)
			share = targetSpeed / share;
		float ahead = -(share * distance * across);
		position.Add(targetDirection * ahead);
		position.x += targetDirection.z * distance * 0.05f;
		position.z -= targetDirection.x * distance * 0.05f;
		float goalDistance = position.Dist(Brain->GetPosition());
		if (goalDistance < 50.0f)
			speed = (goalDistance + goalDistance) * 0.44704f;
		else
			speed = 100.0f * 0.44704f;
		direction = targetDirection;
	} else {
		direction = way;
		position = target->GetObstacleMatrix().d;
		speed = 250.0f * 0.44704f;
	}
	return true;
}

