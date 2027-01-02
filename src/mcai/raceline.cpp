// The names in the messages of the exe are listed in raceline.h. The file name and the other names are ours.
#include "mcai/raceline.h"

#include "core/output.h"
#include "mcgame/car.h"
#include "ph/archetype.h"
#include "ph/boundotgrid.h"
#include "ph/inst.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "ph/polygon.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"


// Of x * x + b * x + c = 0. Returns how many there are.
int FUN_005cec40(float b, float c, float *first, float *second, float tolerance);

// Where the car is after it has driven the distance on a circle.
void FollowCircle(Vector3 &newPosition, Vector3 &newDirection, Vector3 center, float radius, Vector3 position, Vector3 direction,
	float distance);

// Our name, after CurveToLine.
bool CurveToSegment(Vector3 &center, float &radius, const Vector3 &start, const Vector3 &end, const Vector3 &position,
	const Vector3 &direction, bool left, bool mustCross);

void FUN_004b70c0(Vector2 &position, const Vector2 &place, const Vector2 &way, float radius);

const float aiRaceLine::MaxCurvature = 1.0f / 150.0f;
const float aiRaceLine::SlightTurnCos = 0.866f;
const float aiRaceLine::MinTurnRadius = 16.0f;

// A copy that is not inlined is at 0x004B4EE0.
inline float Min(float a, float b, float c, float d)
{
	return Min(Min(c, Min(a, b)), d);
}

// 0x004B51B0
void aiDriveGoal::Clear()
{
	Position.Zero();
	Direction.Zero();
	Speed = 0.0f;
	Unknown1C = -1.0f;
	Unknown20 = 0.0f;
	Unknown24 = false;
	Unknown28.Set(XAXIS);
	Unknown34 = 0.0f;
}

// 0x004B5200
void aiDriveGoal::Copy(const aiDriveGoal &goal)
{
	Position.Set(goal.Position);
	Direction.Set(goal.Direction);
	Speed = goal.Speed;
	Unknown1C = goal.Unknown1C;
	Unknown20 = goal.Unknown20;
	Unknown24 = goal.GetUnknown24();
	Unknown28.Set(goal.Unknown28);
	Unknown34 = goal.Unknown34;
}

// 0x004B5260
void aiRaceLine::Clear()
{
	Position.Zero();
	Direction.Zero();
	Speed = 0.0f;
	Car = 0;
	vp.Zero();
	up.Zero();
	LastRadius = 0.0f;
	Place.Clear();
	vn.Zero();
	un.Zero();
	NextRadius = 0.0f;
	HasLast = false;
	HasNext = false;
	Height = 0.0f;
	Valid = false;
	Unknown3C = false;
}

// A place or a way on the map.
inline void SetFlat(Vector3 &out, const Vector2 &v)
{
	out.x = v.x;
	out.y = 0.0f;
	out.z = v.y;
}

inline void SetFlat(Vector2 &out, const Vector3 &v)
{
	out.x = v.x;
	out.y = v.z;
}

// 0x004B5300
void aiRaceLine::FUN_004b5300(const Vector2 &vn2, const Vector2 &un2, float radius, int type)
{
	SetFlat(vt, vn2);
	SetFlat(ut, un2);
	ThirdRadius = radius;
	ThirdType = type;
	HasThird = true;
	ThirdCos = GetNextCos(ut);
}

// 0x004B5390
bool aiRaceLine::TakeUnknown3C()
{
	if (Unknown3C) {
		Unknown3C = false;
		return true;
	}
	return false;
}

// 0x004B53B0
void aiRaceLine::FUN_004b53b0(Vector3 &position, const Vector3 &from)
{
	Vector3 corner;
	corner.Average(Ci, Co);
	Vector3 way;
	way.Average(Pi, Po);
	way.Subtract(corner);
	float t;
	FindClosestPointSegToPoint(corner, way, from, &position, &t);
}

// As on the map.
inline float FlatDot(const Vector3 &a, const Vector3 &b)
{
	return a.x * b.x + a.z * b.z;
}

// 0x004B5480
void aiRaceLine::FindStraight(float handbrakeEarlyTime)
{
	Vector3 corner(Place.Center.x, 0.0f, Place.Center.y);
	Vector3 direction;
	if ((corner.Dist(Position) - Place.RightRadius) / Speed > handbrakeEarlyTime) {
		direction.Set(up);
		direction.Negate();
		Goal.Unknown28.Set(direction);
		Goal.Unknown34 = FlatDot(corner, direction) - FlatDot(Position, direction);
	} else {
		direction.Set(un);
		Goal.Unknown28.Set(direction);
		Goal.Unknown34 = FlatDot(vn, direction) + FlatDot(corner, direction) - FlatDot(Position, direction);
	}
}

// 0x004B5570
void aiRaceLine::GetGoal(aiDriveGoal &goal)
{
	goal.Copy(Goal);
	goal.Speed = 250.0f * MPH;
}

// How far the point is from the line, seen from above.
// 0x004B5590
float DistanceToLine(const Vector3 &point, const Vector3 &direction, const Vector3 &linePoint)
{
	Vector2 normal(-direction.z, direction.x);
	normal.Normalize();
	return fabsf(normal.x * (linePoint.x - point.x) + normal.y * (linePoint.z - point.z));
}


