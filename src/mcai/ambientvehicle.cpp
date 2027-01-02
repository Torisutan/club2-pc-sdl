// The file name is in the exe, the names are ours.
#include "mcai/ambientvehicle.h"

#include <float.h>
#include <math.h>

#include "core/new.h"
#include "core/output.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "fx/birth.h"
#include "fx/ptx.h"
#include "gfx/color.h"
#include "gfx/texture.h"
#include "mcai/ambientaudio.h"
#include "mcai/ambienttraffic.h"
#include "mceffects/mceffects.h"
#include "mceffects/swptx.h"
#include "mcgame/netmgr.h"
#include "ph/boundotgrid.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "ph/polygon.h"
#include "ph/simulator.h"
#include "swptx/birth.h"
#include "vector/mathutil.h"
#include "gfx/cubemap.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/viewport.h"
#include "mclevel/glows.h"
#include "mclevel/level.h"
#include "mclevel/light.h"
#include "mclevel/occluder.h"
#include "vector/sumorder.h"


// The defaults of the values below, which are set from them at the start of the program.
static float Unknown00662C4C = 1.34112f;                 // 3 miles per hour
static float Unknown00662C50 = -1.78816f;                // -4 miles per hour
static float Unknown00662C54 = -26.8224f;                // -60 miles per hour
float Unknown00662C58 = 20.0f;                           // where it begins to brake
static float Unknown00662C5C = 2.0f;
static float Unknown00662C60 = 5.0f;
static float Unknown00662C64 = 0.2f;
static float Unknown00662C68 = 0.22352f;                 // 0.5 miles per hour
static float Unknown00662C6C = 44.704f;                  // 100 miles per hour
float SignalSize = 0.35f;                                // 0x00662C74, our name, as the five of the lights on the road
bool Unknown00662C78 = true;                             // whether it remembers the polygon under it
float Unknown00662C7C = 2.0f;                            // how far the rail may be that it returns to
float Unknown00662C80 = 0.65f;                           // the part of the speed limit to start with
float Unknown00662C84 = 0.05f;                           // the first part of a rail, where it does not remember the polygon
Vector4 HeadRoadColor(1.0f, 1.0f, 1.0f, 1.0f);           // 0x00662C88, the light on the road
Vector4 TailRoadColor(0.8f, 0.15f, 0.15f, 1.0f);         // 0x00662C98
Vector4 BrakeRoadColor(1.0f, 0.2f, 0.2f, 1.0f);          // 0x00662CA8
Vector4 SignalColor(0.8f, 0.6f, 0.1f, 1.0f);             // 0x00662CB8
Vector3 Unknown00662CC8(0.0f, 1.0f, 0.0f);               // from the wheels to the start of GroundSegment
bool DrawMirrored = true;                                // 0x00662CD4, on a wet road, a guess

extern const float Unknown00646D28 = 200.0f;
float Unknown00699860 = Unknown00646D28;
static float Unknown0069B698 = Unknown00662C6C / Unknown00662C54 * -0.5f;
asBirthRule SmokeRule;                                   // 0x0069B6A0
asBirthRule BlackSmokeRule;                              // 0x00699890
float Unknown0069988C = Unknown00662C60;                 // the room that it wants in front of it
float Unknown00699864 = Unknown00662C5C;                 // how far from the end of the rail it stops
float Unknown0069B658 = Unknown00662C64;                 // the room that it wants beside it
float Unknown00699868 = Unknown00662C68;
float Unknown0069B69C = Unknown00662C6C;                 // the limit of the speed
float Unknown0069B660 = Unknown00662C4C;                 // how the speed changes in a second: faster
float Unknown00699888 = Unknown00662C50;                 // slower
float Unknown0069B664 = Unknown00662C54;
float Unknown0069B65C = Unknown00662C50 * 3.0f;          // for a vehicle that lets another one go first
float Unknown0069985C = Unknown00662C54;
float Unknown0069B748 = Unknown0069B698;                 // how many seconds it looks ahead

fxParticles *Smoke;                                      // 0x00699850
fxParticles *BlackSmoke;                                 // 0x00699854
swPtxSystem *TireSmoke;                                  // 0x00699858
phSegment GroundSegment;                                 // 0x0069986C
phImpact VehicleImpact;                                  // 0x00699938
phIntersection GroundHit;                                // 0x0069B62C
extern Vector2 SteerDirections[512];                     // 0x0069B7A8, x and z
extern phCollider *BreakColliders[];                     // 0x006C9060, those that an instance breaks into, for the level

// How a constant acceleration, distance and time go together.
inline float GetBrakeDistance(float speed, float rate)
{
	float product = speed * speed * -0.5f;
	return product / rate;
}
inline float GetBrakeRate(float speed, float distance) { return speed / distance * speed * -0.5f; }
inline float GetBrakeSpeed(float distance, float rate) { return sqrtf(fabsf(rate * distance * 2.0f)); }

// 0x004EB260
const Matrix34 *aiAmbientVehicleType::GetLights0() const
{
	return HasLights & 1 ? LightMatrices[0] : 0;
}

// 0x004EB280
const Matrix34 *aiAmbientVehicleType::GetLights1() const
{
	return HasLights & 2 ? LightMatrices[1] : 0;
}

// 0x004EB2A0
const Matrix34 *aiAmbientVehicleType::GetLights2() const
{
	return HasLights & 4 ? LightMatrices[2] : 0;
}

// 0x004EB2C0
const Matrix34 *aiAmbientVehicleType::GetLights3() const
{
	return HasLights & 8 ? LightMatrices[3] : 0;
}

// 0x004EB2E0
void aiAmbientVehicle::SetTrailerMatrix(const Matrix34 &matrix)
{
	Trailer->Inst.SetMatrix(matrix);
}

// 0x004EB490
void aiAmbientVehicle::ClearMerge()
{
	Merge = 0;
	MergeRail = aiMergeNode::NoRail;
}

// 0x004EB4B0
float aiAmbientVehicle::GetSpeedCoeff()
{
	return List == aiAmbientVehicleType::LIST_RACE ? 1.0f : Type->SpeedCoeff;
}

// 0x004EB4D0
aiRailNode *aiAmbientVehicle::GetEndNode()
{
	return Rail ? RAILNETWORK->GetNode(Rail->EndNode) : 0;
}

// 0x004EB4F0
void aiAmbientVehicle::UpdateDistance()
{
	int distance = TRAFFIC->GetPlayerDistanceClass(Matrix.d);
	Unknown07A = Distance > distance;
	Distance = (unsigned char)distance;
}

// 0x004EB520
void aiAmbientVehicle::UpdateObstacleMatrix()
{
	ObstacleMatrix.Set(Matrix);
	ObstacleMatrix.d.AddScaled(ObstacleMatrix.c, Type->BoundOffset.z);
}

// 0x004EB5E0
float aiAmbientVehicle::GetWheelWeight(bool trailer)
{
	if (!trailer) {
		if (!Trailer) {
			float weight = Type->Weight;
			return weight / Type->NumWheels;
		}
		const phArchetypePhys &archetype = Trailer->TractorArchetype;
		int numWheels = (Type->NumWheels - 2) / 2 + 2;
		return archetype.GetGravityScale() * archetype.GetMass() * 9.8f / numWheels;
	}
	const phArchetypePhys &archetype = Trailer->Archetype;
	int numWheels = Type->NumWheels - (Type->NumWheels - 2) / 2 - 2;
	return archetype.GetGravityScale() * archetype.GetMass() * 9.8f / numWheels;
}


// 0x004EB6B0
bool aiAmbientVehicle::ChooseNextRail()
{
	unsigned short count = 0;
	NextRail = 0;
	aiRail *rails = RAILNETWORK->GetRails(Rail->EndNode, count);
	if (count > 0) {
		if (count == 1) {
			if (!(rails->Flags & (aiRail::FLAG_4 | aiRail::FLAG_SIDEWALK)))
				NextRail = rails;
		} else {
			float mostRoom = -FLT_MAX;
			for (int i = 0; i < count; i++) {
				aiRail *rail = &rails[i];
				if (!(rail->Flags & (aiRail::FLAG_4 | aiRail::FLAG_SIDEWALK))) {
					float room = RAILNETWORK->GetRoad(rail->Road)->GetCapacity(rail);
					room -= rail->Occupied.Get();
					if (room > mostRoom) {
						mostRoom = room;
						NextRail = rail;
					}
				}
			}
			if (!NextRail) {
				if (count > 1)
					irand();
				NextRail = rails;
			}
		}
	}
	if (NextRail && Damage == DAMAGE_STOP)
		Damage = 0;
	return NextRail != 0;
}


// 0x004EB7D0
void aiAmbientVehicle::SetCurve()
{
	const aiRailNode *start = RAILNETWORK->GetNode(Rail->StartNode);
	const aiRailNode *end = RAILNETWORK->GetNode(Rail->EndNode);
	CurveLength = Rail->Length * 0.1f;
	CurveStart = start->Position;
	CurveDirection = start->Direction;
	CurveDirection.Scale(CurveLength);

	Vector3 startDirection;
	Vector3 endDirection;
	startDirection.Scale(start->Direction, CurveLength);
	endDirection.Scale(end->Direction, CurveLength);
	CurveCubic.x = ((2.0f * start->Position.x - 2.0f * end->Position.x) + endDirection.x) + startDirection.x;
	CurveCubic.y = ((2.0f * start->Position.y - 2.0f * end->Position.y) + endDirection.y) + startDirection.y;
	CurveCubic.z = ((2.0f * start->Position.z - 2.0f * end->Position.z) + endDirection.z) + startDirection.z;
	CurveQuadratic.x = 3.0f * end->Position.x - 3.0f * start->Position.x - 2.0f * startDirection.x - endDirection.x;
	CurveQuadratic.y = 3.0f * end->Position.y - 3.0f * start->Position.y - 2.0f * startDirection.y - endDirection.y;
	CurveQuadratic.z = 3.0f * end->Position.z - 3.0f * start->Position.z - 2.0f * startDirection.z - endDirection.z;
}

