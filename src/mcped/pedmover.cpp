// The file name is ours. For the names see the header.
#include "mcped/pedmover.h"

#include "core/output.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "mcai/railnetwork.h"
#include "mcgame/racepeds.h"
#include "mcped/ped.h"
#include "ph/boundotgrid.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "ph/polygon.h"
#include "vector/mathutil.h"


static Vector3 ProbeUp(0.0f, 1.0f, 0.0f);                // 0x006736D4

// How far it may walk beside the middle, and how near things may count.
static const float WideRadius = 0.75f;                   // 0x0064EC4C
static const float MaxRadius = 1.0f;                     // 0x0064EC50
static const float MaxOffset = 2.0f;                     // 0x0064EC54

// Our name. Vector3::InvMag with the squares added in the other order: StartControlled has this one, UpdateWalking and UpdateControlled
// the method.
inline float InvMag(const Vector3 &v)
{
	float mag2 = Mag2(v.x, v.y, v.z);
	return mag2 != 0.0f ? 1.0f / sqrtf(mag2) : 0.0f;
}

// 0x00543410
mcPedMover::mcPedMover()
{
	Ped = 0;
	WantedOffset = 0.0f;
	Offset = 0.0f;
	Backward = false;
	Flat = false;
	Rail = 0;
	NextRail = 0;
	StartNode = 0;
	EndNode = 0;
	Length = 1.0f;
	CurveStart.Zero();
	CurveTangent.Zero();
	CurveA.Zero();
	CurveB.Zero();
	Part = 0.0f;
	Position.Zero();
	Direction.Zero();
	Side.Zero();
	InvSpeed = 1.0f;
	Speed = 0.0f;
}

// 0x005434A0
void mcPedMover::SetControlled(mcControlledPed *controlled)
{
	Path.Init(controlled);
}

// 0x005434B0
void mcPedMover::ForgetGround()
{
	Ground = 0;
	GroundVertices = 0;
}

// 0x005434C0
void mcPedMover::Remove()
{
	if (Rail) {
		if (Rail->Occupied.Add(-5.0f) < 0.0f)
			Rail->Occupied.Set(0.0f);
	}
	Rail = NextRail = 0;
	ForgetGround();
}

// 0x00543510
void mcPedMover::UpdateWaiting()
{
	if (Rail && !(RAILNETWORK->GetNode(Rail->StartNode)->Flags & aiRailNode::FLAG_WAIT))
		Ped->Brain.NextState = mcPedBrain::STATE_WALKING;
}

// 0x00543540
void mcPedMover::UpdateScared()
{
	Matrix34 matrix;
	matrix.Set(Ped->Model.Matrix);
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.a.Normalize();
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
}

// 0x00543680
void mcPedMover::RemoveControlled()
{
	ForgetGround();
}

// 0x00543690
int mcPedMover::UpdateIdle()
{
	Matrix34 matrix;
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
	if (IdleTime >= 0.0f) {
		IdleTime -= datTimeManager::GetSeconds();
		if (IdleTime <= 0.0f) {
			IdleTime = 0.0f;
			return 1;
		}
		return 0;
	}
	return -1;
}


// 0x00543790
aiRail *mcPedMover::ChooseNextRail(aiRail *rail)
{
	if (!Backward) {
		StartNode = rail->StartNode;
		EndNode = rail->EndNode;
	} else {
		StartNode = rail->EndNode;
		EndNode = rail->StartNode;
	}
	aiRail *rails[16];
	unsigned short count = 0;
	const aiRoad *road = RAILNETWORK->GetRoad(rail->Road);
	for (int i = 0; i < road->NumRails; i++) {
		unsigned short node;
		aiRail *next;
		if (!Backward) {
			next = RAILNETWORK->GetRail(road->Rails[i]);
			node = next->StartNode;
		} else {
			next = RAILNETWORK->GetRail(road->Rails[i]);
			node = next->EndNode;
		}
		if (node == EndNode && (next->Flags & aiRail::FLAG_SIDEWALK))
			rails[count++] = next;
	}
	for (int i = 0; i < road->NumNeighbors; i++) {
		const aiRoad *neighbor = RAILNETWORK->GetRoad(road->Neighbors[i]);
		for (int j = 0; j < neighbor->NumRails; j++) {
			unsigned short node;
		aiRail *next;
		if (!Backward) {
			next = RAILNETWORK->GetRail(neighbor->Rails[j]);
			node = next->StartNode;
		} else {
			next = RAILNETWORK->GetRail(neighbor->Rails[j]);
			node = next->EndNode;
		}
		if (node == EndNode && (next->Flags & aiRail::FLAG_SIDEWALK))
			rails[count++] = next;
		}
	}
	if (count < 1)
		return rail;
	if (count < 2)
		return rails[0];
	return rails[irand() % count];
}