// 0x004B5610
void aiRaceLine::FUN_004b5610()
{
	if (HasLast && HasNext) {
		float radius = Type == 2 ? (1.0f - TurnCos * 0.29289323f) * Place.RightRadius : (1.0f - TurnCos * 0.29289323f) * Place.RightRadius - 0.75f;
		float lastRadius = LastType == 2 ? LastRadius * 0.70710677f : LastRadius * 0.70710677f - 0.75f;
		float nextRadius;
		if (NextType == 2) {
			if (HasThird)
				nextRadius = (1.0f - ThirdCos * 0.29289323f) * NextRadius;
			else
				nextRadius = NextRadius * 0.70710677f;
		} else {
			if (HasThird)
				nextRadius = (1.0f - ThirdCos * 0.29289323f) * NextRadius;
			else
				nextRadius = NextRadius * 0.70710677f;
			nextRadius -= 0.75f;
		}
		radius = Max(1.0f, radius);
		lastRadius = Max(1.0f, lastRadius);
		nextRadius = Max(1.0f, nextRadius);

		pP.Set(-up.z, 0.0f, up.x);
		if (pP.Dot(un) < 0.0f)
			pP.Negate();
		pN.Set(-un.z, 0.0f, un.x);
		float cosine = up.Dot(pN);
		if (cosine < -0.01f || (cosine < 0.01f && pP.Dot(pN) < 0.0f))
			pN.Negate();
		pC.Add(pP, pN);
		pC.Normalize();
		if (HasThird) {
			ThirdSameTurn = ((ut.y * pN.y + ut.z * pN.z) + ut.x * pN.x) >= 0.0f ? true : false;
			pT.Set(-ut.z, 0.0f, ut.x);
			if (((un.y * pT.y + un.z * pT.z) + un.x * pT.x) >= 0.0f)
				pT.Negate();
			if (!ThirdSameTurn)
				pT.Negate();
			pNTurn.Set(pN);
			pNTurn.Add(pT);
			pNTurn.Normalize();
		} else {
			pNTurn.Set(pN);
		}
		if (pC.Dot(pN) <= 0.0f || pP.Dot(pC) <= 0.0f)
			Errorf("m_pC doesn't point to the insde of the turn!?!");
		if (pN.Dot(pNTurn) < -0.01f)
			Errorf("m_pNTurn doesn't point to the inside of the current turn");

		Vector3 corner;
		SetFlat(corner, Place.Center);
		Vector2 inside;
		SetFlat(inside, pC);
		float along = fabsf(inside.Dot(Place.Direction));
		float scale = 1.0f / Place.RightRadius;
		Vector2 forward;
		forward.Scale(Place.Direction, sqrtf(Place.LeftRadius * scale) * along + 0.001f);
		if (forward.Dot(inside) < 0.0f) {
			forward.x = -forward.x;
			forward.y = -forward.y;
		}
		Vector2 across;
		across.Scale(Place.Direction, 1.0f - along * along + 0.001f);
		across.Set(-across.y, across.x);
		if (inside.Dot(across) < 0.0f) {
			across.x = -across.x;
			across.y = -across.y;
		}
		Vector2 out;
		out.Add(across, forward);
		out.Normalize();
		along = fabsf(out.Dot(Place.Direction));
		float width = ((1.0f - along) * Place.RightRadius + along * Place.LeftRadius) * scale * radius;
		SetFlat(Ci, out);
		Ci.Scale(width);
		Ci.Add(corner);
		SetFlat(Co, out);
		Co.Scale(-width);
		Co.Add(corner);
		Ni.Add(corner, vn);
		Ni.AddScaled(pNTurn, nextRadius);
		No.Add(corner, vn);
		No.AddScaled(pNTurn, -nextRadius);
		Pi.Add(corner, vp);
		Pi.AddScaled(pP, lastRadius);
		Po.Add(corner, vp);
		Po.AddScaled(pP, -lastRadius);
		PoFar.Lerp(2.0f, Co, Po);
		PiFar.Lerp(2.0f, Ci, Pi);
		NoFar.Lerp(2.0f, Co, No);
		NiFar.Lerp(2.0f, Ci, Ni);
		Left = Vector3(up.z, 0.0f, -up.x).Dot(pP) > 0.0f;
		if (HasThird) {
			Ti.Add(corner, vn);
			Ti.Add(vt);
			Ti.AddScaled(pT, ThirdRadius);
			To.Add(corner, vn);
			To.Add(vt);
			To.AddScaled(pT, -ThirdRadius);
		}
	} else {
		Valid = false;
	}
}

// 0x004B6140
void GetTurnCenter(Vector3 &center, float radius, const Vector3 &next, const Vector3 &corner, const Vector3 &last)
{
	Vector3 nextWay;
	nextWay.Subtract(next, corner);
	Vector3 lastWay;
	lastWay.Subtract(last, corner);
	Vector3 nextNormal(-nextWay.z, 0.0f, nextWay.x);
	if (Dot132(nextNormal, lastWay) < 0.0f)
		nextNormal.Negate();
	nextNormal.Normalize();
	Vector3 lastNormal(-lastWay.z, 0.0f, lastWay.x);
	if (Dot132(lastNormal, nextWay) < 0.0f)
		lastNormal.Negate();
	lastNormal.Normalize();
	Vector3 direction;
	direction.Add(lastNormal, nextNormal);
	direction.Normalize();
	center.AddScaled(corner, direction, radius / direction.Dot(nextNormal));
}

// How far a circle at the position is from the line, on both sides of it.
// 0x004B62D0
void GetCircleDistances(const Vector2 &position, float radius, const Vector2 &linePoint, const Vector2 &normal, float &outerDistance, float &innerDistance)
{
	Vector2 offset;
	offset.Subtract(position, linePoint);
	float distance = offset.Dot(normal);
	outerDistance = radius + distance;
	innerDistance = distance - radius;
}


// 0x004B6310
bool IdealTurn(Vector3 &center, float &radius, Vector3 &tangent, const Vector3 &corner, const Vector3 &inner, const Vector3 &last,
	const Vector3 &next)
{
	Vector3 across;
	across.Subtract(corner, inner);
	Vector3 lastNormal(last.z - corner.z, 0.0f, corner.x - last.x);
	lastNormal.Normalize();
	if (across.Dot(lastNormal) > 0.0f)
		lastNormal.Negate();
	Vector3 nextNormal(next.z - corner.z, 0.0f, corner.x - next.x);
	nextNormal.Normalize();
	if (nextNormal.Dot(across) > 0.0f)
		nextNormal.Negate();
	if (nextNormal.Dot(lastNormal) > 0.9f)
		return false;
	Vector3 direction;
	direction.Add(nextNormal, lastNormal);
	float length = direction.Dot(lastNormal);
	float a = 1.0f / (length * length - direction.x * direction.x - direction.z * direction.z);
	float b = (across.x * direction.x + across.z * direction.z) * -2.0f;
	float c = -(across.x * across.x + across.z * across.z);
	float first, second;
	if (FUN_005cec40(b * a, c * a, &first, &second, 0.001f) != 2) {
		Errorf("IdealTurn - failed, not two solutions!");
		return false;
	}
	center.AddScaled(corner, direction, second);
	radius = direction.Dot(lastNormal) * second;
	tangent.AddScaled(center, lastNormal, -radius);
	return true;
}

// 0x004B6580
float GetTurnDistance(const Vector3 &position, const Vector3 &direction, const Vector3 &last, const Vector3 &outer, const Vector3 &inner,
	const Vector3 &tangent, float radius, const Vector3 &center)
{
	float distance = position.FlatDist(tangent);
	if (distance < radius)
		return distance;
	return fabsf(radius);
}

// The circle through the point that the way at the position touches.
// 0x004B65C0
bool CurveToPoint(Vector3 &center, float &radius, const Vector3 &point, const Vector3 &position, const Vector3 &direction)
{
	Vector3 offset;
	offset.Subtract(point, position);
	if (offset.Dot(direction) < 0.0f)
		return false;
	Vector3 normal(-direction.z, 0.0f, direction.x);
	if (normal.Dot(offset) == 0.0f)
		return false;
	radius = offset.Mag2() / (normal.Dot(offset) * 2.0f);
	center.AddScaled(position, normal, radius);
	return true;
}