// 0x004EB960
bool aiAmbientVehicle::IsInTheWay(const Vector3 &direction, float width, aiObstacle *obstacle, float &distance2)
{
	if (obstacle->Virtual14() == 3)
		return false;
	Vector3 to;
	to.Set(obstacle->GetObstacleMatrix().d);
	to.Subtract(GetObstacleMatrix().d);
	if (fabsf(to.y) < 5.0f) {
		float along = to.FlatDot(direction);
		if (along > 0.0f) {
			float along2 = along * along;
			if (along2 < distance2) {
				float cosine = direction.FlatDot(obstacle->GetObstacleMatrix().c);
				const Vector3 &back = obstacle->GetObstacleMatrix().c;
				float sine = back.x * direction.z - back.z * direction.x;
				Vector2 size;
				obstacle->GetSize(size);
				if (fabsf(to.CrossY(direction)) < fabsf(cosine) * size.x + fabsf(sine) * size.y + width) {
					distance2 = along2;
					return true;
				}
			}
		}
	}
	return false;
}

// 0x004EBAC0
bool aiAmbientVehicle::FindObstacle(const Vector3 &direction, float width, aiObstacle **lists, float &distance2, float maxDist2)
{
	distance2 = maxDist2;
	if (Obstacle && Obstacle->Virtual14() != 4 && IsInTheWay(direction, width, Obstacle, distance2))
		return true;
	Obstacle = 0;
	for (int i = 0; i < 9; i++) {
		for (aiObstacle *obstacle = lists[i]; obstacle; obstacle = obstacle->Next) {
			if (obstacle != this && IsInTheWay(direction, width, obstacle, distance2))
				Obstacle = obstacle;
		}
	}
	return Obstacle != 0;
}

// 0x004EBB60
void aiAmbientVehicle::UpdatePathSpeed(bool &braking, float seconds)
{
	if (!Unknown078) {
		Speed = 0.0f;
		braking = true;
		return;
	}
	mcControlledPath &path = RaceVehicle->Path;
	if (!IsBlocked && !path.IsAtEnd() && !braking) {
		float speed = RaceVehicle->Path.GetSpeed() * GetSpeedCoeff();
		if (speed - 0.44704f > Speed) {
			Speed += Unknown0069B660 * seconds;
			if (Speed > Unknown0069B69C)
				Speed = Unknown0069B69C;
		} else if (speed < Speed) {
			Speed += Unknown00699888 * seconds;
		}
	}
}

// 0x004EBC40
void aiAmbientVehicle::UpdateRailSpeed(bool &braking, float seconds)
{
	const aiRailNode *node = RAILNETWORK->GetNode(Rail->EndNode);
	bool isIntersection = RAILNETWORK->GetRoad(Rail->Road)->Type == aiRoad::TYPE_INTERSECTION;
	if (!IsBlocked) {
		if (!isIntersection && node->Flags & aiRailNode::FLAG_WAIT) {
			float distance = node->Position.FlatDist(Matrix.d) - Type->FrontLength - Unknown00699864;
			if (distance > 0.0f && distance < Unknown00662C58) {
				float speed = Speed;
				float acceleration = speed / distance * speed * -0.5f;
				if (acceleration >= Unknown0069B664) {
					braking = true;
					Speed += acceleration * seconds;
					if (Speed < Unknown00699868)
						Speed = 0.0f;
				}
			}
		}
		if (!braking) {
			const short &limit = RailPart > 0.5f ? NextRail->SpeedLimit : Rail->SpeedLimit;
			float speed = GetSpeedCoeff() * (limit * 0.1f);
			if (!isIntersection && node->Flags & aiRailNode::FLAG_WAIT)
				speed *= 0.5f;
			if (speed - 0.44704f > Speed) {
				Speed += Unknown0069B660 * seconds;
				if (Speed > Unknown0069B69C)
					Speed = Unknown0069B69C;
			} else if (speed < Speed) {
				Speed += Unknown00699888 * seconds;
			}
		}
	}
}

// 0x004EBE00
void aiAmbientVehicle::FlattenDirection()
{
	Direction.Cross(Matrix.b);
	Direction.Cross(Matrix.b);
	Direction.Normalize();
	Direction.Negate();
}

// 0x004EBE90
void aiAmbientVehicle::UpdateLights(bool braking)
{
	bool left = false;
	bool right = false;
	if (Rail->Flags & aiRail::FLAG_TURN_LEFT)
		left = true;
	else if (Rail->Flags & aiRail::FLAG_TURN_RIGHT)
		right = true;
	else if (RailPart > 0.7f && NextRail && NextRail->Flags & aiRail::FLAG_TURN_LEFT)
		left = true;
	else if (RailPart > 0.7f && NextRail && NextRail->Flags & aiRail::FLAG_TURN_RIGHT)
		right = true;

	if (braking) {
		if (BrakeFrames < 8)
			BrakeFrames++;
	} else {
		BrakeFrames = 0;
	}
	if (BrakeFrames == 8)
		Lights |= LIGHT_BRAKE;
	else
		Lights &= ~LIGHT_BRAKE;
	if (left)
		Lights |= LIGHT_LEFT;
	else
		Lights &= ~LIGHT_LEFT;
	if (right)
		Lights |= LIGHT_RIGHT;
	else
		Lights &= ~LIGHT_RIGHT;
	if ((left || right) && aiAmbientTraffic::FadeIn(LightAlpha))
		Lights ^= LIGHT_BLINK;
}

// 0x004EBF80
void aiAmbientVehicle::BlinkHazardLights()
{
	if (Distance < 3) {
		Lights |= LIGHT_LEFT | LIGHT_RIGHT;
		if (aiAmbientTraffic::FadeIn(LightAlpha))
			Lights ^= LIGHT_BLINK;
	}
}

// 0x004EBFC0
bool aiAmbientVehicle::FindNextRail()
{
	if (!Rail)
		return false;
	return ChooseNextRail() ? true : false;
}

// 0x004EBFE0
void aiAmbientVehicle::UpdateWaiting()
{
	if (Speed >= 0.1f)
		WaitTime = 0.0f;
}

// 0x004EC000
void aiAmbientVehicle::BendBound()
{
	if (Archetype->GetBound()->GetType() == phBound::COMPOSITE && Trailer) {
		phBoundComposite *bound = (phBoundComposite *)Archetype->GetBound();
		const Matrix34 &trailer = Trailer->Inst.Matrix;
		Matrix34 inverse;
		Matrix34 matrix;
		inverse.FastInverse(Matrix);
		matrix.Dot(trailer, inverse);
		for (int i = 1; i < bound->GetNumBounds(); i++)
			bound->FirstMatrices[i].Set(matrix);
	}
}

// 0x004EC0D0
void aiAmbientVehicle::StraightenBound()
{
	phBoundComposite *bound = (phBoundComposite *)Archetype->GetBound();
	if (bound->GetType() == phBound::COMPOSITE && Trailer) {
		bound->SetOffset(Type->BoundOffset);
		for (int i = 1; i < bound->GetNumBounds(); i++)
			bound->FirstMatrices[i].Set(M34_IDENTITY);
	}
}

// 0x004EC1A0
void aiAmbientVehicle::UpdateSmoke(float seconds)
{
	if (Damage >= DAMAGE_SMOKE && Distance < 2) {
		int timer = SmokeTimer - (int)(seconds * 1000.0f);
		if (timer < 0) {
			static Vector3 position;
			static Vector3 velocity;
			float length = Type->FrontLength;
			Vector3 offset(0.0f, Type->Height * 0.3f, 0.1f - length);
			TransformInOrder<231, 123, 123>(position, offset, Matrix);
			if (Collider) {
				velocity = Collider->OwnInertialCS.Velocity;
			} else {
				if (NextRail)
					Damage--;
				velocity = Matrix.c;
				velocity.Scale(-Speed);
			}
			if (Damage >= DAMAGE_BLACK_SMOKE) {
				BlackSmokeRule.Position = position;
				BlackSmokeRule.Velocity = velocity;
				BlackSmoke->Blast(1, &BlackSmokeRule);
			} else {
				SmokeRule.Position = position;
				SmokeRule.Velocity = velocity;
				Smoke->Blast(1, &SmokeRule);
			}
			SmokeTimer = 200;
		} else {
			SmokeTimer = (unsigned char)timer;
		}
	}
}

// 0x004EC390
void aiAmbientVehicle::SetDamage(int damage, const Vector3 &position)
{
	switch (damage) {
	case DAMAGE_STOP:
	case DAMAGE_SMOKE:
	case DAMAGE_BLACK_SMOKE:
		if (Damage < damage)
			Damage = (unsigned char)damage;
		break;
	}
}

// 0x004EC3C0
void aiAmbientVehicle::SetBrakeLight(bool on)
{
	if (on)
		Lights |= LIGHT_BRAKE;
	else
		Lights &= ~LIGHT_BRAKE;
}

// 0x004EC3F0
void aiAmbientVehicle::SetSpeed(float speed)
{
	Speed = speed;
}

// 0x004EC400
void aiAmbientVehicle::ForgetGround()
{
	GroundPolygon = 0;
	GroundVertices = 0;
}

// 0x004EC410
void aiAmbientVehicle::FUN_004ec410()
{
	Unknown00699860 = Unknown00646D28;
}

// 0x004EC420
void aiAmbientVehicle::PutBack(phLevel *level)
{
	if (Collider) {
		if (!Trailer) {
			Collider->Detach();
		} else {
			Collider->DetachTractor();
			if (Trailer->Collider) {
				Trailer->Collider->DetachTrailer();
				Trailer->Collider = 0;
			}
			Trailer->Joint.Reset();
		}
		Collider = 0;
	}
	Speed = 0.0f;
	StraightenBound();
	LevelIndex = StartLevelIndex;
}

