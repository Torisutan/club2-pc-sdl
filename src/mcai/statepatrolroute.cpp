// "PatrolRoute" is what GetName returns. The file name and the other names are ours.
#include "mcai/state.h"
#include "core/output.h"
#include "mcai/brain.h"
#include "mcai/pathgraph.h"
#include "mcai/railnetwork.h"


static float NodeRadius = 10.0f;                         // 0x006629C0

// Looks for the rail that leads to the target, among those that begin where one of this road ends.
// 0x004BB0F0
void aiStatePatrolRoute::Enter()
{
	int shortcut;
	if (Brain->PathGraph)
		Brain->PathGraph->AdvanceCurrentIsect(shortcut);
	Vector3 target;
	Brain->GetPatrolTarget(target);
	int rail = aiRailNetwork::Get()->FindRail(Brain->GetPosition());
	if (rail < 0)
		return;
	Rail = (unsigned short)rail;
	float bestDistance = 999999.0f;
	unsigned short best = NoRail;
	aiRail *first = aiRailNetwork::Get()->GetRail(Rail);
	aiRoad *road = aiRailNetwork::Get()->GetRoad(first->Road);
	for (int i = 0; i < road->NumRails; i++) {
		aiRail *roadRail = aiRailNetwork::Get()->GetRail(road->Rails[i]);
		if (roadRail->Flags & 0xc)
			continue;
		aiRailNode *node = aiRailNetwork::Get()->GetNode(roadRail->EndNode);
		for (int j = 0; j < node->NumRails; j++) {
			unsigned short next = (unsigned short)(node->FirstRail + j);
			aiRail *nextRail = aiRailNetwork::Get()->GetRail(next);
			float distance = aiRailNetwork::Get()->GetRouter()->FindDistance(nextRail, target);
			if (distance < bestDistance) {
				bestDistance = distance;
				best = next;
			}
		}
	}
	Rail = best;
}

// 0x004BB230
bool aiStatePatrolRoute::GetTarget(Vector3 &position)
{
	if (!Brain->PathGraph) {
		position.Zero();
		return false;
	}
	aiRoad *isect = Brain->PathGraph->GetCurrentIsect();
	if (!isect) {
		position.Zero();
		return false;
	}
	position.x = isect->Center.x;
	position.y = 0.0f;
	position.z = isect->Center.y;
	return true;
}

// 0x004BB270
bool aiStatePatrolRoute::Update()
{
	unsigned short rail = Rail;
	if (rail == NoRail)
		return false;
	aiRailNode *node = RAILNETWORK->GetNode(RAILNETWORK->GetRail(rail)->EndNode);
	Vector3 offset;
	offset.Subtract(node->Position, Brain->GetPosition());
	if (offset.x * offset.x + offset.z * offset.z > NodeRadius * NodeRadius)
		return true;
	if (node->NumRails < 1) {
		Rail = NoRail;
		return false;
	}
	if (node->Flags & aiRailNode::FLAG_WAIT) {
		const Vector3 &direction = Brain->GetDirection();
		if (offset.x * direction.x + offset.z * direction.z > 0.0f)
			return true;
	}

	Vector3 target;
	if (!Brain->GetPatrolTarget(target) || !RAILNETWORK->GetRouter()->FindNextRail(rail, target, &Rail)) {
		Rail = NoRail;
		return false;
	}
	aiRail *next = RAILNETWORK->GetRail(Rail);
	aiRail *after = RAILNETWORK->GetRail(RAILNETWORK->GetNode(next->EndNode)->FirstRail);
	if (next->Road != after->Road) {
		aiRoad *road = RAILNETWORK->GetRoad(after->Road);
		if (Vector2(target.x, target.z).Dist2(road->Center) <= road->LeftRadius * road->LeftRadius) {
			Printf("advance route...\n");
			if (!Brain->PathGraph)
				return false;
			int shortcut;
			Brain->PathGraph->AdvanceCurrentIsect(shortcut);
			if (!Brain->GetPatrolTarget(target) || !RAILNETWORK->GetRouter()->FindNextRail(rail, target, &Rail)) {
				Rail = NoRail;
				return false;
			}
		}
	}

	// Takes the rail beside it if that one is closer to the target.
	unsigned short left = next->Left;
	unsigned short right = next->Right;
	if (RAILNETWORK->GetRoad(next->Road)->Type == aiRoad::TYPE_INTERSECTION)
		return true;
	if (left == NoRail && right == NoRail)
		return true;
	float distance = RAILNETWORK->GetRouter()->FindDistance(next, target);
	if (!(distance > 100.0f))
		return true;
	if (left == NoRail) {
		if (right == NoRail)
			return true;
		left = RAILNETWORK->GetRail(right)->Right;
	}
	if (left != NoRail) {
		aiRail *leftRail = RAILNETWORK->GetRail(left);
		float leftDistance = RAILNETWORK->GetRouter()->FindDistance(leftRail, target);
		if (leftDistance < distance) {
			distance = leftDistance;
			Rail = left;
		}
		if (right == NoRail)
			right = leftRail->Left;
	}
	if (right != NoRail) {
		aiRail *rightRail = RAILNETWORK->GetRail(right);
		if (RAILNETWORK->GetRouter()->FindDistance(rightRail, target) < distance)
			Rail = right;
	}
	return true;
}

// 0x004BB550
aiStatePatrolRoute::aiStatePatrolRoute(aiBrain *brain) : aiStatePatrol(brain)
{
}

// 0x004BB580
const char *aiStatePatrolRoute::GetName()
{
	return "PatrolRoute";
}
