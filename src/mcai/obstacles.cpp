// How an opponent drives around what is in its way. The file name and all names are ours.
#include "mcai/opponent.h"

#include "data/qsort.h"
#include "mcai/ambientvehicle.h"
#include "mcai/brain.h"
#include "mcai/distance.h"
#include "mcgame/car.h"
#include "vector/geometry.h"
#include "vector/sumorder.h"
#include <string.h>


enum { MaxInWay = 10 };

static float LookAheadTime = 2.0f;                       // 0x00662924

static Vector3 SortPosition;                             // 0x006990F4

// What is known of the way from one obstacle to another one.
enum {
	WAY_FROM_LEFT = 1, WAY_LEFT_TO_LEFT = 2, WAY_LEFT_TO_RIGHT = 4,
	WAY_FROM_RIGHT = 0x10, WAY_RIGHT_TO_LEFT = 0x20, WAY_RIGHT_TO_RIGHT = 0x40
};

static char Ways[MaxInWay][MaxInWay];                    // 0x00699088
static int Depth;                                        // 0x006990EC
static float BestCost;                                   // 0x006990F0
static Vector3 BestPoint;                                // 0x00699100
static Vector3 NearLeft[MaxInWay];                       // 0x00699120
static Vector3 FarRight[MaxInWay];                       // 0x00699198
static Vector3 FarLeft[MaxInWay];                        // 0x00699210
static Vector3 FirstPoint;                               // 0x00699288
static Vector3 NearRight[MaxInWay];                      // 0x00699298

// 0x004BF9B0
static bool SafeNormalize(Vector3 &v)
{
	float mag2 = v.Length2();
	if (mag2 < 0.001f)
		return false;
	v.Scale(mag2 != 0.0f ? 1.0f / sqrtf(mag2) : 0.0f);
	return true;
}

// 0x004BFA30
int aiOpponent::FindPathPoint(const Vector3 &position)
{
	float best = FLT_MAX;
	int index = 0;
	for (int i = 0; i < NumPathPoints; i++) {
		float distance = Dist2(position, Path[i]);
		if (distance < best) {
			best = distance;
			index = i;
		}
	}
	return index;
}

// 0x004BFBE0
static bool IsBesideLeft(const Vector3 &position, const Vector3 &corner, const Vector3 &point)
{
	if (Dist2(position, corner) < 1.0f)
		return true;
	Vector3 toPoint = point;
	toPoint.Subtract(position);
	toPoint.Normalize();
	return toPoint.CrossY(corner - position) < 0.1f || Dot132(toPoint, corner - position) < 0.0f;
}

// 0x004BFCC0
static bool IsBesideRight(const Vector3 &position, const Vector3 &corner, const Vector3 &point)
{
	if (Dist2(position, corner) < 1.0f)
		return true;
	Vector3 toPoint = point;
	toPoint.Subtract(position);
	toPoint.Normalize();
	return toPoint.CrossY(corner - position) > -0.1f || Dot132(toPoint, corner - position) < 0.0f;
}

// 0x004BFDA0
float aiOpponent::GetPathDistance(const Vector3 &position)
{
	bool positive = false;
	float best = FLT_MAX;
	for (int i = 0; i < NumPathPoints - 1; i++) {
		float distance;
		if (i < NumPathPoints - 2)
			distance = position.FlatDist2(Path[i]);
		else
			distance = Distance2LineToPoint(Path[i], PathDirections[i], position);
		if (distance < best) {
			best = distance;
			Vector3 normal(PathDirections[i].z, 0.0f, -PathDirections[i].x);
			if (!(normal.FlatDot(position) > normal.FlatDot(Path[i])))
				positive = true;
			else
				positive = false;
		}
	}
	return (positive ? 1.0f : -1.0f) * sqrtf(best);
}

// 0x004BFE80
static int CompareDistance(const void *a, const void *b)
{
	aiObstacle *obstacleA = *(aiObstacle **)a;
	aiObstacle *obstacleB = *(aiObstacle **)b;
	float distanceA = Dist2(SortPosition, obstacleA->GetObstacleMatrix().d);
	float distanceB = Dist2(SortPosition, obstacleB->GetObstacleMatrix().d);
	return distanceA < distanceB ? -1 : 1;
}