// 0x004EC4A0
void aiAmbientVehicle::GetLocalVelocity(const Vector3 &position, Vector3 &velocity) const
{
	if (!Collider)
		velocity.Scale(Direction, Speed);
	else if (Collider->InertialCS)
		Collider->InertialCS->GetLocalVelocity(position, velocity, 0);
	else
		velocity.Zero();
}

// 0x004EC500
void aiAmbientVehicle::SetReturnCurve(const Vector3 &from, const Vector3 &fromDirection, const Vector3 &to, const Vector3 &toDirection)
{
	CurveStart = from;
	CurveStart.x -= OffsetX;
	CurveStart.z -= OffsetZ;
	CurveLength = CurveStart.Dist(to);
	CurveDirection = fromDirection;
	Vector3 endDirection = toDirection;
	if (fromDirection.Dot(toDirection) < -0.7071f) {
		CurveDirection = toDirection;
		CurveDirection.RotateY(PI * 0.75f);
		CurveDirection.Scale(CurveLength * 0.707f);
		Displayf(" Normal was to sharp, so adjusted the recovery path");
	} else {
		CurveDirection.Scale(CurveLength * 0.5f);
	}
	endDirection.Scale(CurveLength);
	CurveCubic.x = 2.0f * CurveStart.x - 2.0f * to.x + CurveDirection.x + endDirection.x;
	CurveCubic.y = 2.0f * CurveStart.y - 2.0f * to.y + endDirection.y;
	CurveCubic.z = CurveDirection.z + (2.0f * CurveStart.z - 2.0f * to.z) + endDirection.z;
	CurveQuadratic.x = 3.0f * to.x - 3.0f * CurveStart.x - 2.0f * CurveDirection.x - endDirection.x;
	CurveQuadratic.y = 3.0f * to.y - 3.0f * CurveStart.y - endDirection.y;
	CurveQuadratic.z = 3.0f * to.z - 3.0f * CurveStart.z - 2.0f * CurveDirection.z - endDirection.z;
}

// 0x004EC720
void aiAmbientVehicle::Stop()
{
	Speed = 0.0f;
	Damage = DAMAGE_STOP;
}

// 0x004EC740
void aiAmbientVehicle::Wreck()
{
	Speed = 0.0f;
	Damage = DAMAGE_WRECK;
}

// 0x004EC760
void aiAmbientVehicle::GetCurvePosition(float part, Vector3 &position) const
{
	position.x = ((part * CurveCubic.x + CurveQuadratic.x) * part + CurveDirection.x) * part + CurveStart.x + OffsetX;
	position.y = (part * CurveCubic.y + CurveQuadratic.y) * part * part + CurveStart.y;
	position.z = ((part * CurveCubic.z + CurveQuadratic.z) * part + CurveDirection.z) * part + CurveStart.z + OffsetZ;
}

// 0x004EC7F0
void aiAmbientVehicle::GetFlatCurvePosition(float part, Vector3 &position) const
{
	position.x = ((part * CurveCubic.x + CurveQuadratic.x) * part + CurveDirection.x) * part + CurveStart.x + OffsetX;
	position.z = ((part * CurveCubic.z + CurveQuadratic.z) * part + CurveDirection.z) * part + CurveStart.z + OffsetZ;
}

// 0x004EC850
float aiAmbientVehicle::GetRailHeight(float part) const
{
	float start = CurveStart.y;
	return (RAILNETWORK->GetNode(Rail->EndNode)->Position.y - start) * part + start;
}

// 0x004EC880
void aiAmbientVehicle::GetRailDirection(Vector3 &direction) const
{
	const aiRailNode *node = RAILNETWORK->GetNode(Rail->EndNode);
	direction = node->Position;
	direction.Subtract(CurveStart);
	direction.Normalize();
}

// 0x004EC8E0
void aiAmbientVehicle::GetCurve(float part, Vector3 &position, Vector3 &direction) const
{
	position.x = ((part * CurveCubic.x + CurveQuadratic.x) * part + CurveDirection.x) * part + CurveStart.x + OffsetX;
	position.y = (part * CurveCubic.y + CurveQuadratic.y) * part * part + CurveStart.y;
	position.z = ((part * CurveCubic.z + CurveQuadratic.z) * part + CurveDirection.z) * part + CurveStart.z + OffsetZ;
	direction.x = (part * CurveCubic.x + CurveQuadratic.x * (2.0f / 3.0f)) * part * 3.0f + CurveDirection.x;
	direction.y = 0.0f;
	direction.z = (part * CurveCubic.z + CurveQuadratic.z * (2.0f / 3.0f)) * part * 3.0f + CurveDirection.z;
}

// 0x004EC9D0
void aiAmbientVehicle::GetFlatCurve(float part, Vector3 &position, Vector3 &direction) const
{
	position.x = ((part * CurveCubic.x + CurveQuadratic.x) * part + CurveDirection.x) * part + CurveStart.x + OffsetX;
	position.z = ((part * CurveCubic.z + CurveQuadratic.z) * part + CurveDirection.z) * part + CurveStart.z + OffsetZ;
	direction.x = (part * CurveCubic.x + CurveQuadratic.x * (2.0f / 3.0f)) * part * 3.0f + CurveDirection.x;
	direction.z = (part * CurveCubic.z + CurveQuadratic.z * (2.0f / 3.0f)) * part * 3.0f + CurveDirection.z;
}

// 0x004ECA90
const Vector3 &aiAmbientVehicle::GetDrivingVelocity()
{
	static Vector3 velocity;
	velocity = Direction;
	velocity.Scale(Speed);
	return velocity;
}

// 0x004ECB00
const Vector3 &aiAmbientVehicle::GetVelocity()
{
	if (Collider)
		return Collider->InertialCS->Velocity;
	static Vector3 velocity;
	velocity = Direction;
	velocity.Scale(Speed);
	return velocity;
}


extern float SignalSize;                                 // 0x00662C74, our name, as the next five

extern Vector4 HeadRoadColor;                            // 0x00662C88, the light on the road

extern Vector4 TailRoadColor;                            // 0x00662C98

extern Vector4 BrakeRoadColor;                           // 0x00662CA8

extern Vector4 SignalColor;                              // 0x00662CB8

extern bool DrawMirrored;                                // 0x00662CD4, on a wet road, a guess

static Matrix34 World;                                   // 0x0069B5FC

static Matrix34 WheelTilt;                               // 0x0069B668