// 0x004B66C0
bool IsLeftOfLine(const Vector3 &start, const Vector3 &end, const Vector3 &point)
{
	Vector3 way;
	way.Subtract(end, start);
	Vector3 normal(-way.z, 0.0f, way.x);
	Vector3 offset;
	offset.Subtract(point, start);
	return Dot132(normal, offset) > 0.0f;
}

// The circle from the position that touches the line.
// 0x004B6720
bool CurveToLine(Vector3 &center, float &radius, const Vector3 &start, const Vector3 &end, const Vector3 &position, const Vector3 &direction)
{
	Vector3 way;
	way.Subtract(end, start);
	way.Normalize();
	Vector3 offset;
	offset.Subtract(position, start);
	Vector3 normal(-way.z, 0.0f, way.x);
	if (Dot132(normal, offset) < 0.0f)
		normal.Negate();
	if (Dot132(normal, direction) >= -0.05f)
		return false;
	Vector3 side(-direction.z, 0.0f, direction.x);
	bool left;
	if (Dot132(side, way) < 0.0f) {
		side.Negate();
		left = false;
	} else {
		left = true;
	}
	float distance = Dot132(normal, offset);
	if (distance == 0.0f) {
		Errorf("CurveToLine - error");
		position.Print("  car position", true);
		return false;
	}
	radius = distance / (1.0f - side.Dot(normal));
	center.AddScaled(position, side, radius);
	if (!left)
		radius = -radius;
	return true;
}


// 0x004B68E0
bool CurveToSegment(Vector3 &center, float &radius, const Vector3 &start, const Vector3 &end, const Vector3 &position,
	const Vector3 &direction, bool left, bool mustCross)
{
	Vector3 target;
	target.AddScaled(position, direction, 500.0f);
	float t, s;
	bool crosses;
	if (left)
		crosses = FUN_00610040(start.x, start.z, end.x, end.z, &t, position.x, position.z, target.x, target.z, &s, true);
	else
		crosses = FUN_00610040(end.x, end.z, start.x, start.z, &t, position.x, position.z, target.x, target.z, &s, true);
	if ((crosses || !mustCross) && CurveToLine(center, radius, start, end, position, direction)) {
		target.Set(-(end.z - start.z), 0.0f, end.x - start.x);
		Vector3 pointCenter;
		float pointRadius;
		if (CurveToPoint(pointCenter, pointRadius, end, position, direction)) {
			if (left == (pointRadius > 0.0f))
				return false;
			Vector3 tangent(-(end.z - pointCenter.z), 0.0f, end.x - pointCenter.x);
			if (radius < 0.0f)
				tangent.Negate();
			Vector3 offset;
			offset.Subtract(position, end);
			if (!SameSign(Dot132(target, tangent), Dot132(target, offset))) {
				radius = pointRadius;
				center.Set(pointCenter);
			}
		}
		if (!crosses && CurveToPoint(pointCenter, pointRadius, start, position, direction)) {
			Vector3 tangent(-(start.z - pointCenter.z), 0.0f, start.x - pointCenter.x);
			if (radius < 0.0f)
				tangent.Negate();
			Vector3 offset;
			offset.Subtract(position, start);
			if (SameSign(Dot132(target, tangent), Dot132(target, offset))) {
				radius = pointRadius;
				center.Set(pointCenter);
			}
		}
		return true;
	}
	return false;
}


// 0x004B6B80
void FollowCircle(Vector3 &newPosition, Vector3 &newDirection, Vector3 center, float radius, Vector3 position, Vector3 direction,
	float distance)
{
	radius = fabsf(radius);
	float angle = distance / radius;
	Vector3 offset;
	offset.x = -OneMinusCos(angle) * radius;
	offset.z = Mul(sin(angle), radius);
	Vector3 toCenter;
	toCenter.Subtract(center, position);
	toCenter.Normalize();
	newPosition.Scale(toCenter, -offset.x);
	newPosition.AddScaled(direction, offset.z);
	newPosition.Add(position);
	newDirection.Scale(toCenter, (float)sin(angle));
	newDirection.AddScaled(direction, (float)cos(angle));
}

// 0x004B6C80
float aiRaceLine::LimitRadius(float radius)
{
	float min = MinTurnRadius;
	if (Speed < 40.0f * MPH)
		min *= 1.0f / 3.0f;
	else if (Speed < 60.0f * MPH)
		min *= 0.5f;
	if (radius > 0.0f)
		return Max(min, radius);
	return Min(-min, radius);
}

// The more it is off the road, the sharper it turns.
// 0x004B6CF0
float aiRaceLine::GetReturnRadius(float distance, float cosine)
{
	float radius = Min(Speed, 100.0f) * 0.42f + 8.0f;
	if (cosine > 0.2f)
		radius = 1000.0f;
	else if (cosine > 0.0f)
		radius = radius / (0.21f - cosine) * 0.2f;
	radius /= Min(1.0f, distance * (1.0f / 3.0f));
	return radius;
}

// 0x004B6D80
bool IsSameSide(const Vector3 &start, const Vector3 &end, const Vector3 &a, const Vector3 &b)
{
	Vector3 way;
	way.Subtract(end, start);
	Vector3 normal(-way.z, 0.0f, way.x);
	Vector3 toA;
	toA.Subtract(a, start);
	Vector3 toB;
	toB.Subtract(b, start);
	return SameSign(Dot132(normal, toA), Dot132(normal, toB));
}

// 0x004B6E10
bool aiRaceLine::IsOutside(const Vector3 &farEnd, const Vector3 &corner, const Vector3 &position)
{
	Vector3 middle;
	middle.Average(Ci, Co);
	if (!IsSameSide(farEnd, corner, position, middle)) {
		Vector3 offset;
		offset.Subtract(position, middle);
		Vector3 way;
		way.Scale(vp, 2.0f);
		return offset.Dot(up) < way.Dot(up);
	}
	return false;
}

// 0x004B6EF0
void aiRaceLine::GetCenter(Vector3 &center, float radius)
{
	center.AddScaled(Position, Vector3(-Direction.z, 0.0f, Direction.x), radius);
}

// 0x004B6F30
void aiRaceLine::UpdateUnknown3C()
{
	if (TurnCos < 0.985f) {
		Unknown3C = false;
		return;
	}
	const Vector3 &inner = Ci;
	const Vector3 &outer = Co;
	const Vector3 &direction = up;
	const Vector3 &position = Position;
	Vector3 middle;
	middle.Average(Ci, outer);
	if (IsSameSide(Ni, Ci, middle, Position) && IsSameSide(No, Co, middle, Position) &&
		un.x * Direction.x + un.z * Direction.z > 0.965f) {
		float distance = position.Dot(direction) - up.Dot(inner);
		float farDistance = PiFar.Dot(up) - up.Dot(inner);
		if (distance < farDistance && distance < 75.0f)
			Unknown3C = true;
	}
	Unknown3C = false;                                   // always, so the result above is lost
}