// 0x00543960
void mcPedMover::InitCurve()
{
	const aiRailNode *start = RAILNETWORK->GetNode(StartNode);
	const aiRailNode *end = RAILNETWORK->GetNode(EndNode);
	Length = Rail->Length * 0.1f;
	CurveStart = start->Position;
	CurveTangent = start->Direction;
	CurveTangent.Scale(Length);
	Vector3 from;
	Vector3 to;
	from.Scale(start->Direction, Length);
	to.Scale(end->Direction, Length);
	if (Backward) {
		CurveTangent.Negate();
		from.Negate();
		to.Negate();
	}
	float x = start->Position.x * 2.0f - end->Position.x * 2.0f + to.x;
	CurveA.x = x + from.x;
	float y = start->Position.y * 2.0f - end->Position.y * 2.0f + to.y;
	CurveA.y = y + from.y;
	float z = start->Position.z * 2.0f - end->Position.z * 2.0f + to.z;
	CurveA.z = z + from.z;
	CurveB.x = end->Position.x * 3.0f - start->Position.x * 3.0f - from.x * 2.0f - to.x;
	CurveB.y = end->Position.y * 3.0f - start->Position.y * 3.0f - from.y * 2.0f - to.y;
	CurveB.z = end->Position.z * 3.0f - start->Position.z * 3.0f - from.z * 2.0f - to.z;
	Flat = fabsf(start->Position.y - end->Position.y) < 0.1f;
}

// 0x00543B50
void mcPedMover::Evaluate(float t, Vector3 &position, Vector3 &direction)
{
	position.x = ((CurveA.x * t + CurveB.x) * t + CurveTangent.x) * t + CurveStart.x;
	position.y = ((CurveA.y * t + CurveB.y) * t + CurveTangent.y) * t + CurveStart.y;
	position.z = ((CurveA.z * t + CurveB.z) * t + CurveTangent.z) * t + CurveStart.z;
	direction.x = (CurveA.x * t + CurveB.x * (2.0f / 3.0f)) * t * 3.0f + CurveTangent.x;
	direction.y = 0.0f;
	direction.z = (CurveA.z * t + CurveB.z * (2.0f / 3.0f)) * t * 3.0f + CurveTangent.z;
}

// 0x00543C00
void mcPedMover::EvaluateFlat(float t, Vector3 &position, Vector3 &direction)
{
	position.x = ((CurveA.x * t + CurveB.x) * t + CurveTangent.x) * t + CurveStart.x;
	position.z = ((CurveA.z * t + CurveB.z) * t + CurveTangent.z) * t + CurveStart.z;
	direction.x = (CurveA.x * t + CurveB.x * (2.0f / 3.0f)) * t * 3.0f + CurveTangent.x;
	direction.z = (CurveA.z * t + CurveB.z * (2.0f / 3.0f)) * t * 3.0f + CurveTangent.z;
}

// 0x00543C90
void mcPedMover::InitCurve(const Vector3 &from, const Vector3 &fromDirection, const Vector3 &to, const Vector3 &toDirection)
{
	CurveStart = from;
	CurveTangent = fromDirection;
	Length = CurveStart.Dist(to);
	CurveTangent.Scale(Length * 0.5f);
	Vector3 toTangent;
	toTangent.Set(toDirection);
	toTangent.Scale(Length);
	CurveA.x = CurveStart.x * 2.0f - to.x * 2.0f + CurveTangent.x + toTangent.x;
	CurveA.y = CurveStart.y * 2.0f - to.y * 2.0f + toTangent.y;	// without CurveTangent.y, as in B
	CurveA.z = CurveStart.z * 2.0f - to.z * 2.0f + toTangent.z + CurveTangent.z;
	CurveB.x = to.x * 3.0f - CurveStart.x * 3.0f - CurveTangent.x * 2.0f - toTangent.x;
	CurveB.y = to.y * 3.0f - CurveStart.y * 3.0f - toTangent.y;
	CurveB.z = to.z * 3.0f - CurveStart.z * 3.0f - CurveTangent.z * 2.0f - toTangent.z;
	Flat = fabsf(from.y - to.y) < 0.01f;
}