// 0x004ECB80
void aiAmbientVehicle::Draw(int pass)
{
	const Vector3 &center = GetCenter();
	Vector4 sphere(center.x, center.y, center.z, GetRadius());
	if (pass != 0x40) {
		if (pass == 0x20) {
			DrawLod = (unsigned char)TRAFFIC->GetDistanceClass(center);
			float distance;
			gfxCullStatus status = gfxPipeline::m_Viewport->TestSphere(sphere, distance);
			if (distance > Unknown00699860 || status == gfxCulled)
				DrawLod += 3;
		}
		if (DrawLod >= 3)
			return;
	} else if (DrawLod > 3) {
		return;
	}
	mcOccluderSystem *occluders = OCCLUDERS;
	if (occluders->IsHidden(center, GetRadius())) {
		DrawLod += 3;
		return;
	}

	int i;
	switch (pass) {
	case 0x40:
		if (Lights & LIGHT_BLINK) {
			if (Lights & LIGHT_LEFT)
				GLOWS->AddLights(Type->Unknown4A8[1], Matrix, 2, Type->GetLights2(), SignalSize, SignalColor, true, true, true);
			if (Lights & LIGHT_RIGHT)
				GLOWS->AddLights(Type->Unknown4A8[1], Matrix, 2, Type->GetLights3(), SignalSize, SignalColor, true, true, true);
		}
		if (Type->GetLights1()) {
			const Matrix34 &matrix = Trailer ? Trailer->Inst.Matrix : Matrix;
			if (Lights & LIGHT_BRAKE)
				GLOWS->AddBrakeLights(matrix, Type->GetLights1(), 2);
			else
				GLOWS->AddTailLights(matrix, Type->GetLights1(), 2);
		}
		if (Type->GetLights0())
			GLOWS->AddHeadlights(Matrix, Type->GetLights0(), 2);
		for (i = 0; i < Type->NumSirens; i++) {
			Matrix34 siren, world;
			siren = Type->SirenMatrices[i];
			siren.RotateY(datTimeManager::GetElapsedTime() * 15.0f);
			world.Dot(siren, Matrix);
			GLOWS->AddGlow(world, Type->SirenColors[i], 1.0f, true, glowInstance::STAR | glowInstance::SOFT_GLOW, 0.0f, 0.0f, 0.0f);
		}
		break;

	case 0x20: {
		gfxRenderState::SetFog(true);
		if (SteerAngle != 0 && !Collider && DrawLod == 0) {
			// It leans to the outside of a curve.
			int angle = (int)(Clamp(SteerDirections[SteerAngle].x * Speed, -3.0f, 3.0f) * 5.0f) & 511;
			const Vector2 &lean = SteerDirections[angle];
			float up = 1.0f - (1.0f - lean.y) * 0.4f;
			float side = lean.x * 0.4f;
			WheelTilt.a.Set(up, -side, 0.0f);
			WheelTilt.b.Set(side, up, 0.0f);
			WheelTilt.c.Set(0.0f, 0.0f, 1.0f);
			WheelTilt.d.Set(0.0f, 0.0f, 0.0f);
			World.Dot(WheelTilt, Matrix);
		} else {
			World = Matrix;
		}
		gfxRenderState::SetWorld(World);
		Matrix34 body;
		body = World;
		mcLight::TurnOffAll();
		LEVEL->GetVehicleLight(Matrix.d);
		if (Type->Models[DrawLod]) {
			Type->SetTexture(TextureIndex);
			Type->Models[DrawLod]->Draw(Type->Models[DrawLod]->Shaders, 0);
		}
		if (Trailer && Type->TrailerModels[DrawLod]) {
			gfxRenderState::SetWorld(Trailer->Inst.Matrix);
			Type->TrailerModels[DrawLod]->Draw(Type->TrailerModels[DrawLod]->Shaders, 0);
		}

		if (DrawLod <= 1) {
			const Vector2 *frontTurn = 0;
			if (Collider)
				frontTurn = &SteerDirections[RearWheelTurn];
			const Vector2 *turn = &SteerDirections[FrontWheelTurn];
			const Vector2 *steer = &SteerDirections[SteerAngle];
			for (i = 0; i < Type->NumWheels; i++) {
				gfxModel *model = Type->WheelModels[DrawLod][i];
				if (!model)
					continue;
				if (Collider && Collider->Wheels[i].IsUnused && Trailer && Trailer->Collider && Trailer->Collider->Wheels[i].IsUnused)
					continue;
				World.a.Zero();
				World.a.x = i & 1 ? -1.0f : 1.0f;
				World.d = Type->WheelPositions[i];
				if (DrawLod == 0) {
					const Vector2 *wheel = i < 2 && frontTurn ? frontTurn : turn;
					World.b.Set(0.0f, wheel->y, -wheel->x);
					World.c.Set(0.0f, wheel->x, wheel->y);
					if (i < 2) {
						WheelTilt.a.Set(steer->y, 0.0f, -steer->x);
						WheelTilt.b.Set(0.0f, 1.0f, 0.0f);
						WheelTilt.c.Set(steer->x, 0.0f, steer->y);
						World.Dot3x3(WheelTilt);
					}
				} else {
					World.b.Set(0.0f, 1.0f, 0.0f);
					World.c.Set(0.0f, 0.0f, 1.0f);
				}
				if (Trailer && i >= Type->GetNumTractorWheels()) {
					if (Trailer->Collider)
						World.d.y += i > Type->NumWheels - 2 ? Trailer->Collider->Wheels[i - 2].Compression : Trailer->Collider->Wheels[i].Compression;
					World.Dot(Trailer->Inst.Matrix);
				} else {
					if (Collider)
						World.d.y += Collider->GetCompression(i);
					World.Dot(Matrix);
				}
				gfxRenderState::SetWorld(World);
				model->Draw(model->Shaders, 0);
			}
		}

		float y, w, z;
		gfxCubeMap::GetConstants(y, w, z);
		gfxCubeMap::SetConstants(0.0f, 0.0f, 0.0f);
		mcLight::TurnOffAll();
		if (Lights & LIGHT_BRAKE) {
			gfxRenderState::SetAmbient(0xffffffff);
		} else {
			Vector4 ambient;
			ambient.Lerp(0.5f, LEVEL->Conditions.AmbientLight, Vector4(1.0f, 1.0f, 1.0f, 1.0f));
			gfxRenderState::SetAmbient(PackColor(ambient.x, ambient.y, ambient.z, 1.0f));
		}
		gfxRenderState::SetWorld(body);
		for (i = 0; i < 4; i++) {
			if (i == 3)
				gfxRenderState::SetAmbient(0xffffffff);
			if (Type->Unknown5E4[i])
				Type->Unknown5E4[i]->Draw(Type->Unknown5E4[i]->Shaders, 0);
		}
		gfxCubeMap::SetConstants(y, w, z);
		break;
	}

	case 1: {
		float ground = 100000.0f;
		for (i = 0; i < Type->NumWheels; i++) {
			if (Collider && fabsf(Collider->Wheels[i].Compression - Type->GetSuspensionTravel()) < 0.5f)
				continue;
			Vector3 position;
			position = Type->WheelPositions[i];
			position.y = 0.0f;
			TransformInOrder<231, 132, 132>(position, position, Matrix);
			if (position.y < ground)
				ground = position.y;
		}
		if (DrawLod == 0 && DrawMirrored) {
			gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
			gfxRenderState::SetZTestEnable(true);
			gfxRenderState::SetZWriteEnable(true);
			gfxCullMode cull = gfxRenderState::GetCull();
			gfxRenderState::SetCull(gfxCullNone);
			Matrix34 mirrored;
			mirrored = Matrix;
			mirrored.b.Scale(-1.0f);
			mirrored.d = Matrix.d;
			mirrored.d.y = ground - (Matrix.d.y - ground);
			if (mirrored.d.y < gfxRenderState::GetCamera().d.y) {
				gfxRenderState::SetWorld(M34_IDENTITY);
				Type->SetTexture(TextureIndex);
				Type->Models[2]->Draw(mirrored);
				if (Type->TrailerModels[2])
					Type->TrailerModels[2]->Draw(mirrored);
			}
			gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
			gfxRenderState::SetZWriteEnable(false);
			gfxRenderState::SetCull(cull);
		}
		if (Lights & LIGHT_BLINK) {
			if (Lights & LIGHT_LEFT)
				GLOWS->AddRoadLights(Type->Unknown4A8[0], Matrix, 2, Type->GetLights2(), 1.0f, 10.0f, ground, SignalColor, true);
			if (Lights & LIGHT_RIGHT)
				GLOWS->AddRoadLights(Type->Unknown4A8[0], Matrix, 2, Type->GetLights3(), 1.0f, 10.0f, ground, SignalColor, true);
		}
		if (Type->GetLights1()) {
			const Matrix34 &matrix = Trailer ? Trailer->Inst.Matrix : Matrix;
			if (Lights & LIGHT_BRAKE)
				GLOWS->AddRoadLights(Type->Unknown4A8[0], matrix, 2, Type->GetLights1(), 1.0f, 10.0f, ground, BrakeRoadColor, true);
			else
				GLOWS->AddRoadLights(Type->Unknown4A8[0], matrix, 2, Type->GetLights1(), 1.0f, 10.0f, ground, TailRoadColor, true);
		}
		if (Type->GetLights0())
			GLOWS->AddRoadLights(Type->Unknown4A8[0], Matrix, 2, Type->GetLights0(), 1.0f, 10.0f, ground, HeadRoadColor, true);
		break;
	}
	}
}

// 0x004ED790
void aiAmbientVehicle::ForgetPlayer(aiObstacle *player)
{
	if (player == Obstacle)
		Obstacle = 0;
}

// 0x004ED7B0
void aiAmbientVehicle::CreateEffects()
{
	SmokeRule.Gravity = 4.0f;
	SmokeRule.Life = 2.0f;
	SmokeRule.Drag = 1.0f;
	SmokeRule.Radius = 0.02f;
	SmokeRule.DRadius = 0.015f;
	SmokeRule.Mass = 1.0f;
	SmokeRule.DAlpha = -1;
	SmokeRule.Color[0] = 0xe0;
	SmokeRule.Color[1] = 0xe0;
	SmokeRule.Color[2] = 0xff;
	SmokeRule.Color[3] = 0x40;
	SmokeRule.PositionVar = Vector3(0.2f, 0.2f, 0.2f);
	SmokeRule.VelocityVar = Vector3(0.9f, 0.9f, 0.9f);
	SmokeRule.DRotationVar = 1;

	BlackSmokeRule.Gravity = 2.0f;
	BlackSmokeRule.Life = 3.0f;
	BlackSmokeRule.Drag = 1.0f;
	BlackSmokeRule.Radius = 0.02f;
	BlackSmokeRule.DRadius = 0.02f;
	BlackSmokeRule.Mass = 1.0f;
	BlackSmokeRule.Color[0] = 0;
	BlackSmokeRule.Color[1] = 0;
	BlackSmokeRule.Color[2] = 10;
	BlackSmokeRule.Color[3] = 0x70;
	BlackSmokeRule.DAlpha = -1;
	BlackSmokeRule.PositionVar = Vector3(0.2f, 0.2f, 0.2f);
	BlackSmokeRule.VelocityVar = Vector3(0.9f, 0.9f, 0.9f);
	BlackSmokeRule.DRotationVar = 2;

	Smoke = NEW fxParticles;
	Smoke->Init(0x80, 1, 1, 4, 0);
	Smoke->Unknown70 = 0.0f;
	Smoke->SetTexture(gfxGetTexture("fx_smoke_particle", true, false), false);
	BlackSmoke = NEW fxParticles;
	BlackSmoke->Init(0xa0, 1, 1, 4, 0);
	BlackSmoke->Unknown70 = 0.0f;
	BlackSmoke->SetTexture(gfxGetTexture("fx_smoke_particle", true, false), false);

	TireSmoke = SWPTX->Add("tune/vehicle/ambientTireSmoke", 256);
	swPtxBirthRule *rule = TireSmoke->Rule;
	rule->SetTexture(gfxGetTexture("fx_smoke_particle", true, false), 1, 1);
	TireSmoke->Rule->parFileIO::Load();
	// it fades in before it goes to the last color
	for (int i = 0; i < swPtxBirthRule::KeyCount; i++) {
		float t = i * (1.0f / 127.0f);
		if (t < 0.1f) {
			rule = TireSmoke->Rule;
			Vector4 start(rule->GetColorBirth().x, rule->GetColorBirth().y, rule->GetColorBirth().z, 0.0f);
			Vector4 color;
			color.Lerp(t * 10.0f, start, rule->GetColorBirth());
			rule->Keys[i].Color = PackColor(color);
		} else {
			rule = TireSmoke->Rule;
			Vector4 color;
			color.Lerp((t - 0.1f) * (1.0f / 0.9f), rule->GetColorBirth(), rule->GetColorDeath());
			rule->Keys[i].Color = PackColor(color);
		}
	}
}

// 0x004EEA30
void aiAmbientVehicle::ResetEffects()
{
	if (BlackSmoke)
		BlackSmoke->Reset();
	if (Smoke)
		Smoke->Reset();
}