// 0x004B7090
void aiRaceLine::DrawCircle(float radius, const Vector3 &tangent)
{
	if (fabsf(radius) < 2000.0f) {
		Vector3 center;
		GetCenter(center, radius);
	}
}


// 0x004B70C0
void FUN_004b70c0(Vector2 &position, const Vector2 &place, const Vector2 &way, float radius)
{
	radius = Max(0.0f, radius);
	Vector2 normal;
	normal.x = way.y;
	normal.y = -way.x;
	normal.Normalize();
	Vector2 start;
	start.AddScaled(place, normal, -radius);
	normal.Scale(radius * 2.0f);
	Vector3 start3;
	SetFlat(start3, start);
	Vector3 along;
	SetFlat(along, normal);
	Vector3 point;
	SetFlat(point, position);
	Vector3 closest;
	FindClosestPointSegToPoint(start3, along, point, &closest, &radius);
	position.x = closest.x;
	position.y = closest.z;
}


// 0x004B71D0
bool aiRaceLine::FUN_004b71d0()
{
	if (Type == 0) {
		float radius = Place.RightRadius * 0.70710677f;
		Vector3 offset;
		offset.Negate(Vector3(Place.Center.x, 0.0f, Place.Center.y));
		offset.Add(Position);
		Vector3 last;
		last.Add(Vector3(Place.Center.x, 0.0f, Place.Center.y), vp);
		if (!(Position.FlatDist2(last) < (LastRadius + 1.0f) * (LastRadius + 1.0f) || offset.Dot(vp) > vp.Mag2() || offset.Dot(vp) > vp.Mag2())) {
			Vector3 normal(up.z, up.y, -up.x);
			float side = offset.Dot(normal);
			if (side > radius)
				Goal.Position.AddScaled(Position, normal, -(side - radius) - 1.5f);
			else if (side < -radius)
				Goal.Position.AddScaled(Position, normal, 1.5f - (side + radius));
			else
				return false;
			Goal.Position.AddScaled(up, -10.0f);
			Goal.Direction.Scale(up, -1.0f);
			Goal.Direction.Scale(0.45f);
			return true;
		}
	}
	return false;
}

// 0x004B73F0
void aiRaceLine::FUN_004b73f0()
{
	float radius = Place.RightRadius;
	if (Type == 0)
		radius *= 0.70710677f;
	Vector2 position;
	SetFlat(position, Position);
	Vector2 way;
	SetFlat(way, vn);
	FUN_004b70c0(position, Place.Center, way, Min(radius - 1.5f, NextRadius - 1.5f));
	SetFlat(Goal.Position, position);
	Goal.Direction.Set(vn);
	Goal.Direction.Normalize();
	Goal.Direction.Scale(0.45f);
}


// 0x004B74E0
bool aiRaceLine::FUN_004b74e0()
{
	Vector3 sum;
	sum.Add(vp, vn);
	Vector3 inside;
	inside.Normalize(sum);
	Vector3 point(up.z, up.y, -up.x);
	Vector3 corner(Place.Center.x, 0.0f, Place.Center.y);
	Vector3 target;
	target.AddScaled(Vector3(Place.Center.x, 0.0f, Place.Center.y), inside, Place.RightRadius);
	if (point.Dot(inside) > 0.0f)
		point.AddScaled(corner, point, -Place.RightRadius * 0.57982755f);
	else
		point.AddScaled(corner, point, Place.RightRadius * 0.57982755f);
	point.AddScaled(up, 60.0f);
	Vector3 offset;
	offset.Subtract(Position, corner);
	if (offset.Dot(up) > 60.0f) {
		Vector3 toPoint;
		toPoint.Subtract(point, Position);
		Vector3 toTarget;
		toTarget.Subtract(target, Position);
		toPoint.Normalize();
		toTarget.Normalize();
		if (Acos(toPoint.Dot(toTarget)) <= 0.6f) {
			Goal.Position.Set(point);
			Goal.Direction.Set(up);
			Goal.Direction.Negate();
		} else {
			Goal.Position.Set(target);
			Goal.Direction.Set(un);
		}
	} else {
		Goal.Position.Set(target);
		Goal.Direction.Set(un);
	}
	Goal.Direction.Scale(0.45f);
	return true;
}

// 0x004B7770
aiDriveGoal::aiDriveGoal()
{
	Clear();
}

// 0x004B7780
aiRaceLine::aiRaceLine()
{
	Clear();
}

// 0x004B77C0
void aiRaceLine::FUN_004b77c0(const Vector3 &position, const Vector3 &direction, float speed, float handbrakeEarlyTime, const Vector2 &vp2,
	const Vector2 &up2, float lastRadius, int lastType, const aiSteerPlace &place, int type, const Vector2 &vn2, const Vector2 &un2,
	float nextRadius, int nextType, bool hasLast, bool hasNext, float height, mcCar *car)
{
	Valid = false;
	Unknown3C = false;
	Position.Set(position);
	Direction.Set(direction);
	Speed = speed;
	Car = car;
	SetFlat(vp, vp2);
	SetFlat(up, up2);
	LastRadius = lastRadius;
	LastType = lastType;
	Place = place;
	Type = type;
	SetFlat(vn, vn2);
	SetFlat(un, un2);
	NextRadius = nextRadius;
	NextType = nextType;
	HasLast = hasLast;
	HasNext = hasNext;
	Height = height;
	Goal.Clear();
	TurnCos = -GetNextCos(up);
	FindStraight(handbrakeEarlyTime);
	HasThird = false;
}

// How far the position is inside of the road between two places, less than 0 outside of it.
// 0x004B7900
bool aiRaceLine::DistanceFromSegment(const Vector3 &position, const Vector3 &outer, const Vector3 &inner, const Vector3 &nextOuter,
	const Vector3 &nextInner, float &distance)
{
	if (IsSameSide(nextOuter, nextInner, position, outer)) {
		Vector3 outerWay;
		outerWay.Subtract(nextOuter, outer);
		Vector3 innerWay;
		innerWay.Subtract(nextInner, inner);
		float outerDistance = DistanceToLine(outer, outerWay, position);
		float innerDistance = DistanceToLine(inner, innerWay, position);
		if (outerDistance < innerDistance) {
			if (!IsSameSide(outer, nextOuter, inner, position))
				outerDistance = -outerDistance;
			distance = outerDistance;
			return true;
		} else {
			if (!IsSameSide(inner, nextInner, outer, position))
				innerDistance = -innerDistance;
			distance = innerDistance;
			return true;
		}
	}
	return false;
}