// 0x004BFF30
bool aiOpponent::SplitTruck(aiObstacle *obstacle, const Vector3 &direction, float time)
{
	if (obstacle->Virtual14() != aiAmbientVehicle::OBSTACLE_TYPE)
		return false;
	aiAmbientVehicle *vehicle = (aiAmbientVehicle *)obstacle;
	if (!vehicle->Trailer)
		return false;
	const Vector3 &backward = obstacle->GetObstacleMatrix().c;
	if (fabsf(backward.x * direction.x + backward.z * direction.z) > 0.4f)
		return false;

	Vector3 trailerCenter;
	Vector3 truckCenter(0.0f, 0.0f, -2.3f);
	TransformInOrder<231, 123, 123>(truckCenter, truckCenter, vehicle->Matrix);
	trailerCenter.Average(vehicle->Type->WheelPositions[9], vehicle->Type->WheelPositions[8]);
	trailerCenter.z += 0.1f;
	TransformInOrder<231, 123, 123>(trailerCenter, trailerCenter, vehicle->Trailer->Inst.Matrix);

	Vector2 size;
	obstacle->GetSize(size);
	size.y = 3.95f;
	Truck.Size.Set(size);
	Truck.SetMatrix(obstacle->GetObstacleMatrix());
	Truck.Matrix.d.Set(truckCenter);
	Truck.Velocity.Set(obstacle->GetVelocity());

	Vector2 trailerSize;
	obstacle->GetSize(trailerSize);
	trailerSize.y = 2.6f;
	Trailer.Size.Set(trailerSize);
	Trailer.SetMatrix(obstacle->GetObstacleMatrix());
	Trailer.Matrix.d.Set(trailerCenter);
	Trailer.Velocity.Set(obstacle->GetVelocity());
	return true;
}

// The first obstacle between two places.
// 0x004C0110
aiObstacle *aiOpponent::FindObstacle(const Vector3 &from, const Vector3 &to, float margin, int except)
{
	Vector3 direction = to;
	direction.Subtract(from);
	float distance = sqrtf(direction.z * direction.z + direction.y * direction.y + direction.x * direction.x);
	if (distance < 1e-6f)
		return 0;
	direction.InvScale(distance);
	for (int i = 0; i < InWay.Count; i++) {
		if (i != except && InWay.Obstacles[i]->IsInTheWay(from, direction, distance, Velocity, margin, 0))
			return InWay.Obstacles[i];
	}
	return 0;
}

// Goes on from a corner of an obstacle: straight to the goal, or past the next ones. The cost is how much the car has to turn.
// 0x004C0210
void aiOpponent::FindWay(const Vector3 &position, const Vector3 &direction, int obstacle, const Vector3 &nearCorner,
	const Vector3 &farCorner, bool left, float cost)
{
	Vector3 toCorner = nearCorner;
	toCorner.Subtract(position);
	if (toCorner.FlatDot(direction) < 0.0f)
		return;
	toCorner.y = 0.0f;
	if (!SafeNormalize(toCorner))
		toCorner = direction;
	cost += fabsf(toCorner.x * direction.z - toCorner.z * direction.x);
	if (BestCost != FLT_MAX && cost > BestCost)
		return;

	bool blocked = FindObstacle(farCorner, Brain->Goal.Position, HalfWidth, -1) != 0;
	if (blocked && Depth <= MaxRecursion && obstacle < InWay.Count - 1) {
		Depth++;
		for (int i = obstacle + 1; i < InWay.Count; i++) {
			Vector3 toObstacle;
			toObstacle.Subtract(InWay.Obstacles[i]->GetObstacleMatrix().d, position);
			if (toObstacle.x * toCorner.x + toObstacle.z * toCorner.z + toObstacle.y * toCorner.y > 0.0f) {
				if (left) {
					if (!(Ways[obstacle][i] & WAY_FROM_LEFT)) {
						if (!FindObstacle(farCorner, NearLeft[i], HalfWidth + ObstructionMargin, -1))
							Ways[obstacle][i] |= WAY_LEFT_TO_LEFT;
						if (!FindObstacle(farCorner, NearRight[i], HalfWidth + ObstructionMargin, -1))
							Ways[obstacle][i] |= WAY_LEFT_TO_RIGHT;
						Ways[obstacle][i] |= WAY_FROM_LEFT;
					}
					if (Ways[obstacle][i] & WAY_LEFT_TO_LEFT)
						FindWay(farCorner, toCorner, i, NearLeft[i], FarLeft[i], true, cost);
					if (Ways[obstacle][i] & WAY_LEFT_TO_RIGHT)
						FindWay(farCorner, toCorner, i, NearRight[i], FarRight[i], false, cost);
				} else {
					if (!(Ways[obstacle][i] & WAY_FROM_RIGHT)) {
						if (!FindObstacle(farCorner, NearLeft[i], HalfWidth + ObstructionMargin, -1))
							Ways[obstacle][i] |= WAY_RIGHT_TO_LEFT;
						if (!FindObstacle(farCorner, NearRight[i], HalfWidth + ObstructionMargin, -1))
							Ways[obstacle][i] |= WAY_RIGHT_TO_RIGHT;
						Ways[obstacle][i] |= WAY_FROM_RIGHT;
					}
					if (Ways[obstacle][i] & WAY_RIGHT_TO_LEFT)
						FindWay(farCorner, toCorner, i, NearLeft[i], FarLeft[i], true, cost);
					if (Ways[obstacle][i] & WAY_RIGHT_TO_RIGHT)
						FindWay(farCorner, toCorner, i, NearRight[i], FarRight[i], false, cost);
				}
			}
		}
		Depth--;
	} else {
		Vector3 toGoal = Brain->Goal.Position;
		toGoal.Subtract(farCorner);
		if (SafeNormalize(toGoal)) {
			float turn = fabsf(toGoal.x * toCorner.z - toGoal.z * toCorner.x);
			if (blocked)
				turn += 1.0f;
			cost += turn;
		}
		if (cost < BestCost) {
			BestCost = cost;
			BestPoint = FirstPoint;
		}
	}
}