// 0x004EEA50
void aiAmbientVehicle::DestroyEffects()
{
	if (BlackSmoke) {
		delete BlackSmoke;
		BlackSmoke = 0;
	}
	if (Smoke) {
		delete Smoke;
		Smoke = 0;
	}
	gfxReleaseTexture(TireSmoke->Rule->Texture);
	TireSmoke->Rule->Release();
	SWPTX->Remove(TireSmoke);
}

// 0x004EEAC0
void aiAmbientVehicle::GetWheelDirection(Vector3 &direction) const
{
	const Vector2 &steer = SteerDirections[SteerAngle];
	direction.Set(steer.x, 0.0f, steer.y);
}

// 0x004EEAF0
int aiAmbientVehicle::GetIndex()
{
	return TRAFFIC->GetVehicleIndex(this);
}

// 0x004EEB00
void aiAmbientVehicle::Reset()
{
	List = aiAmbientVehicleType::LIST_TRAFFIC;
	RailPart = 0.0f;
	LaneChangePart = 0.0f;
	Rail = 0;
	NextRail = 0;
	InvRailLength = 1.0f;
	Position.Set(0.0f, 0.0f, 0.0f);
	Direction.Set(0.0f, 0.0f, 1.0f);
	Speed = 0.0f;
	WaitTime = 0.0f;
	Side = 0;
	FrontWheelTurn = RearWheelTurn = SteerAngle = 0;
	Lights = LightAlpha = BrakeFrames = SmokeTimer = 0;
	Damage = 0;
	LaneChange = 0;
	CurveLength = 1.0f;
	CurveStart.Set(0.0f, 0.0f, 0.0f);
	CurveDirection.Set(1.0f, 0.0f, 0.0f);
	CurveCubic.Set(0.0f, 0.0f, 0.0f);
	CurveQuadratic.Set(0.0f, 0.0f, 0.0f);
	Matrix.Set(M34_IDENTITY);
	LastMatrix.Set(Matrix);
	ObstacleMatrix.Set(LastMatrix);
	Collider = 0;
	DrawLod = 0;
	Distance = 0;
	Unknown07A = true;
	TextureIndex = 0;
	LaneChange = 0;
	Unknown078 = false;
	Unknown079 = false;
	GroundPolygon = 0;
	GroundVertices = 0;
	Obstacle = 0;
	ClearMerge();
}

// 0x004EED90
void aiAmbientVehicle::LeaveRail(aiRail *rail, aiAmbientVehicleType *type)
{
	float length = type->HalfSize.y * 2.0f;
	rail->Occupied.Add(-length);
	if (rail->Occupied.Get() < 0.0f)
		rail->Occupied.Set(0.0f);
	RAILNETWORK->GetRoad(rail->Road)->Leave(length);
	if (Merge) {
		TRAFFIC->MergeMgr->Leave(this);
		ClearMerge();
	}
}

// 0x004EEE30
void aiAmbientVehicle::EnterRail(aiRail *rail, aiAmbientVehicleType *type)
{
	ForgetGround();
	float length = type->HalfSize.y * 2.0f;
	rail->Occupied.Add(length);
	RAILNETWORK->GetRoad(rail->Road)->Enter(length);
	aiMergeMgr *merges = TRAFFIC->MergeMgr;
	Merge = merges->Enter(this, MergeRail);
}


// 0x004EEEA0
void aiAmbientVehicle::PlaceMatrix()
{
	Matrix.b.Set(0.0f, 1.0f, 0.0f);
	Matrix.c = Direction;
	Matrix.c.Scale(-1.0f);
	Matrix.a.Cross(Direction, Matrix.b);
	Matrix.a.Normalize();
	Matrix.b.Cross(Matrix.c, Matrix.a);
	Matrix.d.AddScaled(Position, Direction, -Type->AxleOffset);
	UpdateObstacleMatrix();
	if (Trailer)
		SetTrailerMatrix(Matrix);
	LastMatrix.Set(Matrix);
}

// 0x004EF020
void aiAmbientVehicle::GetPointAhead(Vector3 &point)
{
	float distance = Max(Unknown0069B748 * Speed, 5.0f);
	if (List == aiAmbientVehicleType::LIST_RACE && RaceVehicle) {
		const mcControlledPath *path = &RaceVehicle->Path;
		if (path && !path->IsAtEnd()) {
			point.Subtract(path->GetTarget(), Position);
			float length = point.Length();
			if (length > 0.0f) {
				point.Scale(distance / length);
				point.Add(Position);
				return;
			}
		}
		point.AddScaled(Position, Direction, distance);
		return;
	}
	float part = InvRailLength * distance + RailPart;
	if (part > 1.0f) {
		part -= 1.0f;
		if (LaneChange == 2) {
			part = part * (CurveLength / (Rail->Length * 0.1f)) + LaneChangePart;
			if (part > 1.0f)
				part = 1.0f;
			if (Rail->Flags & aiRail::FLAG_FLAT) {
				RAILNETWORK->GetFlatPosition(Rail, part, point);
				point.y = Position.y;
			} else {
				RAILNETWORK->GetPosition(Rail, part, point);
			}
		} else {
			part = part * (CurveLength / (NextRail->Length * 0.1f));
			if (part > 1.0f)
				part = 1.0f;
			if (NextRail->Flags & aiRail::FLAG_FLAT) {
				RAILNETWORK->GetFlatPosition(NextRail, part, point);
				point.y = Position.y;
			} else {
				RAILNETWORK->GetPosition(NextRail, part, point);
			}
		}
	} else if (Rail->Flags & aiRail::FLAG_CURVE) {
		if (Rail->Flags & aiRail::FLAG_FLAT) {
			GetFlatCurvePosition(part, point);
			point.y = Position.y;
		} else {
			GetCurvePosition(part, point);
		}
	} else {
		point.AddScaled(Position, Direction, distance);
	}
}

// 0x004EF2D0
void aiAmbientVehicle::StartPath()
{
	mcControlledPath &path = RaceVehicle->Path;
	path.Reset();
	RailPart = 0.0f;
	SetReturnCurve(Position, Direction, path.GetTarget(), path.GetTargetDirection());
	Unknown078 = true;
	Speed = path.GetSpeed();
	InvRailLength = datTimeManager::GetInvSeconds() * InvRailLength * (1.0f / 30.0f);
}

// 0x004EF340
const Matrix34 &aiAmbientVehicle::UpdateMatrix()
{
	Matrix.c = Direction;
	Matrix.c.Scale(-1.0f);
	Matrix.a.Cross(Direction, Matrix.b);
	float mag2 = Dot132(Matrix.a, Matrix.a);
	if (mag2 > 0.0f) {
		if (mag2 < 1.0f)
			Matrix.a.InvScale(sqrtf(mag2));
	} else {
		Matrix.a.Set(1.0f, 0.0f, 0.0f);
	}
	Matrix.b.Cross(Matrix.c, Matrix.a);
	Matrix.d.AddScaled(Position, Direction, -Type->AxleOffset);
	UpdateObstacleMatrix();
	return GetObstacleMatrix();
}


// 0x004EF4B0
void aiAmbientVehicle::UpdateTrailer()
{
	if (Trailer) {
		Matrix34 &matrix = Trailer->Inst.Matrix;
		Vector3 end;
		end.AddScaled(matrix.d, matrix.c, Type->AxleOffset * 2.0f);
		Vector3 direction;
		direction.Subtract(Matrix.d, end);
		direction.Normalize();
		Vector3 &back = matrix.c;
		back = direction;
		back.Scale(-1.0f);
		Vector3 &side = matrix.a;
		side.Cross(direction, Matrix.b);
		float mag2 = Mag2(side.x, side.y, side.z);
		if (mag2 > 0.0f) {
			if (mag2 < 1.0f)
				matrix.a.InvScale(sqrtf(mag2));
		} else {
			matrix.a.Set(1.0f, 0.0f, 0.0f);
		}
		matrix.b.Cross(back, side);
		matrix.d.Set(Matrix.d);
		BendBound();
	}
}

// 0x004EF6C0
bool aiAmbientVehicle::Virtual18(phImpact *impact, phInst *other)
{
	if (Collider) {
		if (Trailer && Trailer->Collider && Trailer->Collider->Inst == other) {
			impact->NumContacts = 0;
			return false;
		}
		float impulse = impact->GetTotalImpulse(this).Length();
		if (impulse > 10000.0f) {
			AMBIENTAUDIO->Hit(this, impulse);
			Vector3 position;
			impact->FUN_0059ff70(position);
			if (impulse > 50000.0f)
				SetDamage(DAMAGE_WRECK, position);
			else if (impulse > 30000.0f)
				SetDamage(DAMAGE_BLACK_SMOKE, position);
			else
				SetDamage(DAMAGE_SMOKE, position);
		}
		FUN_00506da0(*impact, this, GetDrivingVelocity(), Matrix, -100000.0f, Collider);
	}
	return false;
}

// 0x004EF800
bool aiAmbientVehicle::FindGround()
{
	if (!Unknown00662C78 || RailPart < Unknown00662C84)
		ForgetGround();
	GroundSegment.Set(Unknown00662CC8 + Position, Position - Unknown00662CC8);
	if (GroundPolygon && !GroundPolygon->TestSegmentDirected(GroundVertices, GroundSegment, &GroundHit, 2.0f)) {
		GroundPolygon = 0;
		GroundVertices = 0;
	}
	if (!GroundPolygon) {
		if (!PHLEVEL->TestSegment(&GroundSegment, &GroundHit, this, 0x11)) {
			GroundSegment.StartPos.y += 3.0f;
			GroundSegment.EndPos.y -= 5.0f;
			if (!PHLEVEL->TestSegment(&GroundSegment, &GroundHit, this, 0x11))
				return false;
		}
		phBound *bound = GroundHit.Inst->GetArchetype()->GetBound();
		if (bound) {
			int type = bound->GetType();
			if (type == phBound::OTGRID) {
				phBoundPolygonal *octree = ((phBoundOTGrid *)bound)->GetOctree(GroundHit.Part);
				GroundPolygon = &octree->Polygons[GroundHit.Index];
				GroundVertices = octree->Vertices;
			} else if (type == phBound::GEOMETRY || type == phBound::OCTREE || type == phBound::QUADTREE) {
				phBoundPolygonal *polygonal = (phBoundPolygonal *)bound;
				GroundPolygon = &polygonal->Polygons[GroundHit.Index];
				GroundVertices = polygonal->Vertices;
			}
		}
	}
	Position.y = (GroundHit.Position.y + Position.y) * 0.5f;
	Matrix.b = GroundHit.Normal;
	return true;
}