// 0x004B7A00
float aiRaceLine::GetDistance(const Vector3 &position)
{
	if (HasLast && HasNext) {
		float distance = 0.0f;
		if (DistanceFromSegment(position, Po, Pi, Co, Ci, distance) || DistanceFromSegment(position, No, Ni, Co, Ci, distance))
			return distance;
		Errorf("DistanceFromSegment failed");
		No.Print("m_No", true);
		Ni.Print("m_No", true);
		Co.Print("m_Co", true);
		Ci.Print("m_Ci", true);
		position.Print("point", true);
	}
	return 0.0f;
}

// 0x004B7B00
bool aiRaceLine::FUN_004b7b00(Vector3 &direction, const Vector3 &position)
{
	bool inner = IsOutside(PiFar, Ci, position);
	bool outer = IsOutside(PoFar, Co, position);
	direction.Zero();
	if (inner)
		direction.Set(Ci.z - Pi.z, 0.0f, Pi.x - Ci.x);
	else if (outer)
		direction.Set(Co.z - Po.z, 0.0f, Po.x - Co.x);
	if (!inner && !outer)
		return false;
	Vector3 middle;
	middle.Average(Ci, Co);
	direction.Normalize();
	if (FlatDot(position, direction) > FlatDot(middle, direction))
		direction.Negate();
	return true;
}


// Keeps a radius above the one of a curvature. Our guess of an inline function.
inline float HoldRadius(float radius, float limit)
{
	return 1.0f / Clamp(1.0f / radius, -limit, limit);
}

// 0x004B7C10
void aiRaceLine::Drifts(bool &innerFound, float &innerRadius, bool &outerFound, float &outerRadius)
{
	innerFound = false;
	outerFound = false;
	innerRadius = 0.0f;
	outerRadius = 0.0f;
	float forward = -up.Dot(Direction);
	float turn = 1.0f - forward * forward;
	turn *= Direction.Dot(pP) < 0.0f ? (Left ? 1.0f : -1.0f) : (!Left ? 1.0f : -1.0f);
	if (forward <= 0.7f)
		return;
	Vector3 outerLast;
	outerLast.Lerp(0.1f, PoFar, PiFar);
	Vector3 innerLast;
	innerLast.Lerp(0.1f, PiFar, PoFar);
	Vector3 outer;
	outer.Lerp(0.1f, Co, Ci);
	Vector3 inner;
	inner.Lerp(0.1f, Ci, Co);
	Vector3 center;
	float radius = 0.0f;
	bool outerHit = CurveToSegment(center, radius, outerLast, outer, Position, Direction, !Left, true);
	bool innerHit = CurveToSegment(center, radius, innerLast, inner, Position, Direction, Left, true);
	if (outerHit && innerHit)
		Errorf("aiRaceLine:Drifts - drift inside and out");
	bool hit = outerHit || innerHit;
	if (hit) {
		if (outerHit && fabsf(1.0f / radius) > MaxCurvature)
			radius = Sign(radius) / MaxCurvature;
		else if (innerHit && fabsf(1.0f / radius) > MaxCurvature)
			radius = Sign(radius) / MaxCurvature;
	}

	bool atSide = false;
	float sideRadius = 0.0f;
	Vector3 offset;
	offset.Subtract(Co, PoFar);
	float outerDistance = DistanceLineToPoint(PoFar, offset, Position);
	offset.Subtract(Ci, PiFar);
	float innerDistance = DistanceLineToPoint(PiFar, offset, Position);
	Vector3 corner;
	SetFlat(corner, Place.Center);
	offset.Add(corner, vp);
	if (Position.Dist2(offset) > LastRadius * LastRadius) {
		float share = outerDistance / (innerDistance + outerDistance);
		float edge = share > 0.5f ? 1.0f - share : share;
		float amount = Max(1.0f - edge * 3.0f, 0.0f);
		if (amount > 0.1f) {
			atSide = true;
			sideRadius = (Left ? 1.0f : -1.0f) * (share < 0.5f ? 1.0f : -1.0f) / (amount * MaxCurvature);
		}
	}

	bool turns = false;
	float turnRadius = 0.0f;
	float side = Clamp(turn * 10.0f, -1.0f, 1.0f);
	if (fabsf(side) > 0.01f) {
		turns = true;
		turnRadius = 1.0f / (side * MaxCurvature);
	}
	bool found = turns | atSide | hit;
	if (found) {
		float turnCurvature = turns ? 1.0f / turnRadius : 0.0f;
		float sideCurvature = atSide ? 0.5f / sideRadius : 0.0f;
		float hitCurvature = hit ? 1.25f / radius : 0.0f;
		radius = 1.0f / (hitCurvature + sideCurvature + turnCurvature);
		radius = HoldRadius(radius, MaxCurvature);
		if (radius > 0.0f) {
			if (!Left) {
				outerFound = true;
				outerRadius = radius;
			} else {
				innerFound = true;
				innerRadius = radius;
			}
		} else if (radius < 0.0f) {
			if (Left) {
				outerFound = true;
				outerRadius = radius;
			} else {
				innerFound = true;
				innerRadius = radius;
			}
		}
	}
}


// 0x004B81E0
bool aiRaceLine::SetCurve(float radius, bool limit)
{
	float curve;
	if (limit)
		curve = LimitRadius(radius);
	else
		curve = radius;
	Vector3 position;
	Vector3 direction;
	GetCenter(position, curve);
	FollowCircle(position, direction, position, curve, Position, Direction, Min(18.0f, fabsf(curve * PI)));
	Goal.Position.Set(position);
	Goal.Direction.Set(direction);
	CurveRadius = curve;
	return true;
}

// Looks for a way past the walls near the car, in steps of 0.3 radians to one side.
// 0x004B82E0
bool aiRaceLine::FindFreeRadius(float &radius, bool left)
{
	Vector3 start;
	start.Set(Position);
	start.y = Height + 0.75f;
	phSegment segment;
	segment.StartPos.Set(start);
	float side = left ? 1.0f : -1.0f;
	phIntersection intersection;
	bool found = false;
	float freeAngle = PI * 0.5f;
	float distance = 0.0f;
	bool hit = true;
	Vector3 direction;
	for (float angle = 0.0f; angle <= PI * 0.5f; angle += 0.3f) {
		if (!hit)
			break;
		hit = false;
		direction.Set(Direction);
		direction.RotateY(angle * side);
		segment.EndPos.AddScaled(start, direction, 30.0f);
		if (PHLEVEL->TestSegment(&segment, &intersection, 0, 0x10001) && intersection.Inst->Archetype->Bound->Type == phBoundOTGrid::GRID &&
			fabsf(((phBoundOTGrid *)intersection.Inst->Archetype->Bound)->GetOctree(intersection.Part)->Polygons[intersection.Index].Normal.y) < 0.1f) {
			hit = true;
			found = true;
			distance = intersection.Distance * 30.0f;
		} else {
			freeAngle = angle;
		}
	}
	if (!found) {
		radius = 0.0f;
		return false;
	}
	if (hit)
		return false;
	direction.Set(Direction);
	direction.RotateY((freeAngle + 0.3f) * side);
	Vector3 point;
	point.AddScaled(start, direction, distance);
	Vector3 center;
	CurveToPoint(center, radius, point, Position, Direction);
	return true;
}