// 0x00543E10
void mcPedMover::UpdateMatrix()
{
	Matrix34 matrix;
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.b.Set(0.0f, 1.0f, 0.0f);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
}

// The comparison with fabsf(0.0f) is in the exe.
// 0x00543EA0
void mcPedMover::Avoid(float part, float distance, const Matrix34 &matrix)
{
	float push = 0.0f;
	const phInst *inst = Ped->FindNearestInst();
	if (inst) {
		Vector3 offset;
		offset.Subtract(inst->GetPosition(), matrix.d);
		float ahead = offset.Dot(matrix.c);
		float side = offset.Dot(matrix.a);
		if (ahead > 0.0f) {
			float radius = inst->Archetype->Bound->GetRadius() + 0.5f;
			if (inst->Archetype->TypeFlags & 0x2000)
				radius = WideRadius;
			else if (!(inst->Archetype->TypeFlags & 0x800) && radius > MaxRadius)
				radius = MaxRadius;
			if (side > 0.0f)
				side = Min(side - radius, 0.0f);
			else
				side = Max(side + radius, 0.0f);
			push = Max(distance, ahead) / ahead * side;
		}
	}
	if (!inst)
		Offset = Lerp(0.02f, Offset, WantedOffset);
	else if (fabsf(0.0f) > fabsf(push))
		Approach(Offset, Clamp(Offset, 0.0f, MaxOffset), 0.5f, datTimeManager::GetSeconds());
	else
		Approach(Offset, Clamp(push + Offset, 0.0f, MaxOffset), 0.5f, datTimeManager::GetSeconds());
}

// 0x005440A0
void mcPedMover::TurnAround()
{
	Part = 1.0f - Part;
	unsigned short node = StartNode;
	StartNode = EndNode;
	EndNode = node;
	Backward = !Backward;
	NextRail = ChooseNextRail(Rail);
	InitCurve();
	Offset = -Offset;
	Evaluate(Part, Position, Direction);
	InvSpeed = Direction.InvLength();
	Direction.Scale(InvSpeed);
	Side.Set(Direction.z, 0.0f, -Direction.x);
	Side.Scale(Offset);
	UpdateMatrix();
}

// 0x00544190
bool mcPedMover::FindGround(Vector3 &position)
{
	if (Part < 0.05f)
		ForgetGround();
	phSegment segment;
	phIntersection intersection;
	intersection.Position.y = 0.0f;
	segment.Set(position + ProbeUp, position - ProbeUp);
	if (Ground && !Ground->TestSegmentDirected(GroundVertices, segment, &intersection, 2.0f)) {
		Ground = 0;
		GroundVertices = 0;
	}
	if (!Ground) {
		if (!PHLEVEL->TestSegment(&segment, &intersection, &Ped->Inst, 0x11)) {
			segment.StartPos.y += 3.0f;
			segment.EndPos.y -= 5.0f;
			if (!PHLEVEL->TestSegment(&segment, &intersection, &Ped->Inst, 0x11))
				return false;
		}
		phBound *bound = intersection.Inst->Archetype->Bound;
		if (bound) {
			int type = bound->GetType();
			if (type == phBoundOTGrid::GRID) {
				phBoundPolygonal *octree = ((phBoundOTGrid *)bound)->GetOctree(intersection.Part);
				Ground = &octree->Polygons[intersection.Index];
				GroundVertices = octree->Vertices;
			} else if (type == phBound::GEOMETRY || type == phBound::OCTREE || type == phBound::QUADTREE) {
				phBoundPolygonal *polygonal = (phBoundPolygonal *)bound;
				Ground = &polygonal->Polygons[intersection.Index];
				GroundVertices = polygonal->Vertices;
			}
		}
	}
	position.y = intersection.Position.y;
	return true;
}

// 0x00544360
bool mcPedMover::Start(unsigned short rail, float part)
{
	WantedOffset = 0.0f;
	Offset = 0.0f;
	Position.Zero();
	Direction.Zero();
	Side.Zero();
	Backward = irand() & 0x40 ? true : false;
	Rail = RAILNETWORK->GetRail(rail);
	NextRail = ChooseNextRail(Rail);
	if (!NextRail) {
		Rail = 0;
		return false;
	}
	Rail->Occupied.Add(5.0f);
	InitCurve();
	Part = part;
	Evaluate(part, Position, Direction);
	InvSpeed = Direction.InvLength();
	Direction.Scale(InvSpeed);
	Side.Set(Direction.z, 0.0f, -Direction.x);
	Side.Scale(Offset);
	UpdateMatrix();
	ForgetGround();
	return true;
}