// 0x004EFA10
bool aiAmbientVehicle::SetRail(aiRail *rail)
{
	LeaveRail(Rail, Type);
	Rail = rail;
	EnterRail(rail, Type);
	if (!ChooseNextRail()) {
		Stop();
		return false;
	}
	const aiRailNode *node = RAILNETWORK->GetNode(Rail->EndNode);
	SetReturnCurve(Position, Direction, node->Position, node->Direction);
	RailPart = 0.0f;
	return true;
}

// 0x004EFAA0
void aiAmbientVehicle::SetRail(int rail, float position)
{
	if (LaneChange)
		Displayf("Ambient Vehicle Should not be changing lanes ");
	LeaveRail(Rail, Type);
	Rail = RAILNETWORK->GetRail(rail);
	EnterRail(Rail, Type);
	if (!ChooseNextRail()) {
		Stop();
		return;
	}
	Vector3 to;
	Vector3 direction;
	const aiRail *newRail = RAILNETWORK->GetRail(rail);
	to.Zero();
	direction.Zero();
	RAILNETWORK->GetPosition(newRail, position, to);
	RAILNETWORK->GetDirection(newRail, position, direction);
	direction.Normalize();
	SetReturnCurve(Position, Direction, to, direction);
	RailPart = 0.0f;
	LaneChangePart = position;
}

// 0x004EFBC0
inline void aiAmbientVehicleList::Remove(aiAmbientVehicle *vehicle)
{
	int i = 0;
	while (i < Vehicles.GetCount()) {
		if (Vehicles[i] == vehicle)
			Vehicles.Delete(i);
		else
			i++;
	}
}

// 0x004EFC10
inline void aiAmbientVehicleList::Add(aiAmbientVehicle *vehicle)
{
	Vehicles.Append(vehicle);
}

// 0x004EFC50
aiAmbientVehicle::aiAmbientVehicle()
{
	aiAmbientVehicleManager::Acquire();
	Type = 0;
	Trailer = 0;
	RaceVehicle = 0;
	ArchetypeIndex = -1;
	Reset();
	Skill = Random.frand();
}


// 0x004EFDD0
void aiAmbientVehicle::Init(aiAmbientVehicleType *type, int list, int index)
{
	Type = type;
	Unlink();
	mcCullable::Type = type;
	if (Type->Kind == aiAmbientVehicleType::KIND_18WHEELER && ArchetypeIndex == -1)
		ArchetypeIndex = Type->AddInstance();
	else
		ArchetypeIndex = 0;
	SetArchetype(Type->Archetypes[ArchetypeIndex]);
	PHLEVEL->AddStaticObject(this, false);
	PHLEVEL->DisableObject(LevelIndex);
	if (Type->Kind == aiAmbientVehicleType::KIND_18WHEELER) {
		Trailer = NEW aiAmbientTrailer;
		Trailer->MassShare = 0.5f;
	}
	OffsetX = 0.0f;
	OffsetZ = 0.0f;
	Type->Lists[list].Add(this);
}

// 0x004EFF00
bool aiAmbientVehicle::JoinTraffic(unsigned short rail)
{
	Rail = RAILNETWORK->GetRail(rail);
	ForgetGround();
	SetRail(RAILNETWORK->GetRail(rail));
	List = aiAmbientVehicleType::LIST_TRAFFIC;
	return true;
}

// 0x004EFD70
float aiAmbientVehicle::GetSize(Vector2 &size)
{
	size.x = Type->HalfSize.x;
	size.y = Type->GetHalfLength();
	return Type->Radius;
}

// 0x004EFF50
void aiAmbientVehicle::GetWayAhead(float &distance, float &width, Vector3 &point, Vector3 &direction, aiObstacle **lists)
{
	GetPointAhead(point);
	direction = point;
	direction.Subtract(Position);
	direction.Normalize();
	float brakeDistance = GetBrakeDistance(Speed, Unknown0069B664);
	width = Type->GetHalfWidth() + Unknown0069B658;
	float ahead = Type->GetFrontLength() + Unknown0069988C + brakeDistance + 5.0f;
	distance = ahead;
	if (ahead > 20.0f) {
		if (ahead > 40.0f)
			distance = 40.0f;
		RAILNETWORK->Obstacles->GetCellsAhead(Cell, direction, lists);
	} else {
		aiObstacleGrid *obstacles = RAILNETWORK->Obstacles;
		obstacles->GetCellsAhead(Cell, GetObstacleMatrix().d, ahead, direction, lists);
	}
}

// 0x004F0080
bool aiAmbientVehicle::DriveOnRail(bool &braking, float seconds)
{
	if (Speed == 0.0f && !Unknown07A) {
		braking = true;
		return true;
	}
	float distance = seconds * Speed;
	if (distance != 0.0f) {
		RailPart = distance * InvRailLength + RailPart;
		if (RailPart >= 1.0f) {
			RailPart -= 1.0f;
			if (LaneChange == 2) {
				LaneChange = 0;
				float invLength = 1.0f / (Rail->Length * 0.1f);
				RailPart = invLength * CurveLength * RailPart + LaneChangePart;
				SetCurve();
			} else {
				float invLength = 1.0f / (NextRail->Length * 0.1f);
				RailPart = invLength * CurveLength * RailPart;
				LeaveRail(Rail, Type);
				Rail = NextRail;
				EnterRail(Rail, Type);
				if (!ChooseNextRail()) {
					Stop();
					return false;
				}
				SetCurve();
			}
		}
	}
	Vector3 oldPosition = Position;
	Vector3 direction(0.0f, 0.0f, 0.0f);
	GetFlatCurve(RailPart, Position, direction);
	if (!Unknown07A && Distance >= 2 && Rail->Flags & aiRail::FLAG_FLAT) {
		Position.y = RAILNETWORK->GetNode(Rail->EndNode)->Position.y;
		Matrix.b.Set(0.0f, 1.0f, 0.0f);
	} else if (Distance > 1 || !FindGround()) {
		Position.y = GetRailHeight(RailPart);
		Vector3 up;
		GetRailDirection(up);
		up.Cross(Matrix.a);
		up.Scale(-1.0f);
		Matrix.b.Lerp(0.5f, Matrix.b, up);
		Matrix.b.Scale(Matrix.b.InvLength());
	}
	InvRailLength = direction.InvMag();
	direction.Scale(InvRailLength);
	Vector3 back = Direction;
	if (Trailer)
		back.Scale(direction.Dot(Direction) * distance - Type->AxleOffset);
	else
		back.Scale(direction.Dot(Direction) * distance - Type->AxleOffset * 2.0f);
	back.Add(oldPosition);
	Direction = Position;
	Direction.Subtract(back);
	Direction.Normalize();
	if (Unknown07A) {
		FlattenDirection();
		direction = Direction;
	}
	SteerAngle = (int)(Clamp(Direction.CrossY(direction), -PI * 0.25f, PI * 0.25f) * (256.0f / PI)) & 0x1ff;
	WaitTime = 0.0f;
	return true;
}

// 0x004F04E0
void aiAmbientVehicle::DriveOnPath(float seconds)
{
	if (!Unknown078)
		return;
	mcControlledPath &path = RaceVehicle->Path;
	if (Speed == 0.0f && !Unknown07A)
		return;
	float distance = seconds * Speed;
	RailPart = distance * InvRailLength + RailPart;
	if (RailPart >= 1.0f) {
		RailPart = 0.0f;
		path.Next();
		if (path.IsAtEnd()) {
			Unknown078 = false;
			return;
		}
		SetReturnCurve(Position, Direction, path.GetTarget(), path.GetTargetDirection());
	}
	Vector3 oldPosition = Position;
	Vector3 direction(0.0f, 0.0f, 0.0f);
	GetFlatCurve(RailPart, Position, direction);
	FindGround();
	InvRailLength = direction.InvLength();
	direction.Scale(InvRailLength);
	Vector3 back = Direction;
	if (Trailer)
		back.Scale(direction.Dot(Direction) * distance - Type->AxleOffset);
	else
		back.Scale(direction.Dot(Direction) * distance - Type->AxleOffset * 2.0f);
	back.Add(oldPosition);
	Direction = Position;
	Direction.Subtract(back);
	Direction.Normalize();
	SteerAngle = (int)(Clamp(Direction.CrossY(direction), -PI * 0.25f, PI * 0.25f) * (256.0f / PI)) & 0x1ff;
	WaitTime = 0.0f;
}