// 0x004C0630
void aiOpponent::FindObstacles()
{
	InWay.Count = 0;
	Nearby.Count = 0;
	const Matrix34 &matrix = Car->Sim->Collider->GetMatrix();
	aiObstacle *target = Brain->GetTarget();
	Vector3 front = matrix.d;
	front.Subtract(matrix.c * HalfLength);
	Vector3 goal = Brain->Goal.Position;
	Vector3 direction = PathDirections[0];
	direction.Scale((Speed + 1.0f) * LookAheadTime);
	float distance = direction.Mag();
	if (distance < 1.0f)
		return;
	direction.InvScale(distance);
	if (distance < 20.0f)
		distance = 20.0f;

	aiObstacle *lists[9];
	RAILNETWORK->Obstacles->GetNeighborsAhead(Cell, Direction, lists);
	int i;
	for (i = 0; i < 9; i++) {
		for (aiObstacle *obstacle = lists[i]; obstacle; obstacle = obstacle->Next) {
			float time;
			if (obstacle != this && obstacle != target
				&& obstacle->IsInTheWay(front, direction, distance, Velocity, 10.0f, &time)) {
				Nearby.Obstacles[Nearby.Count] = obstacle;
				Nearby.Count++;
				if (Nearby.Count >= aiObstacleList::MaxObstacles)
					break;
			}
		}
		if (Nearby.Count >= aiObstacleList::MaxObstacles)
			break;
	}
	if (Nearby.Count > 1) {
		SortPosition = matrix.d;
		ageQsort(Nearby.Obstacles, Nearby.Count, sizeof(aiObstacle *), CompareDistance);
		if (Nearby.Count > MaxInWay)
			Nearby.Count = MaxInWay;
	}

	HasTrailer = false;
	for (i = 0; i < Nearby.Count; i++) {
		if (InWay.Count >= MaxInWay - 1)
			break;
		const Matrix34 &other = Nearby.Obstacles[i]->GetObstacleMatrix();
		if (Dist2(goal, other.d) < 16.0f)
			continue;
		Vector3 relative = Velocity;
		relative.Subtract(Nearby.Obstacles[i]->GetVelocity());
		if (relative.Dot(Velocity) < -0.1f)
			continue;
		Vector3 offset = front - other.d;
		if (relative.Mag() * LookAheadTime < offset.Mag())
			continue;
		if (!Nearby.Obstacles[i]->IsInTheWay(front, direction, distance, Velocity, HalfWidth + ObstructionMargin, &Nearby.Times[i]))
			continue;
		if (Brain->Line.IsValid()) {
			// Not if it is beside the way when the car gets there.
			Vector3 position = Nearby.Obstacles[i]->GetObstacleMatrix().d;
			position.AddScaled(Nearby.Obstacles[i]->GetVelocity(), Nearby.Times[i]);
			float side = GetPathDistance(position);
			Vector2 size;
			float radius = Nearby.Obstacles[i]->GetSize(size) + 1.0f;
			side = fabsf(side);
			if (radius < side)
				continue;
		}
		if (!HasTrailer && SplitTruck(Nearby.Obstacles[i], direction, Nearby.Times[i])) {
			HasTrailer = true;
			InWay.Obstacles[InWay.Count] = &Truck;
			InWay.Times[InWay.Count] = Nearby.Times[i];
			InWay.Count++;
			InWay.Obstacles[InWay.Count] = &Trailer;
			InWay.Times[InWay.Count] = Nearby.Times[i];
			InWay.Count++;
		} else {
			InWay.Obstacles[InWay.Count] = Nearby.Obstacles[i];
			InWay.Times[InWay.Count] = Nearby.Times[i];
			InWay.Count++;
		}
	}
}