// 0x005444B0
void mcPedMover::UpdateWalking()
{
	Matrix34 matrix;
	matrix.Set(Ped->Model.Matrix);
	float part = Part;
	if (Speed != 0.0f) {
		float distance = datTimeManager::GetSeconds() * Speed;
		Part += distance * InvSpeed;
		if (Part >= 1.0f) {
			ForgetGround();
			int wait = RAILNETWORK->GetNode(Rail->EndNode)->Flags & aiRailNode::FLAG_WAIT;
			Part -= 1.0f;
			float invLength = 1.0f / (NextRail->Length * 0.1f);
			Part *= invLength * Length;
			if (Rail->Occupied.Add(-5.0f) < 0.0f)
				Rail->Occupied.Set(0.0f);
			Rail = NextRail;
			Rail->Occupied.Add(5.0f);
			NextRail = ChooseNextRail(Rail);
			if (!NextRail) {
				Ped->Deactivate();
				return;
			}
			if (wait && Rail->Length > 50)
				Ped->Brain.NextState = mcPedBrain::STATE_WAITING;
			else if (Ped->Brain.State != mcPedBrain::STATE_WALKING)
				Ped->Brain.NextState = mcPedBrain::STATE_WALKING;
			InitCurve();
			if (Rail == NextRail)
				Backward = !Backward;
		}
		RAILNETWORK->Obstacles->Remove(Ped);
		if (RAILNETWORK->GetRoad(Rail->Road)->Type == aiRoad::TYPE_INTERSECTION)
			RAILNETWORK->Obstacles->Update(Ped);
		Avoid(part, distance, matrix);
		if (Rail->Flags & aiRail::FLAG_FLAT) {
			EvaluateFlat(Part, Position, Direction);
			Position.y = RAILNETWORK->GetNode(EndNode)->Position.y;
		} else {
			Evaluate(Part, Position, Direction);
			FindGround(Position);
		}
	}
	InvSpeed = Direction.InvMag();
	Direction.Normalize();
	Side.Set(Direction.z, 0.0f, -Direction.x);
	Side.Scale(Offset);
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.a.Normalize();
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
	const aiRailNode *node = RAILNETWORK->GetNode(Rail->StartNode);
	if (node->Flags & aiRailNode::FLAG_WAIT && node->NumRails > 0 && Part > 0.25f && Rail->Length > 50 &&
		Ped->Brain.State != mcPedBrain::STATE_RUNNING)
		Ped->Brain.NextState = mcPedBrain::STATE_RUNNING;
}

// 0x00544870
void mcPedMover::UpdateJumping()
{
	Matrix34 matrix;
	matrix.Set(Ped->Model.Matrix);
	float distance = datTimeManager::GetSeconds() * Speed;
	Vector3 direction;
	direction.Set(matrix.a);
	direction.Normalize();
	direction.Scale(distance);
	Position.Add(direction);
	Position.Add(Side);
	Offset = 0.0f;
	Side.Zero();
	FindGround(Position);
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.a.Normalize();
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
}

// 0x00544A20
void mcPedMover::UpdateReturning()
{
	Matrix34 matrix;
	matrix.Set(Ped->Model.Matrix);
	if (Speed != 0.0f) {
		float distance = datTimeManager::GetSeconds() * Speed;
		Part += distance * InvSpeed;
		if (Part >= 1.0f) {
			ForgetGround();
			if (Rail && NextRail) {
				InitCurve();
				Part = Ped->Brain.GetSavedPart();
				Ped->Brain.NextState = mcPedBrain::STATE_WALKING;
			} else if (Path.IsRoute()) {
				InitCurve(Position, Direction, Path.GetNodePosition(), Path.GetNodeDirection());
				Part = 0.0f;
				Ped->Brain.NextState = mcPedBrain::STATE_CONTROLLED;
			} else {
				Part = 1.0f;
				Ped->Brain.NextState = mcPedBrain::STATE_STANDING;
			}
			Ped->Brain.Returning = false;
		}
		Avoid(Part, distance, matrix);
		Evaluate(Part, Position, Direction);
		ForgetGround();
		FindGround(Position);
	}
	InvSpeed = Direction.InvMag();
	Direction.Normalize();
	Offset = 0.0f;
	Side.Set(Direction.z, 0.0f, -Direction.x);
	Side.Scale(Offset);
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
}