// 0x004F0740
void aiAmbientVehicle::UpdateStopped(float seconds)
{
	if (Speed < 0.1f) {
		const aiRailNode *node = GetEndNode();
		if (node && (node->NumRails == 0 || !(node->Flags & aiRailNode::FLAG_WAIT))) {
			WaitTime = seconds + WaitTime;
		} else if (fabs(WaitTime) <= 0.3f) {
			WaitTime = -2.0f;
			if (Rail) {
				float length = (1.0f - RailPart) * Rail->Length * 0.2f;
				WaitTime = -2.0f - sqrtf(length / Unknown0069B660);
			}
		}
	}
	if (Unknown07A) {
		FindGround();
		Position.y = GroundHit.Position.y;
		Matrix.b = GroundHit.Normal;
		FlattenDirection();
		UpdateMatrix();
		UpdateTrailer();
	}
	if (Distance < 3) {
		Lights &= LIGHT_BLINK;
		BrakeFrames = 8;
		UpdateSmoke(seconds);
		if (Damage >= DAMAGE_STOP) {
			BlinkHazardLights();
			return;
		}
		bool left = false;
		bool right = false;
		if (Rail->Flags & aiRail::FLAG_TURN_LEFT)
			left = true;
		else if (Rail->Flags & aiRail::FLAG_TURN_RIGHT)
			right = true;
		else if (RailPart > 0.7f && NextRail && NextRail->Flags & aiRail::FLAG_TURN_LEFT)
			left = true;
		else if (RailPart > 0.7f && NextRail && NextRail->Flags & aiRail::FLAG_TURN_RIGHT)
			right = true;
		Lights |= LIGHT_BRAKE;
		if (left)
			Lights |= LIGHT_LEFT;
		else
			Lights &= ~LIGHT_LEFT;
		if (right)
			Lights |= LIGHT_RIGHT;
		else
			Lights &= ~LIGHT_RIGHT;
		if ((left || right) && aiAmbientTraffic::FadeIn(LightAlpha))
			Lights ^= LIGHT_BLINK;
	}
}

// 0x004F0920
void aiAmbientVehicle::ReturnToRail()
{
	if (Damage < DAMAGE_WRECK) {
		Speed = 0.0f;
		unsigned short rail = RAILNETWORK->GetRouter()->FindRail(Position, Unknown00662C7C);
		if (rail == 0xffff) {
			NextRail = 0;
			Wreck();
		} else {
			SetRail(RAILNETWORK->GetRail(rail));
		}
	}
}


// 0x004F0990
void aiAmbientVehicle::SetStartSpeed()
{
	const short &limit = RailPart > 0.5f ? NextRail->SpeedLimit : Rail->SpeedLimit;
	Speed = limit * 0.1f;
	aiObstacle *lists[9];
	Vector3 point;
	Vector3 direction;
	float distance = 0.0f;
	float width = 0.0f;
	GetWayAhead(distance, width, point, direction, lists);
	distance *= distance;
	FindObstacle(direction, width, lists, distance, distance);
	if (Obstacle) {
		float room = Position.Dist(Obstacle->GetObstacleMatrix().d) - (Type->GetFrontLength() + Unknown0069988C);
		if (room > 0.0f)
			Speed = GetBrakeSpeed(room, Unknown0069B664);
		else
			Speed = Unknown00699868 * 4.0f;
	} else {
		const aiRailNode *node = RAILNETWORK->GetNode(Rail->EndNode);
		if (node->Flags & aiRailNode::FLAG_WAIT) {
			Speed = GetBrakeSpeed(Position.Dist(node->Position) + 5.0f, Unknown0069B664);
			if (Speed < Unknown00699868)
				Speed = Unknown00699868 * 4.0f;
		}
	}
	float maxSpeed = Rail->SpeedLimit * Unknown00662C80 * 0.1f;
	if (maxSpeed < Speed)
		Speed = maxSpeed;
}


// 0x004F0B80
void aiAmbientVehicle::ReleaseCollider()
{
	if (!Trailer) {
		Collider->Detach();
	} else {
		Collider->DetachTractor();
		if (Trailer->Collider) {
			Trailer->Collider->DetachTrailer();
			Trailer->Collider = 0;
		}
		Trailer->Joint.Reset();
	}
	Collider = 0;
	Speed = 0.0f;
	StraightenBound();
	PHLEVEL->EnableObject(StartLevelIndex, 0);
	PHLEVEL->UpdateObject(LevelIndex);
	Vector3 way;
	float backwards = Matrix.c.Dot(Direction);
	way.Subtract(Matrix.d, Position);
	Direction = Matrix.c;
	Direction.Scale(-1.0f);
	Position.AddScaled(Matrix.d, Direction, Type->AxleOffset);
	UpdateObstacleMatrix();
	if (Mag2(way.x, way.y, way.z) > 6.5f * 6.5f) {
		NextRail = 0;
		Wreck();
	}
	if (backwards > 0.45f) {
		NextRail = 0;
		Wreck();
	} else if (List != aiAmbientVehicleType::LIST_RACE) {
		ReturnToRail();
	} else if (RaceVehicle) {
		mcControlledPath *path = &RaceVehicle->Path;
		if (path && !path->IsAtEnd()) {
			RailPart = 0.0f;
			SetReturnCurve(Position, Direction, path->GetTarget(), path->GetTargetDirection());
		}
	}
}

// 0x004F0D70
void aiAmbientVehicle::DeactivateRaceVehicle()
{
	if (Collider)
		ReleaseCollider();
	if (Unknown079) {
		SetVisible(false);
		PHLEVEL->DisableObject(LevelIndex);
		Type->Lists[aiAmbientVehicleType::LIST_RACE].Vehicles.Append(this);
		RAILNETWORK->Obstacles->Remove(this);
		Unknown079 = false;
		if (Rail) {
			LeaveRail(Rail, Type);
			Rail = 0;
			NextRail = 0;
		}
		ForgetGround();
	}
}

// 0x004F0E30
bool aiAmbientVehicle::Place(const Vector3 &position, const Vector3 &direction)
{
	if (Unknown079)
		RemoveRaceVehicle();
	Position = position;
	Direction.Normalize(direction);
	PlaceMatrix();
	WaitTime = 0.0f;
	Speed = Unknown00699868 * 4.0f;
	Side = 0;
	InvRailLength = Direction.InvLength();
	LaneChangePart = 0.0f;
	Direction.Scale(InvRailLength);
	if (!Unknown079) {
		RAILNETWORK->Obstacles->Update(this);
		Type->Lists[aiAmbientVehicleType::LIST_RACE].Remove(this);
		DrawLod = 0;
		Distance = 3;
		BrakeFrames = 0;
		Lights = 0;
		LightAlpha = 0;
		Damage = 0;
		LaneChange = 0;
		if (Type->NumTextures)
			TextureIndex = Random.irand(Type->NumTextures);
		SetVisible(true);
		PHLEVEL->EnableObject(LevelIndex, 0);
	}
	Unknown07A = true;
	Unknown079 = true;
	FlattenDirection();
	ForgetGround();
	return true;
}

// 0x004F0FE0
bool aiAmbientVehicle::Activate(unsigned short rail, float position, int variant)
{
	Rail = RAILNETWORK->GetRail(rail);
	if (!ChooseNextRail()) {
		Rail = 0;
		return false;
	}
	EnterRail(Rail, Type);
	SetCurve();
	RailPart = position;
	WaitTime = 0.0f;
	Side = 0;
	GetCurve(position, Position, Direction);
	InvRailLength = Direction.InvLength();
	LaneChangePart = 0.0f;
	Direction.Scale(InvRailLength);
	PlaceMatrix();
	RAILNETWORK->Obstacles->Update(this);
	Type->Lists[aiAmbientVehicleType::LIST_TRAFFIC].Remove(this);
	DrawLod = 0;
	Distance = 3;
	Unknown07A = true;
	BrakeFrames = 0;
	Lights = 0;
	LightAlpha = 0;
	Damage = 0;
	LaneChange = 0;
	if (Type->NumTextures)
		TextureIndex = variant % Type->NumTextures;
	SetVisible(true);
	PHLEVEL->EnableObject(LevelIndex, 0);
	Speed = Unknown00699868 * 4.0f;
	Obstacle = 0;
	SetStartSpeed();
	return true;
}

// 0x004F1170
void aiAmbientVehicle::Deactivate()
{
	if (Collider)
		ReleaseCollider();
	Obstacle = 0;
	if (List == aiAmbientVehicleType::LIST_RACE || Unknown079 || RaceVehicle)
		return;
	GetIndex();
	SetVisible(false);
	PHLEVEL->DisableObject(LevelIndex);
	if ((!NETMGR->IsActive() || NETMGR->GetMyIndex() == 0) && GetIndex() == -1)
		Errorf("Tried to deactivate a vehicle not from the pool");
	else
		Type->Lists[aiAmbientVehicleType::LIST_TRAFFIC].Add(this);
	RAILNETWORK->Obstacles->Remove(this);
	LeaveRail(Rail, Type);
	Rail = 0;
	NextRail = 0;
	ForgetGround();
}