// 0x004C0B60
void aiOpponent::AvoidObstacles()
{
	if (InWay.Count == 0)
		return;
	Vector3 position = Car->Sim->Collider->GetMatrix().d;
	Vector3 ahead = Direction;
	BestCost = FLT_MAX;
	Depth = 0;
	Vector3 direction = PathDirections[0];
	int i;
	for (i = 0; i < InWay.Count; i++) {
		int point = FindPathPoint(InWay.Obstacles[i]->GetObstacleMatrix().d);
		Vector3 pathDirection = PathDirections[point];
		InWay.Obstacles[i]->GetCorners(InWay.Times[i], pathDirection, HalfWidth + PassingMargin,
			NearLeft[i], FarLeft[i], NearRight[i], FarRight[i]);
		if (IsBesideLeft(position, NearLeft[i], FarLeft[i])) {
			if (Dist2(position, FarLeft[i]) < 3.0f)
				FarLeft[i] = position + Direction * 3.0f;
			NearLeft[i] = FarLeft[i];
		}
		if (IsBesideRight(position, NearRight[i], FarRight[i])) {
			if (Dist2(position, FarRight[i]) < 3.0f)
				FarRight[i] = position + Direction * 3.0f;
			NearRight[i] = FarRight[i];
		}
	}

	memset(Ways, 0, sizeof(Ways));
	static Vector3 leftNear;                             // 0x00699334
	static Vector3 leftFar;                              // 0x00699328
	static Vector3 rightNear;                            // 0x0069931C
	static Vector3 rightFar;                             // 0x00699310
	for (i = 0; i < InWay.Count; i++) {
		leftNear = NearLeft[i];
		leftFar = FarLeft[i];
		rightNear = NearRight[i];
		rightFar = FarRight[i];
		for (int side = 0; side <= 1; side++) {
			Vector3 nearCorner = side ? rightNear : leftNear;
			Vector3 farCorner = side ? rightFar : leftFar;
			float cost = 0.0f;
			if (Brain->Line.IsValid()) {
				float distance = Brain->GetLineDistance(nearCorner);
				if (distance < 2.0f)
					cost = (2.0f - distance) * 0.5f;
			}
			if (Brain->Line.IsValid())
				GetPathDistance(nearCorner);	// the exe has the call (0x004C0FAF), nothing uses the result
			if (direction.FlatDot(nearCorner - position) > 0.0f && Dist2(position, farCorner) > 9.0f) {
				int point = FindPathPoint(nearCorner);
				const Vector3 &pathPoint = Path[point];
				const Vector3 &pathDirection = PathDirections[point];
				float cross = pathDirection.CrossY(nearCorner - pathPoint);
				if (side > 0)
					cross *= -1.0f;
				if (cross < 0.0f && !FindObstacle(position, pathPoint, HalfWidth + ObstructionMargin, i)) {
					nearCorner = farCorner = pathPoint;
				} else if (FindObstacle(position, nearCorner, HalfWidth + ObstructionMargin, i))
					continue;
				FirstPoint = nearCorner;
				FirstPoint.Set(nearCorner);	// the exe stores it twice (0x004C10E2 to 0x004C1109)
				FindWay(position, ahead, i, nearCorner, farCorner, side == 0, cost);
			}
		}
	}

	if (BestCost != FLT_MAX) {
		Goal.Position.Set(BestPoint);
		Goal.Direction.Set(PathDirections[FindPathPoint(Goal.Position)]);
	}
}