// 0x004B8520
void aiRaceLine::FUN_004b8520()
{
	float radius;
	if (fabsf(IdealDistance) < fabsf(IdealRadius)) {
		radius = IdealDistance;
		if (ExitRadius < 0.0f)
			radius = -radius;
	} else {
		radius = ExitRadius;
	}
	float lowest = 1.0f / radius;
	float outer = 1.0f / OuterRadius;
	float factor = 1.2f;
	if (Car->GetSim()->IsBike())
		factor = 2.4f;
	radius *= -factor;
	radius *= (Clamp(Position.Dist(Co), 100.0f, 300.0f) - 100.0f) * 0.005f + 1.0f;
	Vector3 way;
	way.Subtract(Po, Co);
	float width = Min(10.0f, Place.RightRadius * (1.0f / 3.0f));
	float t = Min(1.0f, DistanceLineToPoint(Co, way, Position) / width);
	float curvature = 1.0f / (radius / t);
	float share;
	if (SameSign(CornerRadius, ExitRadius))
		share = Min(1.0f, (CornerRadius / ExitRadius - 1.0f) * 2.0f);
	else
		share = 1.0f;
	curvature = Lerp(share, lowest, curvature);
	radius = 1.0f / curvature;
	if (OuterFound) {
		float outerShare = Clamp((fabsf(OuterRadius / radius) - 1.0f) * 2.0f, 0.0f, 1.0f);
		radius = 1.0f / Lerp(outerShare, outer, curvature);
	}
	curvature = 1.0f / radius;
	if (InnerFound) {
		float inner = 1.0f / InnerRadius;
		if ((ExitRadius > 0.0f && inner < curvature) || (ExitRadius < 0.0f && inner > curvature)) {
			radius = InnerRadius;
			curvature = 1.0f / radius;
		}
	}
	if (OuterDrifts && share > 0.9f) {
		float drift = 1.0f / OuterDriftRadius;
		if ((ExitRadius > 0.0f && drift < curvature) || (ExitRadius < 0.0f && drift > curvature))
			radius = OuterDriftRadius;
	}
	SetCurve(radius, true);
}

// 0x004B88B0
bool aiRaceLine::FUN_004b88b0()
{
	if (InnerDrifts) {
		SetCurve(InnerDriftRadius, true);
		return true;
	}
	if (OuterDrifts) {
		SetCurve(OuterDriftRadius, true);
		return true;
	}
	return false;
}

// 0x004B88F0
bool aiRaceLine::FUN_004b88f0()
{
	float exit = 1.0f / ExitRadius;
	float corner = 1.0f / CornerRadius;
	if ((exit > 0.0f && exit > corner) || (exit < 0.0f && exit < corner)) {
		FUN_004b8520();
		return true;
	}
	if ((exit > 0.0f && corner >= exit) || (exit < 0.0f && corner <= exit)) {
		if (InnerDrifts && !(fabsf(ExitRadius) < fabsf(InnerDriftRadius))) {
			SetCurve(InnerDriftRadius, true);
			return true;
		}
		if (InnerFound && (!SameSign(ExitRadius, InnerRadius) || fabsf(ExitRadius) > fabsf(InnerRadius))) {
			SetCurve(InnerRadius, true);
			return true;
		}
		SetCurve(ExitRadius, true);
		return true;
	}
	return false;
}

// 0x004B8A60
bool aiRaceLine::FUN_004b8a60()
{
	if (fabsf(1.0f / ExitRadius) > fabsf(1.0f / OuterRadius))
		SetCurve(ExitRadius, true);
	else
		SetCurve(OuterRadius, true);
	return true;
}

// 0x004B8AB0
bool aiRaceLine::FUN_004b8ab0()
{
	SetCurve(OuterRadius, true);
	return true;
}

// 0x004B8AD0
bool aiRaceLine::FUN_004b8ad0()
{
	if (OuterDriftRadius != 0.0f && !(fabsf(InnerRadius) < fabsf(OuterDriftRadius)))
		SetCurve(OuterDriftRadius, true);
	else
		SetCurve(InnerRadius, true);
	return true;
}


// 0x004B8B30
bool aiRaceLine::FUN_004b8b30()
{
	if (up.Dot(Direction) > 0.0f) {
		Vector2 position;
		SetFlat(position, Position);
		Vector2 side(-Direction.z, Direction.x);
		side.Normalize();
		Vector2 right;
		right.AddScaled(position, side, MinTurnRadius);
		Vector2 left;
		left.AddScaled(position, side, -MinTurnRadius);

		Vector2 start;
		SetFlat(start, Pi);
		Vector2 end;
		SetFlat(end, Ci);
		Vector2 way;
		way.Subtract(end, start);
		Vector2 normal(-way.y, way.x);
		normal.Normalize();
		if (normal.x * pP.x + normal.y * pP.z > 0.0f) {
			normal.x = -normal.x;
			normal.y = -normal.y;
		}
		float radius = MinTurnRadius * 1.4f;
		float leftInner, leftInner2, rightInner, rightInner2;
		GetCircleDistances(left, radius, start, normal, leftInner, leftInner2);
		GetCircleDistances(right, radius, start, normal, rightInner, rightInner2);

		SetFlat(start, Po);
		SetFlat(end, Co);
		way.Subtract(end, start);
		normal.Set(-way.y, way.x);
		normal.Normalize();
		if (normal.x * pP.x + normal.y * pP.z < 0.0f) {
			normal.x = -normal.x;
			normal.y = -normal.y;
		}
		float leftOuter, leftOuter2, rightOuter, rightOuter2;
		GetCircleDistances(left, radius, start, normal, leftOuter, leftOuter2);
		GetCircleDistances(right, radius, start, normal, rightOuter, rightOuter2);

		bool back = side.x * up.x + side.y * up.z < 0.0f;
		bool inside = pP.x * Direction.x + pP.z * Direction.z > 0.0f;
		float leftRoom, rightRoom;
		if (back) {
			if (inside)
				rightRoom = Min(rightInner, rightInner2);
			else
				rightRoom = Min(rightOuter, rightOuter2);
			leftRoom = Min(leftInner, leftInner2, leftOuter, leftOuter2);
		} else if (inside) {
			rightRoom = Min(rightInner, rightInner2, rightOuter, rightOuter2);
			leftRoom = Min(leftInner, leftInner2);
		} else {
			rightRoom = Min(rightInner, rightInner2, rightOuter, rightOuter2);
			leftRoom = Min(leftOuter, leftOuter2);
		}
		radius = MinTurnRadius * (4.0f / 7.0f);
		if (leftRoom > rightRoom)
			SetCurve(-radius, false);
		else
			SetCurve(radius, false);
		return true;
	}
	return false;
}