// 0x004F1250
void aiAmbientVehicle::UpdateCollider(float seconds)
{
	if (Distance >= 3) {
		ReleaseCollider();
		return;
	}
	UpdateSmoke(seconds);
	if (Rail) {
		if (Rail->Flags & aiRail::FLAG_TURN_LEFT)
			Lights |= LIGHT_LEFT;
		else if (Rail->Flags & aiRail::FLAG_TURN_RIGHT)
			Lights |= LIGHT_RIGHT;
		else if (RailPart > 0.7f && NextRail && NextRail->Flags & aiRail::FLAG_TURN_LEFT)
			Lights |= LIGHT_LEFT;
		else if (RailPart > 0.7f && NextRail && NextRail->Flags & aiRail::FLAG_TURN_RIGHT)
			Lights |= LIGHT_RIGHT;
	}
	if (aiAmbientTraffic::FadeIn(LightAlpha))
		Lights ^= LIGHT_BLINK;

	if (Collider->OwnSleep.IsReady()) {
		if (Matrix.b.y > 0.7f && Damage >= DAMAGE_WRECK)
			Lights |= LIGHT_LEFT | LIGHT_RIGHT;
		if (Matrix.b.y > 0.7f && Collider->GetNumUnusedWheels() == 0) {
			ReleaseCollider();
			return;
		}
	} else if (Collider->OwnSleep.IsAsleep()) {
		if (Matrix.b.y > 0.7f && Damage >= DAMAGE_WRECK)
			Lights |= LIGHT_LEFT | LIGHT_RIGHT;
	} else {
		RAILNETWORK->Obstacles->Update(this);
	}

	if (Collider->Time > 0.75f) {
		SetBrakeLight(true);
		SetSpeed(0.0f);
	}
	if (Speed != 0.0f) {
		float speed = Collider->InertialCS->Velocity.Length();
		if (speed < 1.0f)
			Speed = 0.0f;
		else
			Approach(Speed, speed, 10.0f, seconds);
	}
	if (Speed != 0.0f && !(Lights & LIGHT_BRAKE)) {
		float way = seconds * Speed;
		FrontWheelTurn = (FrontWheelTurn + (int)(way * Type->WheelSpin)) & 0x1ff;
		if (Matrix.b.y < 0.0f) {
			Speed -= seconds * 0.3f;
			if (Speed < 0.0f)
				Speed = 0.0f;
		}
	}
	const aiAmbientCollider *collider = Collider;
	const Vector3 &back = collider->Matrix->c;
	const Vector3 &velocity = collider->InertialCS->Velocity;
	float forward = -velocity.Dot(back);
	float rearWay = forward * seconds;
	RearWheelTurn = (RearWheelTurn + (int)(rearWay * Type->WheelSpin)) & 0x1ff;

	// it steers to its side of the road when it brakes
	float angle = collider->Time - 0.75f;
	if (angle <= 0.0f)
		angle = collider->Time * (30.0f * 0.01745f);
	else
		angle = (30.0f * 0.01745f) - angle * (25.0f * 0.01745f);
	if (Side)
		angle *= Side;
	else if (!(RAILNETWORK->Flags & aiRailNetwork::FLAG_LEFT_LANES))
		angle *= -1.0f;
	angle = -angle;
	if (!Side)
		angle += Direction.CrossY(Matrix.c) * 0.75f;
	SteerAngle = (int)(Clamp(angle, -PI * 0.25f, PI * 0.25f) * (256.0f / PI)) & 0x1ff;
	LastMatrix.Set(collider->LastMatrix);
	if (Trailer && Trailer->Collider)
		Trailer->Joint.Update();

	if (SWPTX->Birth) {
		for (int i = 0; i < 4; i++) {
			if (Collider->Wheels[i].IsSkidding) {
				Vector3 position = Type->WheelPositions[i];
				TransformInOrder<231, 123, 123>(position, position, Matrix);
				Vector3 smokeVelocity;
				if (Collider->InertialCS)
					Collider->InertialCS->GetLocalVelocity(position, smokeVelocity, 0);
				else
					smokeVelocity.Zero();
				smokeVelocity.Scale(0.3f);
				TireSmoke->Position = position;
				TireSmoke->Velocity = smokeVelocity;
				TireSmoke->Birth(1);
			}
		}
	}
	UpdateObstacleMatrix();
}

// 0x004F1770
bool aiAmbientVehicle::AcquireCollider()
{
	if (Collider)
		return false;
	aiAmbientCollider *collider = aiAmbientCollider::GetFree();
	if (collider) {
		PHLEVEL->DisableObject(LevelIndex);
		if (!Trailer) {
			collider->Attach(this);
			Collider = collider;
			return true;
		}
		collider->AttachTractor(this);
		Collider = collider;
		aiAmbientCollider *trailer = aiAmbientCollider::GetFree();
		if (trailer) {
			trailer->AttachTrailer(this);
			Trailer->Collider = trailer;
			Vector3 tractorOffset = Trailer->TractorArchetype.GetBound()->GetCentroid();
			tractorOffset.Negate();
			Vector3 trailerOffset = Trailer->Archetype.GetBound()->GetCentroid();
			trailerOffset.Negate();
			Trailer->Joint.Init(&collider->OwnInertialCS, &trailer->OwnInertialCS, tractorOffset, trailerOffset);
			return true;
		}
		ReleaseCollider();
	}
	return false;
}

// 0x004F18A0
void aiAmbientVehicle::LeaveTraffic()
{
	if (Unknown079)
		RemoveRaceVehicle();
	else if (Rail)
		Deactivate();
	StraightenBound();
	PHLEVEL->DisableObject(LevelIndex);
	Reset();
}

// 0x004F1910
aiAmbientVehicle::~aiAmbientVehicle()
{
	if (Unknown079)
		RemoveRaceVehicle();
	else if (Rail)
		Deactivate();
	if (Type)
		Type->RemoveInstance(ArchetypeIndex);
	delete Trailer;
	if (LevelIndex != NoLevelIndex)
		PHLEVEL->DeleteObject(LevelIndex);
	aiAmbientVehicleManager::Free();
	ForgetGround();
}

// 0x004F1A10
bool aiAmbientVehicle::Collide(aiObstacle *obstacle)
{
	if (obstacle->Virtual14() != OBSTACLE_TYPE)
		return false;
	aiAmbientVehicle *other = (aiAmbientVehicle *)obstacle->Virtual10();
	if (!other->Collider || other->Collider->OwnSleep.IsAsleep() || other->Collider->OwnSleep.IsReady()) {
		VehicleImpact.Init(this, GetArchetype()->GetBound(), obstacle->Virtual10(), obstacle->Virtual10()->GetArchetype()->GetBound());
		if (VehicleImpact.FindContacts()) {
			if (other->Collider) {
				VehicleImpact.ReplaceInst(other->Collider, other);
				PHSIM->FUN_00586c00(&VehicleImpact);
				return true;
			}
			// the one that breaks more easily moves
			phInstBreakable *inst = this;
			phInstBreakable *otherInst = other;
			float impulse2 = inst->Virtual20();
			if (otherInst->Virtual20() > impulse2) {
				if (AcquireCollider()) {
					VehicleImpact.ReplaceInst(Collider, this);
					PHSIM->FUN_00586c00(&VehicleImpact);
					return true;
				}
			} else if (other->AcquireCollider()) {
				VehicleImpact.ReplaceInst(other->Collider, other);
				PHSIM->FUN_00586c00(&VehicleImpact);
				return true;
			}
		}
	}
	return false;
}

// 0x004F1B40
bool aiAmbientVehicle::Break(phImpact *impact, phLevel *level, phBreakResult &result)
{
	if (!AcquireCollider()) {
		result.Type = phBreakResult::ANIMATED;
		return false;
	}
	result.Type = phBreakResult::COLLIDER;
	BreakColliders[0] = Collider;
	if (!Trailer) {
		result.Count = 1;
		return true;
	}
	result.Count = 2;
	BreakColliders[1] = Trailer->Collider;
	return true;
}

// 0x004F1BB0
void aiAmbientVehicle::UpdateBrakes(aiObstacle *obstacle, float distance2, bool &braking, float seconds)
{
	aiAmbientVehicle *other = 0;
	if (Merge) {
		int state = Merge->GetState(this, other);
		if (other && state != aiMergeNode::STATE_FREE) {
			IsBlocked = true;
			braking = true;
			if (Speed > 0.0f) {
				float rate = Unknown0069985C;
				switch (state) {
				case aiMergeNode::STATE_FOLLOW:
					rate = Unknown0069B65C;
					break;
				case aiMergeNode::STATE_FIRST:
					rate = Unknown0069B660 * 3.0f;
					braking = false;
					break;
				case aiMergeNode::STATE_BLOCKED:
					rate = Unknown0069985C;
					break;
				}
				Speed = rate * seconds + Speed;
				if (Speed < Unknown00699868)
					Speed = 0.0f;
				if (Speed > Unknown0069B69C)
					Speed = Unknown0069B69C;
			}
		}
	}
	if (!obstacle) {
		IsBlocked = false;
		return;
	}
	Vector2 size;
	float radius = obstacle->GetSize(size);
	float reach = Type->GetVehicleRadius() + radius;
	if (distance2 < reach * reach && Collide(obstacle)) {
		IsBlocked = false;
		return;
	}
	IsBlocked = true;
	if (Speed > 0.0f) {
		float rate;
		float room = sqrtf(distance2) - Type->Radius - radius - Unknown0069988C;
		if (room > 1.0f)
			rate = GetBrakeRate(Speed, room);
		else
			rate = Unknown0069B664;
		if (rate < Unknown00699888) {
			if (rate < Unknown0069B664)
				rate = Unknown0069B664;
			braking = true;
		}
		Speed = rate * seconds + Speed;
		if (Speed < Unknown00699868)
			Speed = 0.0f;
	}
}

// 0x004F1DA0
void aiAmbientVehicle::Update(float seconds)
{
	Lights &= LIGHT_BLINK;
	UpdateSmoke(seconds);
	if (Damage >= DAMAGE_STOP) {
		BlinkHazardLights();
		return;
	}
	aiObstacle *lists[9];
	Vector3 point;
	Vector3 direction;
	float distance = 0.0f;
	float width = 0.0f;
	GetWayAhead(distance, width, point, direction, lists);
	IsBlocked = false;
	float distance2 = distance * distance;
	FindObstacle(direction, width, lists, distance2, distance2);
	bool braking = false;
	UpdateBrakes(Obstacle, distance2, braking, seconds);
	if (Speed != 0.0f && !(Lights & LIGHT_BRAKE)) {
		float way = seconds * Speed;
		FrontWheelTurn = (FrontWheelTurn + (int)(way * Type->WheelSpin)) & 0x1ff;
	}
	if (List == aiAmbientVehicleType::LIST_RACE) {
		UpdatePathSpeed(braking, seconds);
		DriveOnPath(seconds);
	} else {
		UpdateRailSpeed(braking, seconds);
		if (!DriveOnRail(braking, seconds))
			return;
		UpdateLights(braking);
	}
	LastMatrix = Matrix;
	UpdateMatrix();
	UpdateTrailer();
	RAILNETWORK->Obstacles->Update(this);
	PHLEVEL->UpdateObject(LevelIndex);
}
