// "Patrol" is what GetName returns. The file name and the other names are ours.
#include "mcai/state.h"
#include "data/random.h"
#include "mcai/brain.h"
#include "mcai/distance.h"
#include "mcai/railnetwork.h"
#include "mcai/opponent.h"


static float NodeRadius = 10.0f;                         // 0x006629C0

// 0x004C1DB0
aiStatePatrol::aiStatePatrol(aiBrain *brain) : aiState(brain)
{
	Rail = NoRail;
}

// 0x004C1DD0
const char *aiStatePatrol::GetName()
{
	return "Patrol";
}

// Takes the rail of this road that begins closest to the car.
// 0x004C1DE0
void aiStatePatrol::Enter()
{
	const Vector3 &position = Brain->GetPosition();
	int rail = RAILNETWORK->FindRail(position);
	if (rail < 0)
		return;
	Rail = (unsigned short)rail;
	unsigned short best = (unsigned short)rail;
	float bestDistance = 999999.0f;
	aiRail *first = RAILNETWORK->GetRail(Rail);
	aiRoad *road = RAILNETWORK->GetRoad(first->Road);
	for (int i = 0; i < road->NumRails; i++) {
		unsigned short index = road->Rails[i];
		aiRail *other = RAILNETWORK->GetRail(index);
		if (other->Flags & 0xc)
			continue;
		float distance = Dist2(position, RAILNETWORK->GetNode(other->StartNode)->Position);
		if (distance < bestDistance) {
			bestDistance = distance;
			best = index;
		}
	}
	Rail = best;
}


static float StopMargin = 5.0f;                          // 0x006629B8

static float LookAhead = 7.5f;                           // 0x006629BC

static float MinSpeed = 30.0f;                           // 0x006629C4, miles per hour

static float MaxSpeed = 45.0f;                           // 0x006629C8

// 0x004C1ED0
bool aiStatePatrol::GetGoal(Vector3 &position, Vector3 &direction, float &speed)
{
	if (!Update())
		return false;
	aiRail *rail = RAILNETWORK->GetRail(Rail);
	aiRailNode *node = RAILNETWORK->GetNode(rail->EndNode);
	aiOpponent *opponent = Brain->GetOpponent();
	Vector3 way = node->Position;
	way.Subtract(Brain->GetPosition());
	float distance = way.Mag();
	float scale = distance > 0.001f ? 1.0f / distance : 0.0f;
	way.Scale(scale);
	if (distance > LookAhead) {
		position.Lerp(LookAhead / distance, Brain->GetPosition(), node->Position);
		float part = RAILNETWORK->FindPart(Rail, position);
		RAILNETWORK->GetPosition(RAILNETWORK->GetRail(Rail), part, position);
		RAILNETWORK->GetDirection(RAILNETWORK->GetRail(Rail), part, direction);
		direction.Normalize();
		way = position;
		way.Subtract(Brain->GetPosition());
		way.Normalize();
	} else {
		position = node->Position;
		direction = node->Direction;
		if (node->Flags & aiRailNode::FLAG_WAIT)
			position.Subtract(direction * (opponent->HalfLength + 2.0f));
	}

	distance = sqrtf(Dist2(node->Position, Brain->GetPosition()));
	if ((node->Flags & aiRailNode::FLAG_WAIT) && distance < 60.0f) {
		if (distance < LookAhead + LookAhead) {
			speed = 0.0f;
		} else {
			float limit = rail->SpeedLimit * 0.1f;
			if (MaxSpeed < limit)
				limit = MaxSpeed;
			speed = limit * (0.5f * 0.44704f);
		}
	} else {
		speed = rail->SpeedLimit * 0.1f + 3.0f * 0.44704f;
		speed = Clamp(speed, MaxSpeed * 0.44704f, MinSpeed * 0.44704f);	// the wrong way round
	}

	float halfWidth = opponent->HalfWidth + 1.0f;
	aiObstacle *closest = 0;
	float look = StopMargin + 20.0f;
	float closestDistance = look * look;
	for (int i = 0; i < opponent->Nearby.Count; i++) {
		aiObstacle *obstacle = opponent->Nearby.Obstacles[i];
		Vector3 offset = obstacle->GetObstacleMatrix().d;
		offset.Subtract(Brain->GetPosition());
		float obstacleDistance = offset.x * offset.x + offset.z * offset.z;
		if (obstacleDistance < closestDistance && way.x * offset.x + way.z * offset.z > 0.0f) {
			const Vector3 &backward = obstacle->GetObstacleMatrix().c;
			float cosine = fabsf(way.x * backward.x + way.z * backward.z);
			Vector2 size;
			obstacle->GetSize(size);
			float side = fabsf(offset.z * way.x - way.z * offset.x);
			if (side < size.x * cosine + (1.0f - cosine) * size.y + halfWidth) {
				closestDistance = obstacleDistance;
				closest = obstacle;
			}
		}
	}
	if (closest) {
		Vector3 stop = closest->GetObstacleMatrix().d;
		Vector2 size;
		closest->GetSize(size);
		float length = size.y + opponent->HalfLength + StopMargin;
		stop.Subtract(way * length);
		float part = RAILNETWORK->FindPart(Rail, stop);
		RAILNETWORK->GetPosition(RAILNETWORK->GetRail(Rail), part, position);
		RAILNETWORK->GetDirection(RAILNETWORK->GetRail(Rail), part, direction);
		direction.Scale(direction.InvMag());
		aiObstacle *obstacle = opponent;
		const Vector3 &backward = obstacle->GetObstacleMatrix().c;
		const Vector3 &closestBackward = closest->GetObstacleMatrix().c;
		if (backward.Dot(closestBackward) < 0.0f) {
			speed = 0.0f;
			return true;
		}
		speed = closest->GetVelocity().Length();
	}
	return true;
}

// Goes on to the next rail at the end of this one.
// 0x004C2540
bool aiStatePatrol::Update()
{
	if (Rail == NoRail)
		return false;
	aiRailNode *node = RAILNETWORK->GetNode(RAILNETWORK->GetRail(Rail)->EndNode);
	float distance = node->Position.FlatDist2(Brain->GetPosition());
	if (NodeRadius * NodeRadius < distance)
		return true;
	if (node->NumRails < 1) {
		Rail = NoRail;
		return false;
	}
	if ((node->Flags & aiRailNode::FLAG_WAIT) && (distance > 16.0f || Brain->GetSpeed() > 30.0f * 0.44704f))
		return true;
	Rail = node->FirstRail + node->NumRails * (Random.irand() & 0xff) / 256;
	return true;
}