// 0x004B8EE0
void aiRaceLine::FUN_004b8ee0(float radius, bool drifts, float driftRadius, bool limit)
{
	float curve = radius;
	if (drifts && SameSign(radius, driftRadius) && fabsf(driftRadius) < fabsf(radius))
		curve = driftRadius;
	SetCurve(curve, limit);
}


// 0x004B8F50
void aiRaceLine::OutOfCorridor200(float &radius, Vector3 &center, bool &inside, bool &outside)
{
	inside = false;
	outside = false;
	Vector3 inner;
	inner.Set(Ci);
	Vector3 innerWay;
	innerWay.Subtract(PiFar, Ci);
	Vector3 outer;
	outer.Set(Co);
	Vector3 outerWay;
	outerWay.Subtract(PoFar, Co);
	float outerDistance = DistanceLineToPoint(outer, outerWay, Position);
	float innerDistance = DistanceLineToPoint(inner, innerWay, Position);
	bool innerOut = IsOutside(PiFar, Ci, Position);
	bool outerOut = IsOutside(PoFar, Co, Position);
	if (innerOut || outerOut) {
		int side = Left ? 1 : -1;
		float free;
		Vector3 tangent;
		if (FindFreeRadius(free, side * (innerDistance < outerDistance ? 1 : -1) == 1))
			DrawCircle(free, tangent);
	}
	if (!innerOut && !outerOut) {
		if (outerDistance < 0.65f) {
			outerOut = true;
			outerDistance = (0.65f - outerDistance) * 0.5f;
		} else if (innerDistance < 0.65f) {
			innerOut = true;
			innerDistance = (0.65f - innerDistance) * 0.5f;
		} else {
			return;
		}
	}
	if (innerOut && outerOut)
		Errorf("aiRaceLine:OutOfCorridor200 - inside and outside?");
	float distance;
	if (innerOut) {
		distance = innerDistance;
		inside = true;
	}
	if (outerOut) {
		distance = outerDistance;
		outside = true;
	}
	float side = (Left ? 1.0f : -1.0f) * (innerOut ? -1.0f : 1.0f);
	if (!innerOut && !outerOut)
		return;
	float across = Direction.Dot(pP) * (outerOut ? 1.0f : -1.0f);
	float along = -Direction.Dot(up);
	float curve = GetReturnRadius(distance, across);
	if (across > 0.17f) {
		inside = false;
		outside = false;
	} else if (along > 0.0f) {
		curve *= side;
	} else {
		curve = across < -0.70710677f ? curve * side : -(curve * side);
	}
	radius = curve;
	GetCenter(center, curve);
}


// 0x004B9280
void aiRaceLine::FindCorridor(bool &innerFound, float &innerRadius, Vector3 &innerTangent, bool &outerFound, float &outerRadius,
	Vector3 &outerTangent)
{
	float returnRadius;
	Vector3 returnCenter;
	bool inside, outside;
	OutOfCorridor200(returnRadius, returnCenter, inside, outside);
	outerFound = CurveToSegment(outerTangent, outerRadius, PoFar, Co, Position, Direction, !Left, true);
	if (!outerFound && outside) {
		outerFound = true;
		outerRadius = returnRadius;
		outerTangent.Set(returnCenter);
	}
	innerFound = CurveToSegment(innerTangent, innerRadius, PiFar, Ci, Position, Direction, Left, true);
	if (!innerFound && inside) {
		innerFound = true;
		innerRadius = returnRadius;
		innerTangent.Set(returnCenter);
	}
	Vector3 normal(-(Ci.z - Pi.z), 0.0f, Ci.x - Pi.x);
	float line = FlatDot(normal, Ci);
	Vector3 point;
	point.Set(Place.Center.x, 0.0f, Place.Center.y);
	if (SameSign(FlatDot(normal, point) - line, FlatDot(normal, Ni) - line)) {
		point.Subtract(Ci, Ni);
		point.Scale(2.0f);
		point.Add(Ci);
		Vector3 center;
		float radius;
		if (CurveToSegment(center, radius, point, Ni, Position, Direction, Left, true)) {
			DrawCircle(radius, center);
			if (!innerFound || fabsf(radius) < fabsf(innerRadius)) {
				innerFound = true;
				innerRadius = radius;
			}
		}
	} else {
		Vector3 center;
		float radius;
		if (CurveToSegment(center, radius, Ci, Ni, Position, Direction, Left, true)) {
			DrawCircle(radius, center);
			if (!innerFound || fabsf(radius) < fabsf(innerRadius)) {
				innerFound = true;
				innerRadius = radius;
			}
		}
	}
	if (!innerFound && inside) {
		innerFound = true;
		innerRadius = returnRadius;
		innerTangent.Set(returnCenter);
	}
}

// Which of the circles is between the others, on the side that the curve turns to.
// 0x004B9550
bool aiRaceLine::FUN_004b9550()
{
	float outer = 1.0f / OuterRadius;
	float exit = 1.0f / ExitRadius;
	float corner = 1.0f / CornerRadius;
	if ((exit > 0.0f && outer >= exit && exit >= corner) || (exit < 0.0f && outer <= exit && exit <= corner)) {
		SetCurve(OuterRadius, true);
	} else if ((exit > 0.0f && outer >= corner && corner >= exit) || (exit < 0.0f && outer <= corner && corner <= exit)) {
		SetCurve(OuterRadius, true);
	} else if ((exit > 0.0f && corner >= outer && outer >= exit) || (exit < 0.0f && corner <= outer && outer <= exit)) {
		if (!InnerDrifts || fabsf(InnerDriftRadius) > fabsf(OuterRadius))
			SetCurve(OuterRadius, true);
		else
			SetCurve(InnerDriftRadius, true);
	} else if ((exit > 0.0f && corner >= exit && exit >= outer) || (exit < 0.0f && corner <= exit && exit <= outer)) {
		if (InnerDrifts && !(fabsf(ExitRadius) < fabsf(InnerDriftRadius)))
			SetCurve(InnerDriftRadius, true);
		else
			SetCurve(ExitRadius, true);
	} else if ((exit > 0.0f && exit >= corner && corner >= outer) || (exit < 0.0f && exit <= corner && corner <= outer)) {
		FUN_004b8520();
	} else if ((exit > 0.0f && exit >= outer && outer >= corner) || (exit < 0.0f && exit <= outer && outer <= corner)) {
		if (TurnCos > SlightTurnCos)
			SetCurve(OuterRadius, true);
		else
			FUN_004b8ee0(OuterRadius, InnerDrifts, InnerDriftRadius, true);
	} else
		return false;
	return true;
}