// 0x00544C90
bool mcPedMover::StartControlled(mcControlledPed *controlled)
{
	Matrix34 matrix;
	WantedOffset = 0.0f;
	Offset = 0.0f;
	Position.Zero();
	Direction.Zero();
	Side.Zero();
	Path.Reset();
	mcPedBrain &brain = Ped->Brain;
	brain.NextState = Path.GetStartState();
	Position = Path.GetPosition();
	Direction = Path.GetDirection();
	IdleTime = Path.GetStartTime();
	InitCurve(Position, Direction, Path.GetNodePosition(), Path.GetNodeDirection());
	Part = 0.0f;
	FindGround(Position);
	if (controlled->NumVariants > 1)
		Part = Random.frand();
	InvSpeed = InvMag(Direction);
	Direction.Scale(InvSpeed);
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.a.Normalize();
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
	ForgetGround();
	return true;
}

// 0x00544EA0
void mcPedMover::UpdateControlled()
{
	Matrix34 matrix;
	matrix.Set(Ped->Model.Matrix);
	float part = Part;
	if (Speed != 0.0f) {
		float distance = datTimeManager::GetSeconds() * Speed;
		Part += distance * InvSpeed;
		if (Part >= 1.0f) {
			ForgetGround();
			IdleTime = Path.GetNodeTime();
			int state = Path.GetNodeState();
			if (state == mcPedBrain::STATE_CONTROLLED)
				IdleTime = 0.0f;
			else if (IdleTime < 0.0f)
				state = mcPedBrain::STATE_CONTROLLED;
			Ped->Brain.NextState = state;
			if (!Path.Advance()) {
				if (state == mcPedBrain::STATE_CONTROLLED) {
					Warningf("mcPedMover::UpdateControlled() -- Last state can't be walking");
					Ped->Brain.NextState = mcPedBrain::STATE_STANDING;
				}
				return;
			}
			float length = Length;
			InitCurve(Position, Direction, Path.GetNodePosition(), Path.GetNodeDirection());
			if (state == mcPedBrain::STATE_CONTROLLED) {
				Part -= 1.0f;
				float invLength = 1.0f / length;
				Part *= invLength * Length;
				if (Part > 1.0f)
					Part = 0.0f;
			} else {
				Part = 0.0f;
			}
		}
		Avoid(part, distance, matrix);
		Evaluate(Part, Position, Direction);
		if (!Flat)
			FindGround(Position);
	}
	InvSpeed = Direction.InvMag();
	Direction.Normalize();
	float offset = Clamp(Offset, -1.0f, 1.0f);
	Side.Set(Direction.z, 0.0f, -Direction.x);
	Side.Scale(offset);
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
}

// 0x005451A0
void mcPedMover::StartReturn(const Vector3 &position, const Vector3 &direction)
{
	InitCurve(Position, Direction, position, direction);
	Part = 0.0f;
	ForgetGround();
}

// 0x005451D0
void mcPedMover::SkipStart()
{
	int state = Path.GetNodeState();
	ForgetGround();
	while (state != mcPedBrain::STATE_START) {
		IdleTime = Path.GetNodeTime();
		state = Path.GetNodeState();
		if (state == mcPedBrain::STATE_CONTROLLED)
			IdleTime = 0.0f;
		else if (IdleTime < 0.0f)
			state = mcPedBrain::STATE_CONTROLLED;
		Ped->Brain.NextState = state;
		Path.Advance();
	}
	InitCurve(Position, Direction, Path.GetNodePosition(), Path.GetNodeDirection());
	Part = 1.0f;
	Evaluate(1.0f, Position, Direction);
	FindGround(Position);
	InvSpeed = Direction.InvLength();
	Direction.Normalize();
	float offset = Clamp(Offset, -1.0f, 1.0f);
	Side.Set(Direction.z, 0.0f, -Direction.x);
	Side.Scale(offset);
	Matrix34 matrix;
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
}

// LINK merged what follows with functions of other files.
// 0x005C3560
mcPedMover::~mcPedMover()
{
}