// 0x004B98C0
bool aiRaceLine::ChooseCurve()
{
	if (OuterFound && ExitFound && CornerFound) {
		if (FUN_004b9550())
			return true;
	} else if (ExitFound && CornerFound) {
		if (FUN_004b88f0())
			return true;
	} else if (OuterFound && CornerFound) {
		if (FUN_004b8ab0())
			return true;
	} else if (InnerFound && CornerFound) {
		if (FUN_004b8ad0())
			return true;
	} else if (OuterFound && ExitFound) {
		if (FUN_004b8a60())
			return true;
	} else if (CornerFound) {
		if (!FUN_004b88b0())
			SetCurve(10000.0f, true);
		return true;
	} else {
		if (ExitFound)
			return false;
		if (FUN_004b8b30())
			return true;
		if (OuterFound) {
			SetCurve(OuterRadius, true);
			return true;
		}
		if (!InnerFound)
			return false;
		SetCurve(InnerRadius, true);
		return true;
	}
	return false;
}


static bool DrawOuter;                                   // 0x00699075

static bool DrawInner;                                   // 0x00699076

static bool DrawCorner;                                  // 0x00699077

static bool DrawExit;                                    // 0x00699078

static bool DrawOuterDrift;                              // 0x00699079

static bool DrawInnerDrift;                              // 0x0069907A

static bool DrawThird;                                   // 0x0069907B

static bool UseThird = true;                             // 0x0066296C

// 0x004B99E0
bool aiRaceLine::FUN_004b99e0()
{
	UpdateUnknown3C();
	OuterRadius = 0.0f;
	InnerRadius = 0.0f;
	CornerRadius = 0.0f;
	ExitRadius = 0.0f;
	IdealRadius = 0.0f;
	Vector3 center;
	Vector3 tangent;
	Vector3 curveCenter;
	bool ideal = IdealTurn(center, IdealRadius, tangent, Co, Ci, Po, No);
	IdealDistance = GetTurnDistance(Position, Direction, Po, Co, Ci, center, IdealRadius, tangent);
	if (ideal) {
		if (HasThird && !ThirdSameTurn && fabsf(ThirdCos) < 0.7f) {
			float nextRadius;
			IdealTurn(tangent, nextRadius, curveCenter, Ni, No, Ci, Ti);
			float height = Height + 2.0f;
			tangent.y = height;
			float distance = tangent.Dist(center);
			float turnRadius = fabsf(IdealRadius);
			nextRadius = fabsf(nextRadius);
			if (nextRadius + turnRadius > distance) {
				if (turnRadius > nextRadius)
					turnRadius = Max(distance - nextRadius - 1.0f, nextRadius);
				if (nextRadius + turnRadius > distance) {
					float t = (distance - turnRadius - nextRadius) / (turnRadius * -0.66f - nextRadius * (1.0f - 0.66f));
					turnRadius *= 1.0f - 0.66f * t;
					nextRadius *= 1.0f - t * (1.0f - 0.66f);
				}
				turnRadius = Min(turnRadius, nextRadius * 1.5f);
				GetTurnCenter(center, turnRadius, Po, Co, No);
				center.y = height;
				Ci.AddScaled(center, pC, -turnRadius);
				IdealRadius = Sign(IdealRadius) * turnRadius;
			}
		}
		Goal.Unknown20 = fabsf(IdealRadius * 0.5f);
		Goal.Unknown1C = Position.Dist(Ci);
	}

	bool innerFound, outerFound;
	FindCorridor(innerFound, InnerRadius, center, outerFound, OuterRadius, curveCenter);
	if (outerFound && DrawOuter)
		DrawCircle(OuterRadius, curveCenter);
	if (innerFound && DrawInner)
		DrawCircle(InnerRadius, curveCenter);
	Drifts(InnerDrifts, InnerDriftRadius, OuterDrifts, OuterDriftRadius);
	if (InnerDrifts && DrawInnerDrift)
		DrawCircle(InnerDriftRadius, curveCenter);
	if (OuterDrifts && DrawOuterDrift)
		DrawCircle(OuterDriftRadius, curveCenter);

	bool inside = Left ? IsLeftOfLine(Co, No, Position) : !IsLeftOfLine(Co, No, Position);
	if (inside) {
		tangent.Subtract(Co, No);
		tangent.Scale(2.0f);
		tangent.Add(Co);
		ExitFound = CurveToSegment(curveCenter, ExitRadius, tangent, No, Position, Direction, !Left, true);
	} else {
		ExitFound = false;
		ExitRadius = 0.0f;
	}
	if (HasThird) {
		float radius;
		inside = IsLeftOfLine(No, To, Position) ? Left : !Left;
		if (inside) {
			tangent.Subtract(To, No);
			tangent.Scale(2.0f);
			tangent.Add(To);
			bool found = CurveToSegment(curveCenter, radius, No, tangent, Position, Direction, !Left, false);
			if (DrawThird && found)
				DrawCircle(radius, curveCenter);
			if (found && (!ExitFound || fabsf(radius) < fabsf(ExitRadius))) {
				if (!ExitFound) {
					ExitRadius = radius;
					ExitFound = true;
				} else {
					float exit = 1.0f / ExitRadius;
					ExitRadius = 1.0f / Lerp(Clamp((150.0f - Co.Dist(No)) * 0.01f, 0.0f, 1.0f), exit, 1.0f / radius);
					ExitFound = true;
				}
			}
		} else if (UseThird && !ThirdSameTurn && fabsf(ThirdCos) < 0.7f) {
			center.Set(Ni);
			tangent.Subtract(Co, center);
			tangent.Scale(2.0f);
			tangent.Add(Co);
			if (CurveToSegment(curveCenter, radius, tangent, center, Position, Direction, !Left, true)) {
				DrawCircle(radius, curveCenter);
				ExitRadius = radius;
			}
		}
	}
	if (DrawExit && ExitFound)
		DrawCircle(ExitRadius, curveCenter);
	bool cornerFound = CurveToPoint(curveCenter, CornerRadius, Ci, Position, Direction);
	if (cornerFound && DrawCorner)
		DrawCircle(CornerRadius, curveCenter);
	OuterFound = outerFound;
	InnerFound = innerFound;
	CornerFound = cornerFound;
	if (!ChooseCurve())
		FUN_004b73f0();
	return true;
}

