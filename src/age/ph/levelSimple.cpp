#include "ph/levelSimple.h"
#include "ph/intersection.h"
#include "core/new.h"
#include "core/output.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "ph/collisionprim.h"
#include "ph/phmath.h"


// A bit is on for each message or drawing that is wanted. Our name.
enum { DEBUG_EVERYWHERE = 1 };
static int DebugFlags = ~0;

static const float DefaultRoomSize = 200.0f;

enum { MaxCulledRooms = 75 };
enum { MaxSegments = 64 };                               // in one call of TestSegments
unsigned short NumCulledRooms;                    // 0x006C8EF0
static int CulledRooms[MaxCulledRooms];                  // 0x006C8EF8

static int ActiveCursor = phLevelRoom::EMPTY;
Vector3 phLevelSimple::DefaultWorldMin(-999.9f, -999.9f, -999.9f);
Vector3 phLevelSimple::DefaultWorldMax(999.9f, 999.9f, 999.9f);

// 0x005876A0
phSegmentGroup::phSegmentGroup(int count, const phSegment *const *segments, const Vector3 &boundCenter, const Matrix34 *boundMatrix, const Vector3 &center,
	float radius, const Matrix34 &matrix, phIntersection *const *intersections, unsigned short *hits)
{
	Count = count;
	Segments = segments;
	BoundCenter.Set(boundCenter);
	Center.Set(center);
	Matrix.Set(matrix);
	Radius = radius;
	BoundMatrix = boundMatrix;
	Intersections = intersections;
	NumHits = 0;
	Hits = hits;
}

// 0x00588950
phLevelRoom::phLevelRoom()
{
	for (int i = 0; i < NumLists; i++)
		First[i] = EMPTY;
}

// 0x00589230
phLevelSimple::phLevelSimple()
{
	MaxFixed = 0x2000;
	MaxStatic = 0x2000;
	MaxActive = 0x400;
	MaxInactive = 0x1000;
	InitRooms(DefaultWorldMin, DefaultWorldMax, DefaultRoomSize);
	IsUpdating = false;
	MaxRoomOverhang = 0.0f;
	NumActiveAtStart = 0xffff;
}

// Our name.
inline float Square(float a)
{
	return a * a;
}

// Our name.
inline float Distance2(const Vector3 &a, const Vector3 &b)
{
	float x = a.x - b.x;
	float y = a.y - b.y;
	float z = a.z - b.z;
	return z * z + y * y + x * x;
}

// 0x0058A280
bool phLevelSimple::TestPoint(const Vector3 &point, phIntersection *intersection, const phInst *ignore, int includeFlags)
{
	const Matrix34 *hitMatrix = 0;
	intersection->Distance = 2.0f;
	intersection->Inst = 0;
	intersection->Depth = FLT_MAX;
	CullRoomsSphere(point, 0.0f);
	int isFixed = includeFlags & CULL_FIXED;
	int isInactive = includeFlags & CULL_INACTIVE;
	int isActive = includeFlags & CULL_ACTIVE;
	int isStatic = includeFlags & CULL_STATIC;
	phInst *inst;
	Vector3 center;
	Vector3 local;
	phIntersection hit;
	for (int i = 0; i < NumCulledRooms; i++) {
		int room = CulledRooms[i];
		if (isFixed) {
			for (phLevelInst *entry = Rooms[room].GetFirstFixed(Fixed); entry; entry = entry->GetNext(Fixed)) {
				inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					if (Distance2(inst->Matrix.d, point) < Square(bound->GetOverhang())) {
						bound->GetWorldOffset(inst->Matrix, center);
						if (Distance2(center, point) < Square(bound->GetRadius())) {
							inst->Matrix.UnTransform(point, local);
							if (bound->TestPoint(local, &hit) && hit.Depth < intersection->Depth) {
								*intersection = hit;
								intersection->Inst = inst;
								hitMatrix = &inst->Matrix;
							}
						}
					}
				}
			}
		}
		if (isActive) {
			for (phLevelCollider *entry = Rooms[room].GetFirstActive(Active); entry; entry = entry->GetNext(Active)) {
				phCollider *collider = entry->Collider;
				const phArchetype *archetype = collider->Inst->Archetype;
				if (collider->Inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					if (Distance2(collider->Matrix->d, point) < Square(bound->GetOverhang())) {
						bound->GetWorldOffset(*collider->Matrix, center);
						if (Distance2(center, point) < Square(bound->GetRadius())) {
							collider->Matrix->UnTransform(point, local);
							if (bound->TestPoint(local, &hit) && hit.Depth < intersection->Depth) {
								*intersection = hit;
								intersection->Inst = collider->Inst;
								hitMatrix = collider->Matrix;
							}
						}
					}
				}
			}
		}
		if (isInactive) {
			for (phLevelInst *entry = Rooms[room].GetFirstInactive(Inactive); entry; entry = entry->GetNext(Inactive)) {
				inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					if ((inst->Matrix.d - point).Length2() < Square(bound->GetOverhang())) {
						bound->GetWorldOffset(inst->Matrix, center);
						if (Distance2(center, point) < Square(bound->GetRadius())) {
							inst->Matrix.UnTransform(point, local);
							if (bound->TestPoint(local, &hit) && hit.Depth < intersection->Depth) {
								*intersection = hit;
								intersection->Inst = inst;
								hitMatrix = &inst->Matrix;
							}
						}
					}
				}
			}
		}
		if (isStatic) {
			for (phLevelInst *entry = Rooms[room].GetFirstStatic(Static); entry; entry = entry->GetNext(Static)) {
				inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					if ((inst->Matrix.d - point).Length2() < Square(bound->GetOverhang())) {
						bound->GetWorldOffset(inst->Matrix, center);
						if (Distance2(center, point) < Square(bound->GetRadius())) {
							inst->Matrix.UnTransform(point, local);
							if (bound->TestPoint(local, &hit) && hit.Depth < intersection->Depth) {
								*intersection = hit;
								intersection->Inst = inst;
								hitMatrix = &inst->Matrix;
							}
						}
					}
				}
			}
		}
	}
	if (hitMatrix) {
		intersection->Transform(*hitMatrix);
		return true;
	}
	return false;
}


// 0x0058AA10
bool phLevelSimple::TestSegment(const phSegment *segment, phIntersection *intersection, const phInst *ignore, int includeFlags)
{
	phSegment world = *segment;
	// a segment that is almost parallel to an axis becomes parallel
	if (world.StartPos.x != world.EndPos.x && fabsf(world.StartPos.x - world.EndPos.x) < 0.00001f)
		world.EndPos.x = world.StartPos.x;
	if (world.StartPos.y != world.EndPos.y && fabsf(world.StartPos.y - world.EndPos.y) < 0.00001f)
		world.EndPos.y = world.StartPos.y;
	if (world.StartPos.z != world.EndPos.z && fabsf(world.StartPos.z - world.EndPos.z) < 0.00001f)
		world.EndPos.z = world.StartPos.z;
	const Matrix34 *hitMatrix = 0;
	intersection->Distance = 2.0f;
	intersection->Inst = 0;
	CullRoomsSegment(world.StartPos, world.EndPos);
	int isFixed = includeFlags & CULL_FIXED;
	int isInactive = includeFlags & CULL_INACTIVE;
	int isActive = includeFlags & CULL_ACTIVE;
	int isStatic = includeFlags & CULL_STATIC;
	Vector3 center;
	phSegment local;
	local.Flag = 0;
	for (int i = 0; i < NumCulledRooms; i++) {
		int room = CulledRooms[i];
		if (isFixed) {
			for (phLevelInst *entry = Rooms[room].GetFirstFixed(Fixed); entry; entry = entry->GetNext(Fixed)) {
				phInst *inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					bound->GetWorldOffset(inst->Matrix, center);
					float radius = bound->GetRadius();
					if (phCollisionPrim::SegmentSphereTest(center, radius, world)) {
						const Matrix34 &matrix = inst->Matrix;
						{
							Vector3 relative;
							relative.Subtract(world.StartPos, matrix.d);
							local.StartPos.x = (relative.x * matrix.a.x + relative.z * matrix.a.z) + relative.y * matrix.a.y;
							local.StartPos.y = (relative.y * matrix.b.y + relative.z * matrix.b.z) + relative.x * matrix.b.x;
							local.StartPos.z = (relative.y * matrix.c.y + relative.z * matrix.c.z) + relative.x * matrix.c.x;
						}
						{
							Vector3 relative;
							relative.Subtract(world.EndPos, matrix.d);
							local.EndPos.x = (relative.x * matrix.a.x + relative.y * matrix.a.y) + relative.z * matrix.a.z;
							local.EndPos.y = (relative.y * matrix.b.y + relative.z * matrix.b.z) + relative.x * matrix.b.x;
							local.EndPos.z = (relative.y * matrix.c.y + relative.z * matrix.c.z) + relative.x * matrix.c.x;
						}
						if (bound->TestSegment(&local, intersection, intersection->Distance)) {
							intersection->Inst = inst;
							hitMatrix = &inst->Matrix;
						}
					}
				}
			}
		}
		if (isActive) {
			for (phLevelCollider *entry = Rooms[room].GetFirstActive(Active); entry; entry = entry->GetNext(Active)) {
				phCollider *collider = entry->Collider;
				const phArchetype *archetype = collider->Inst->Archetype;
				if (collider->Inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					bound->GetWorldOffset(*collider->Matrix, center);
					float radius = bound->GetRadius();
					if (phCollisionPrim::SegmentSphereTest(center, radius, world)) {
						const Matrix34 &matrix = *collider->Matrix;
						local.Flag = world.Flag;
						{
							Vector3 relative;
							relative.Subtract(world.StartPos, matrix.d);
							local.StartPos.x = (relative.x * matrix.a.x + relative.z * matrix.a.z) + relative.y * matrix.a.y;
							local.StartPos.y = (relative.y * matrix.b.y + relative.z * matrix.b.z) + relative.x * matrix.b.x;
							local.StartPos.z = (relative.y * matrix.c.y + relative.z * matrix.c.z) + relative.x * matrix.c.x;
						}
						{
							Vector3 relative;
							relative.Subtract(world.EndPos, matrix.d);
							local.EndPos.x = (relative.x * matrix.a.x + relative.z * matrix.a.z) + relative.y * matrix.a.y;
							local.EndPos.y = (relative.y * matrix.b.y + relative.z * matrix.b.z) + relative.x * matrix.b.x;
							local.EndPos.z = (relative.y * matrix.c.y + relative.z * matrix.c.z) + relative.x * matrix.c.x;
						}
						if (bound->TestSegment(&local, intersection, intersection->Distance)) {
							intersection->Inst = collider->Inst;
							hitMatrix = collider->Matrix;
						}
					}
				}
			}
		}
		if (isInactive) {
			for (phLevelInst *entry = Rooms[room].GetFirstInactive(Inactive); entry; entry = entry->GetNext(Inactive)) {
				phInst *inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					bound->GetWorldOffset(inst->Matrix, center);
					float radius = bound->GetRadius();
					if (phCollisionPrim::SegmentSphereTest(center, radius, world)) {
						const Matrix34 &matrix = inst->Matrix;
						{
							Vector3 relative;
							relative.Subtract(world.StartPos, matrix.d);
							local.StartPos.x = (relative.y * matrix.a.y + relative.z * matrix.a.z) + relative.x * matrix.a.x;
							local.StartPos.y = (relative.y * matrix.b.y + relative.z * matrix.b.z) + relative.x * matrix.b.x;
							local.StartPos.z = (relative.y * matrix.c.y + relative.z * matrix.c.z) + relative.x * matrix.c.x;
						}
						matrix.UnTransform(world.EndPos, local.EndPos);
						if (bound->TestSegment(&local, intersection, intersection->Distance)) {
							intersection->Inst = inst;
							hitMatrix = &inst->Matrix;
						}
					}
				}
			}
		}
		if (isStatic) {
			for (phLevelInst *entry = Rooms[room].GetFirstStatic(Static); entry; entry = entry->GetNext(Static)) {
				phInst *inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					bound->GetWorldOffset(inst->Matrix, center);
					float radius = bound->GetRadius();
					if (phCollisionPrim::SegmentSphereTest(center, radius, world)) {
						const Matrix34 &matrix = inst->Matrix;
						{
							Vector3 relative;
							relative.Subtract(world.StartPos, matrix.d);
							local.StartPos.x = (relative.x * matrix.a.x + relative.z * matrix.a.z) + relative.y * matrix.a.y;
							local.StartPos.y = (relative.y * matrix.b.y + relative.z * matrix.b.z) + relative.x * matrix.b.x;
							local.StartPos.z = (relative.y * matrix.c.y + relative.z * matrix.c.z) + relative.x * matrix.c.x;
						}
						{
							Vector3 relative;
							relative.Subtract(world.EndPos, matrix.d);
							local.EndPos.x = (relative.x * matrix.a.x + relative.z * matrix.a.z) + relative.y * matrix.a.y;
							local.EndPos.y = (relative.y * matrix.b.y + relative.z * matrix.b.z) + relative.x * matrix.b.x;
							local.EndPos.z = (relative.y * matrix.c.y + relative.z * matrix.c.z) + relative.x * matrix.c.x;
						}
						if (bound->TestSegment(&local, intersection, intersection->Distance)) {
							intersection->Inst = inst;
							hitMatrix = &inst->Matrix;
						}
					}
				}
			}
		}
	}
	if (hitMatrix) {
		intersection->Transform(*hitMatrix);
		return true;
	}
	return false;
}


// 0x0058BF70
bool phLevelSimple::TestSweptSphere(const Vector3 &start, const Vector3 &end, float radius, phIntersection *intersection,
	const phInst *ignore, int includeFlags, bool isSweep)
{
	Vector3 direction;
	float length;
	Matrix34 box;
	MatrixFromSegment(start, end, box, direction, &length);
	bool isHit = false;
	const Matrix34 *hitMatrix = 0;
	float sphereRadius = length * 0.5f + radius;
	CullRoomsHotdog(start, end, radius);
	int isFixed = includeFlags & CULL_FIXED;
	int isInactive = includeFlags & CULL_INACTIVE;
	int isActive = includeFlags & CULL_ACTIVE;
	int isStatic = includeFlags & CULL_STATIC;
	intersection->Depth = -0.1f;
	intersection->Inst = 0;
	intersection->Distance = 2.0f;
	Vector3 localStart, localDirection, position, normal;
	float depth;
	const phArchetype *archetype;
	for (int i = 0; i < NumCulledRooms; i++) {
		int room = CulledRooms[i];
		if (isFixed) {
			for (phLevelInst *entry = Rooms[room].GetFirstFixed(Fixed); entry; entry = entry->GetNext(Fixed)) {
				phInst *inst = entry->Inst;
				if (inst != ignore && (inst->Archetype->TypeFlags & includeFlags)) {
					if (IsInSphere(box.d, sphereRadius, inst, inst->Matrix, includeFlags)) {
						const phBound *bound = inst->Archetype->Bound;
						const Matrix34 &matrix = inst->Matrix;
						UnTransformInOrder<132, 231, 231>(localStart, start, matrix);
						UnTransform3x3InOrder<123, 231, 231>(localDirection, direction, matrix);
						if (bound->TestHotdog(localStart, localDirection, radius, length, position, normal, depth, isSweep)
							&& depth > intersection->Depth) {
							intersection->Inst = inst;
							intersection->Part = 0;
							intersection->Index = 0;
							intersection->Position = position;
							intersection->Normal = normal;
							intersection->Depth = depth;
							isHit = true;
							hitMatrix = &matrix;
						}
					}
				}
			}
		}
		if (isActive) {
			for (phLevelCollider *entry = Rooms[room].GetFirstActive(Active); entry; entry = entry->GetNext(Active)) {
				phCollider *collider = entry->Collider;
				archetype = collider->Inst->Archetype;
				if (collider->Inst != ignore && (archetype->TypeFlags & includeFlags)) {
					if (IsInSphere(box.d, sphereRadius, collider->Inst, collider->GetMatrix(), includeFlags)) {
						const Matrix34 &matrix = collider->GetMatrix();
						const phBound *bound = archetype->Bound;
						matrix.UnTransform(start, localStart);
						UnTransform3x3InOrder<123, 231, 231>(localDirection, direction, matrix);
						if (bound->TestHotdog(localStart, localDirection, radius, length, position, normal, depth, isSweep)
							&& depth > intersection->Depth) {
							intersection->Inst = collider->Inst;
							intersection->Part = 0;
							intersection->Index = 0;
							intersection->Position = position;
							intersection->Normal = normal;
							intersection->Depth = depth;
							isHit = true;
							hitMatrix = &matrix;
						}
					}
				}
			}
		}
		if (isInactive) {
			for (phLevelInst *entry = Rooms[room].GetFirstInactive(Inactive); entry; entry = entry->GetNext(Inactive)) {
				phInst *inst = entry->Inst;
				archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					if (IsInSphere(box.d, sphereRadius, inst, inst->Matrix, includeFlags)) {
						const phBound *bound = archetype->Bound;
						inst->Matrix.UnTransform(start, localStart);
						UnTransform3x3InOrder<123, 231, 231>(localDirection, direction, inst->Matrix);
						if (bound->TestHotdog(localStart, localDirection, radius, length, position, normal, depth, isSweep)
							&& depth > intersection->Depth) {
							intersection->Inst = inst;
							intersection->Part = 0;
							intersection->Index = 0;
							intersection->Position = position;
							intersection->Normal = normal;
							intersection->Depth = depth;
							isHit = true;
							hitMatrix = &inst->Matrix;
						}
					}
				}
			}
		}
		if (isStatic) {
			for (phLevelInst *entry = Rooms[room].GetFirstStatic(Static); entry; entry = entry->GetNext(Static)) {
				phInst *inst = entry->Inst;
				archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					if (IsInSphere(box.d, sphereRadius, inst, inst->Matrix, includeFlags)) {
						const phBound *bound = archetype->Bound;
						inst->Matrix.UnTransform(start, localStart);
						UnTransform3x3InOrder<123, 231, 231>(localDirection, direction, inst->Matrix);
						if (bound->TestHotdog(localStart, localDirection, radius, length, position, normal, depth, isSweep)
							&& depth > intersection->Depth) {
							intersection->Inst = inst;
							intersection->Part = 0;
							intersection->Index = 0;
							intersection->Position = position;
							intersection->Normal = normal;
							intersection->Depth = depth;
							isHit = true;
							hitMatrix = &inst->Matrix;
						}
					}
				}
			}
		}
	}
	if (isHit)
		intersection->Transform(*hitMatrix);
	return isHit;
}

// 0x0058DA60
phLevelSimple::~phLevelSimple()
{
	phLevelSimple::Shutdown();
}

// 0x00589290
void phLevelSimple::AllocRooms()
{
	NumWorldRooms = (MaxRoomX - MinRoomX + 1) * (MaxRoomZ - MinRoomZ + 1);
	NumRooms = NumWorldRooms + NumSpecialRooms;
	Rooms = NEW phLevelRoom[NumRooms];
}

// 0x005879C0
void phLevelSimple::FreeRooms()
{
	delete[] Rooms;
	Rooms = 0;
}

// 0x00587B10
void phLevelSimple::UpdateRoomOverhang(float overhang)
{
	if (overhang > MaxRoomOverhang) {
		MaxRoomOverhang = overhang;
		if (RoomSize * 0.5f < overhang) {
			Errorf("phLevelSimple:UpdateRoomOverhang - MaxRoomOverhang has exceeded 1/2 room width; movable object is too big");
			MaxRoomOverhang = RoomSize * 0.5f;
		}
	}
}

// 0x005877A0
int phLevelSimple::CalcRoomIndex(const Vector3 &position) const
{
	if (position.x <= WorldMax.x && position.z <= WorldMax.z && position.x >= WorldMin.x && position.z >= WorldMin.z) {
		int x = (int)floor((position.x - WorldMin.x) * InvRoomSize);
		int z = (int)floor((position.z - WorldMin.z) * InvRoomSize);
		return x * (MaxRoomZ - MinRoomZ + 1) + z + NumSpecialRooms;
	}
	Errorf("phLevelSimple::CalcRoomIndex - outside of world: %f %f %f", position.x, position.y, position.z);
	return REMOVED_ROOM;
}

// 0x005891E0
int phLevelSimple::CalcRoomIndex(const phLevelInst *inst) const
{
	const phInst *object = inst->Inst;
	const phArchetype *archetype = object->Archetype;
	if (archetype && archetype->Bound) {
		Vector3 center;
		archetype->Bound->GetWorldOffset(object->Matrix, center);
		return CalcRoomIndex(center);
	}
	return CalcRoomIndex(object->GetPosition());
}

// 0x00587A10
void phLevelSimple::KeepAwake(int levelIndex)
{
	phLevelCollider &collider = Active[Indices[levelIndex]];
	collider.OwnCollider.Sleep = 0;
	collider.StaysAwake = true;
}

// 0x00587A40
unsigned short phLevelSimple::GetFreeIndex()
{
	unsigned short &top = FreeIndices[MaxObjects - NumObjects - 1];
	unsigned short index = top;
	top = 0xffff;
	NumObjects++;
	return index;
}

// 0x00587A70
void phLevelSimple::ReleaseIndex(unsigned short index)
{
	unsigned short free = MaxObjects - NumObjects;
	FreeIndices[free] = index;
	NumObjects--;
}

// 0x00587AA0
void phLevelSimple::DeleteAll()
{
	for (int i = 0; i < MaxObjects; i++) {
		if (States[i] != STATE_NONEXISTANT)
			DeleteObject(i);
	}
}

// 0x00587AD0
void phLevelSimple::DeleteInst(phInst *inst)
{
	if (inst->IsBreakable()) {
		int startIndex = ((phInstBreakable *)inst)->StartLevelIndex;
		int index = inst->LevelIndex;
		if (startIndex != phInst::NoLevelIndex && startIndex != index)
			PutBack(index, startIndex);
	}
	DeleteObject(inst->LevelIndex);
}

// 0x00587F40
int phLevelSimple::GetFirstActive()
{
	ActiveCursor = 0xffff;
	return GetNextActive();
}

// 0x00588050
int phLevelSimple::GetRoom(int levelIndex) const
{
	if (levelIndex >= 0 && levelIndex < MaxObjects) {
		switch (States[levelIndex]) {
		case STATE_ACTIVE:
		case STATE_ASLEEP:
			return Active[Indices[levelIndex]].Room;
		case STATE_INACTIVE:
			return Inactive[Indices[levelIndex]].Room;
		case STATE_STATIC:
			return Static[Indices[levelIndex]].Room;
		case STATE_FIXED:
			return Fixed[Indices[levelIndex]].Room;
		case STATE_NONEXISTANT:
			return -1;
		}
	}
	return -1;
}

// 0x004791C0
bool phLevelSimple::IsRemoved(int levelIndex)
{
	return GetRoom(levelIndex) == REMOVED_ROOM;
}

// 0x00588200
void phLevelSimple::ResetCullRoom()
{
	CullState = STATE_ACTIVE;
	CullCollider = 0;
	CullRoomX = 0;
	CullRoomZ = 0;
}

// 0x0058A110
phInst *phLevelSimple::GetNextCulled()
{
	while (CullRoomZ <= MaxCullRoomZ) {
		while (CullRoomX <= MaxCullRoomX) {
			phInst *inst = GetNextInCullRoom();
			if (inst)
				return inst;
			CullRoomX++;
		}
		CullRoomZ++;
		CullRoomX = MinCullRoomX;
	}
	return 0;
}

// 0x00588370
bool phLevelSimple::Deactivate(int levelIndex)
{
	if (States[levelIndex] == STATE_ACTIVE || States[levelIndex] == STATE_ASLEEP) {
		DeactivateActive(Indices[levelIndex]);
		return true;
	}
	return false;
}

// 0x005883A0
phCollider *phLevelSimple::Activate(int levelIndex)
{
	if (States[levelIndex] == STATE_INACTIVE)
		return ActivateInactive(Indices[levelIndex]);
	if (States[levelIndex] == STATE_STATIC)
		return ActivateStatic(Indices[levelIndex]);
	return 0;
}

// 0x005883F0
void phLevelSimple::StartUpdate()
{
	NumActiveAtStart = NumActive;
	IsUpdating = true;
}

// 0x0058D9F0
void phLevelSimple::EndUpdate()
{
	IsUpdating = false;
	for (int i = GetFirstActive(); i != 0xffff; i = GetNextActive()) {
		phLevelCollider *collider = &Active[i];
		if (States[collider->Collider->LevelIndex] == STATE_ACTIVE && collider->IsToDeactivate)
			DeactivateActive(i);
		else if (States[collider->Collider->LevelIndex] == STATE_ASLEEP) {
			DetachAsleep(collider);
			AttachActive(collider);
		}
	}
	NumActiveAtStart = 0xffff;
}

// 0x00588400
void phLevelSimple::CullRoomsSphere(const Vector3 &center, float radius) const
{
	radius += MaxRoomOverhang;
	int minX = Max((int)floorf((center.x - radius) * InvRoomSize) - MinRoomX, 0);
	int minZ = Max((int)floorf((center.z - radius) * InvRoomSize) - MinRoomZ, 0);
	int maxX = Min((int)floorf((center.x + radius) * InvRoomSize) - MinRoomX, MaxRoomX - MinRoomX);
	int maxZ = Min((int)floorf((center.z + radius) * InvRoomSize) - MinRoomZ, MaxRoomZ - MinRoomZ);
	CulledRooms[0] = EVERYWHERE_ROOM;
	NumCulledRooms = 1;
	for (int x = minX; x <= maxX; x++) {
		for (int z = minZ; z <= maxZ; z++) {
			CulledRooms[NumCulledRooms++] = GetRoomIndex(x, z);
			if (NumCulledRooms >= MaxCulledRooms) {
				Warningf("phLevelSimple:CullRoomsSphere - max %d rooms exceeded - missed rooms", MaxCulledRooms);
				return;
			}
		}
	}
}

// 0x00588590
void phLevelSimple::CullRoomsHotdog(const Vector3 &start, const Vector3 &end, float radius) const
{
	float left, right, front, back;
	if (start.x > end.x) {
		right = start.x + radius;
		left = end.x - radius;
	} else {
		right = end.x + radius;
		left = start.x - radius;
	}
	if (start.z > end.z) {
		back = start.z + radius;
		front = end.z - radius;
	} else {
		back = end.z + radius;
		front = start.z - radius;
	}
	int minX = Max((int)floorf((left - MaxRoomOverhang) * InvRoomSize) - MinRoomX, 0);
	int minZ = Max((int)floorf((front - MaxRoomOverhang) * InvRoomSize) - MinRoomZ, 0);
	int maxX = Min((int)floorf((right + MaxRoomOverhang) * InvRoomSize) - MinRoomX, MaxRoomX - MinRoomX);
	int maxZ = Min((int)floorf((back + MaxRoomOverhang) * InvRoomSize) - MinRoomZ, MaxRoomZ - MinRoomZ);
	CulledRooms[0] = EVERYWHERE_ROOM;
	NumCulledRooms = 1;
	for (int x = minX; x <= maxX; x++) {
		for (int z = minZ; z <= maxZ; z++) {
			CulledRooms[NumCulledRooms++] = GetRoomIndex(x, z);
			if (NumCulledRooms >= MaxCulledRooms) {
				Warningf("phLevelSimple:CullRoomsHotdog - max %d rooms exceeded - missed rooms", MaxCulledRooms);
				return;
			}
		}
	}
}

// 0x00588760
void phLevelSimple::CullRoomsSegment(const Vector3 &start, const Vector3 &end) const
{
	int minX = Max((int)floorf((Min(start.x, end.x) - MaxRoomOverhang) * InvRoomSize) - MinRoomX, 0);
	int minZ = Max((int)floorf((Min(start.z, end.z) - MaxRoomOverhang) * InvRoomSize) - MinRoomZ, 0);
	int maxX = Min((int)floorf((Max(start.x, end.x) + MaxRoomOverhang) * InvRoomSize) - MinRoomX, MaxRoomX - MinRoomX);
	int maxZ = Min((int)floorf((Max(start.z, end.z) + MaxRoomOverhang) * InvRoomSize) - MinRoomZ, MaxRoomZ - MinRoomZ);
	CulledRooms[0] = EVERYWHERE_ROOM;
	NumCulledRooms = 1;
	for (int x = minX; x <= maxX; x++) {
		for (int z = minZ; z <= maxZ; z++) {
			CulledRooms[NumCulledRooms++] = GetRoomIndex(x, z);
			if (NumCulledRooms >= MaxCulledRooms) {
				Warningf("phLevelSimple:CullRoomsSegment - max %d rooms exceeded - missed rooms", MaxCulledRooms);
				return;
			}
		}
	}
}

// 0x00587B70
bool phLevelSimple::ComputeOverhang(int room, const phInst *inst, float *overhang) const
{
	int depth = MaxRoomZ - MinRoomZ + 1;
	int z = (room - NumSpecialRooms) % depth;
	int x = (room - z - NumSpecialRooms) / depth;
	float minX = x * RoomSize + WorldMin.x;
	float maxX = minX + RoomSize;
	float minZ = z * RoomSize + WorldMin.z;
	float maxZ = minZ + RoomSize;
	*overhang = 0.0f;
	const Matrix34 &matrix = inst->Matrix;
	const phBound *bound = inst->Archetype->Bound;
	if (bound->IsPolygonal(-1)) {
		const phBoundPolygonal *polygonal = static_cast<const phBoundPolygonal *>(bound);
		for (int i = polygonal->NumVertices - 1; i >= 0; i--) {
			Vector3 v;
			TransformInOrder<123, 231, 132>(v, polygonal->Vertices[i], matrix);
			float overhangX = Max(0.0f, minX - v.x, v.x - maxX);
			float overhangZ = Max(0.0f, minZ - v.z, v.z - maxZ);
			*overhang = Max(*overhang, sqrtf(overhangX * overhangX + overhangZ * overhangZ));
			if (*overhang > RoomSize * 0.5f)
				return true;
		}
	} else {
		Vector3 direction(matrix.a.x, matrix.b.x, matrix.c.x);
		float overhangX = Max(0.0f, bound->GetExtent(direction) + matrix.d.x - maxX);
		direction.Negate();
		overhangX = Max(overhangX, bound->GetExtent(direction) + (minX - matrix.d.x));
		direction.Set(matrix.a.z, matrix.b.z, matrix.c.z);
		float overhangZ = Max(0.0f, bound->GetExtent(direction) + matrix.d.z - maxZ);
		direction.Negate();
		overhangZ = Max(overhangZ, bound->GetExtent(direction) + (minZ - matrix.d.z));
		*overhang = sqrtf(overhangX * overhangX + overhangZ * overhangZ);
		if (*overhang > RoomSize * 0.5f)
			return true;
	}
	return false;
}

// 0x00589730
bool phLevelSimple::CullSphere(const Vector3 &center, float radius, int types)
{
	int isFixed = types & CULL_FIXED;
	int isInactive = types & CULL_INACTIVE;
	int isStatic = types & CULL_STATIC;
	NumCulledInactive = 0;
	NumCulledActive = 0;
	NumCulledFixed = 0;
	NumCulledStatic = 0;
	int isActive = types & CULL_ACTIVE;
	CullRoomsSphere(center, radius);
	for (int i = 0; i < NumCulledRooms; i++) {
		int room = CulledRooms[i];
		if (isActive) {
			for (phLevelCollider *collider = Rooms[room].GetFirstActive(Active); collider; collider = collider->GetNext(Active)) {
				const Matrix34 &matrix = *collider->Collider->Matrix;
				const phInst *inst = collider->Collider->Inst;
				if (IsInSphere(center, radius, inst, matrix, types))
					CulledActive[NumCulledActive++] = (unsigned short)(collider - Active);
			}
			for (phLevelCollider *collider = Rooms[room].GetFirstAsleep(Active); collider; collider = collider->GetNext(Active)) {
				const Matrix34 &matrix = *collider->Collider->Matrix;
				const phInst *inst = collider->Collider->Inst;
				if (IsInSphere(center, radius, inst, matrix, types))
					CulledActive[NumCulledActive++] = (unsigned short)(collider - Active);
			}
		}
		if (isInactive) {
			for (phLevelInst *inst = Rooms[room].GetFirstInactive(Inactive); inst; inst = inst->GetNext(Inactive)) {
				if (IsInSphere(center, radius, inst->Inst, inst->Inst->Matrix, types))
					CulledInactive[NumCulledInactive++] = (unsigned short)(inst - Inactive);
			}
		}
		if (isStatic) {
			for (phLevelInst *inst = Rooms[room].GetFirstStatic(Static); inst; inst = inst->GetNext(Static)) {
				if (IsInSphere(center, radius, inst->Inst, inst->Inst->Matrix, types))
					CulledStatic[NumCulledStatic++] = (unsigned short)(inst - Static);
			}
		}
		if (isFixed) {
			for (phLevelInst *inst = Rooms[room].GetFirstFixed(Fixed); inst; inst = inst->GetNext(Fixed)) {
				if (IsInSphere(center, radius, inst->Inst, inst->Inst->Matrix, types))
					CulledFixed[NumCulledFixed++] = (unsigned short)(inst - Fixed);
			}
		}
	}
	NumCulled = NumCulledFixed + NumCulledStatic + NumCulledInactive + NumCulledActive;
	return NumCulledFixed + NumCulledStatic + NumCulledInactive + NumCulledActive > 0;
}

// 0x00589AF0
bool phLevelSimple::CullCircle(const Vector3 &center, float radius, int types)
{
	int isFixed = types & CULL_FIXED;
	int isInactive = types & CULL_INACTIVE;
	int isStatic = types & CULL_STATIC;
	NumCulledInactive = 0;
	NumCulledActive = 0;
	NumCulledFixed = 0;
	NumCulledStatic = 0;
	int isActive = types & CULL_ACTIVE;
	CullRoomsSphere(center, radius);
	for (int i = 0; i < NumCulledRooms; i++) {
		int room = CulledRooms[i];
		if (isActive) {
			for (phLevelCollider *collider = Rooms[room].GetFirstActive(Active); collider; collider = collider->GetNext(Active)) {
				const Matrix34 &matrix = *collider->Collider->Matrix;
				const phInst *inst = collider->Collider->Inst;
				if (IsInCircle(center, radius, inst, matrix, types))
					CulledActive[NumCulledActive++] = (unsigned short)(collider - Active);
			}
			for (phLevelCollider *collider = Rooms[room].GetFirstAsleep(Active); collider; collider = collider->GetNext(Active)) {
				const Matrix34 &matrix = *collider->Collider->Matrix;
				const phInst *inst = collider->Collider->Inst;
				if (IsInCircle(center, radius, inst, matrix, types))
					CulledActive[NumCulledActive++] = (unsigned short)(collider - Active);
			}
		}
		if (isInactive) {
			for (phLevelInst *inst = Rooms[room].GetFirstInactive(Inactive); inst; inst = inst->GetNext(Inactive)) {
				if (IsInCircle(center, radius, inst->Inst, inst->Inst->Matrix, types))
					CulledInactive[NumCulledInactive++] = (unsigned short)(inst - Inactive);
			}
		}
		if (isStatic) {
			for (phLevelInst *inst = Rooms[room].GetFirstStatic(Static); inst; inst = inst->GetNext(Static)) {
				if (IsInCircle(center, radius, inst->Inst, inst->Inst->Matrix, types))
					CulledStatic[NumCulledStatic++] = (unsigned short)(inst - Static);
			}
		}
		if (isFixed) {
			for (phLevelInst *inst = Rooms[room].GetFirstFixed(Fixed); inst; inst = inst->GetNext(Fixed)) {
				if (IsInCircle(center, radius, inst->Inst, inst->Inst->Matrix, types))
					CulledFixed[NumCulledFixed++] = (unsigned short)(inst - Fixed);
			}
		}
	}
	NumCulled = NumCulledFixed + NumCulledStatic + NumCulledInactive + NumCulledActive;
	return NumCulledFixed + NumCulledStatic + NumCulledInactive + NumCulledActive > 0;
}

// 0x005879F0
static int CompareIndices(const void *a, const void *b)
{
	return *(const short *)a > *(const short *)b ? 1 : -1;
}

// 0x00588A30
phLevelCollider *phLevelCollider::Sort(phLevelCollider *list, phLevelCollider *array)
{
	int size = 1;
	for (;;) {
		phLevelCollider *a = list;
		list = 0;
		phLevelCollider *tail = 0;
		int numMerges = 0;
		while (a) {
			numMerges++;
			phLevelCollider *b = a;
			int sizeA = 0;
			for (int i = 0; i < size; i++) {
				sizeA++;
				b = b->GetNext(array);
				if (!b)
					break;
			}
			int sizeB = size;
			while (sizeA > 0 || (sizeB > 0 && b)) {
				phLevelCollider *next;
				if (sizeA == 0) {
					next = b;
					b = b->GetNext(array);
					sizeB--;
				} else if (sizeB == 0 || !b) {
					next = a;
					a = a->GetNext(array);
					sizeA--;
				} else if ((unsigned short)(a - array) <= (unsigned short)(b - array)) {
					next = a;
					a = a->GetNext(array);
					sizeA--;
				} else {
					next = b;
					b = b->GetNext(array);
					sizeB--;
				}
				if (tail) {
					tail->Next = (unsigned short)(next - array);
					next->Previous = (unsigned short)(tail - array);
				} else {
					next->Previous = NO_INDEX;
					next->Next = NO_INDEX;
					list = next;
				}
				tail = next;
			}
			a = b;
		}
		if (tail)
			tail->Next = NO_INDEX;
		if (numMerges <= 1)
			return list;
		size *= 2;
	}
}

// 0x00588C20
phLevelInst *phLevelInst::Sort(phLevelInst *list, phLevelInst *array)
{
	int size = 1;
	for (;;) {
		phLevelInst *a = list;
		list = 0;
		phLevelInst *tail = 0;
		int numMerges = 0;
		while (a) {
			numMerges++;
			phLevelInst *b = a;
			int sizeA = 0;
			for (int i = 0; i < size; i++) {
				sizeA++;
				b = b->GetNext(array);
				if (!b)
					break;
			}
			int sizeB = size;
			while (sizeA > 0 || (sizeB > 0 && b)) {
				phLevelInst *next;
				if (sizeA == 0) {
					next = b;
					b = b->GetNext(array);
					sizeB--;
				} else if (sizeB == 0 || !b) {
					next = a;
					a = a->GetNext(array);
					sizeA--;
				} else if ((unsigned short)(a - array) <= (unsigned short)(b - array)) {
					next = a;
					a = a->GetNext(array);
					sizeA--;
				} else {
					next = b;
					b = b->GetNext(array);
					sizeB--;
				}
				if (tail) {
					tail->Next = (unsigned short)(next - array);
					next->Previous = (unsigned short)(tail - array);
				} else {
					next->Previous = NO_INDEX;
					next->Next = NO_INDEX;
					list = next;
				}
				tail = next;
			}
			a = b;
		}
		if (tail)
			tail->Next = NO_INDEX;
		if (numMerges <= 1)
			return list;
		size *= 2;
	}
}

// 0x00589330
void phLevelSimple::SortRooms()
{
	for (int i = 0; i < NumRooms; i++) {
		phLevelInst *fixed = Rooms[i].GetFirstFixed(Fixed);
		if (fixed)
			Rooms[i].First[phLevelRoom::FIXED_LIST] = (unsigned short)fixed->SortList(Fixed);
		phLevelInst *still = Rooms[i].GetFirstStatic(Static);
		if (still)
			Rooms[i].First[phLevelRoom::STATIC_LIST] = (unsigned short)still->SortList(Static);
		phLevelInst *inactive = Rooms[i].GetFirstInactive(Inactive);
		if (inactive)
			Rooms[i].First[phLevelRoom::INACTIVE_LIST] = (unsigned short)inactive->SortList(Inactive);
		phLevelCollider *active = Rooms[i].GetFirstActive(Active);
		if (active)
			Rooms[i].First[phLevelRoom::ACTIVE_LIST] = (unsigned short)active->SortList(Active);
		phLevelCollider *asleep = Rooms[i].GetFirstAsleep(Active);
		if (asleep)
			Rooms[i].First[phLevelRoom::ASLEEP_LIST] = (unsigned short)asleep->SortList(Active);
		qsort(Moving, NumMoving, sizeof(Moving[0]), CompareIndices);
	}
}

// 0x00588220
phInst *phLevelSimple::GetFirstCulled()
{
	ResetCullRoom();
	CullRoomX = (unsigned short)Min(Max((int)floorf((CullCenter.x - CullRadius) * InvRoomSize) - MinRoomX, 0), MaxRoomX - MinRoomX);
	CullRoomZ = (unsigned short)Min(Max((int)floorf((CullCenter.z - CullRadius) * InvRoomSize) - MinRoomZ, 0), MaxRoomZ - MinRoomZ);
	MinCullRoomX = CullRoomX;
	MaxCullRoomX = (unsigned short)Max(Min((int)floorf((CullCenter.x + CullRadius) * InvRoomSize) - MinRoomX, MaxRoomX - MinRoomX), 0);
	MaxCullRoomZ = (unsigned short)Max(Min((int)floorf((CullCenter.z + CullRadius) * InvRoomSize) - MinRoomZ, MaxRoomZ - MinRoomZ), 0);
	return GetNextCulled();
}

// 0x00589EB0
void phLevelSimple::RemoveFromCull(int levelIndex)
{
	int state = States[levelIndex];
	if (CullState == state) {
		switch (state) {
		case STATE_ACTIVE:
		case STATE_ASLEEP: {
			phLevelCollider *collider = &Active[Indices[levelIndex]];
			if (collider == CullCollider)
				CullCollider = collider->GetPrevious(Active);
			break;
		}
		case STATE_INACTIVE: {
			phLevelInst *inst = &Inactive[Indices[levelIndex]];
			if (inst == CullInactive)
				CullInactive = inst->GetPrevious(Inactive);
			break;
		}
		case STATE_STATIC: {
			phLevelInst *inst = &Static[Indices[levelIndex]];
			if (inst == CullStatic)
				CullStatic = inst->GetPrevious(Static);
			break;
		}
		case STATE_FIXED: {
			phLevelInst *inst = &Fixed[Indices[levelIndex]];
			if (inst == CullFixed)
				CullFixed = inst->GetPrevious(Fixed);
			break;
		}
		}
	}
}

// 0x00589F80
phInst *phLevelSimple::GetNextInCullRoom()
{
	phLevelRoom *room = &Rooms[GetRoomIndex(CullRoomX, CullRoomZ)];
	switch (CullState) {
	case STATE_ACTIVE:
		if (CullTypes & CULL_ACTIVE) {
			if (!CullCollider)
				CullCollider = room->GetFirstActive(Active);
			else
				CullCollider = CullCollider->GetNext(Active);
			if (CullCollider)
				return CullCollider->Collider->Inst;
		}
		CullState = STATE_INACTIVE;
		CullInactive = 0;
		[[fallthrough]];
	case STATE_INACTIVE:
		if (CullTypes & CULL_INACTIVE) {
			if (!CullInactive)
				CullInactive = room->GetFirstInactive(Inactive);
			else
				CullInactive = CullInactive->GetNext(Inactive);
			if (CullInactive)
				return CullInactive->Inst;
		}
		CullState = STATE_FIXED;
		CullFixed = 0;
		[[fallthrough]];
	case STATE_FIXED:
		if (CullTypes & CULL_FIXED) {
			if (!CullFixed)
				CullFixed = room->GetFirstFixed(Fixed);
			else
				CullFixed = CullFixed->GetNext(Fixed);
			if (CullFixed)
				return CullFixed->Inst;
		}
		CullState = STATE_STATIC;
		CullStatic = 0;
		[[fallthrough]];
	case STATE_STATIC:
		if (CullTypes & CULL_STATIC) {
			if (!CullStatic)
				CullStatic = room->GetFirstStatic(Static);
			else
				CullStatic = CullStatic->GetNext(Static);
			if (CullStatic)
				return CullStatic->Inst;
		}
		CullState = STATE_ASLEEP;
		CullCollider = 0;
		[[fallthrough]];
	case STATE_ASLEEP:
		if (CullTypes & CULL_ACTIVE) {
			if (!CullCollider)
				CullCollider = room->GetFirstAsleep(Active);
			else
				CullCollider = CullCollider->GetNext(Active);
			if (CullCollider)
				return CullCollider->Collider->Inst;
		}
		CullState = STATE_ACTIVE;
		CullCollider = 0;
		return 0;
	default:
		return 0;
	}
}

// 0x00589500
phLevelInst *phLevelSimple::GetFreeInactive()
{
	return Rooms->TakeInst(phLevelRoom::INACTIVE_LIST, Inactive);
}

// 0x00589520
phLevelCollider *phLevelSimple::GetFreeActive()
{
	return Rooms->TakeActive(Active);
}

// 0x00589560
phLevelInst *phLevelSimple::GetFreeFixed()
{
	return Rooms->TakeInst(phLevelRoom::FIXED_LIST, Fixed);
}

// 0x00589580
phLevelInst *phLevelSimple::GetFreeStatic()
{
	return Rooms->TakeInst(phLevelRoom::STATIC_LIST, Static);
}

// 0x005895A0
void phLevelSimple::DetachAsleep(phLevelCollider *collider)
{
	if (collider->Room >= EVERYWHERE_ROOM)
		NumAsleep--;
	else if (collider->Room == REMOVED_ROOM)
		NumRemovedActive--;
	else if (collider->Room == phLevelRoom::EMPTY)
		return;
	Rooms[collider->Room].RemoveAsleep(collider, Active);
}

// 0x005895F0
void phLevelSimple::DetachActive(phLevelCollider *collider)
{
	if (collider->Room >= EVERYWHERE_ROOM)
		NumActive--;
	else if (collider->Room == REMOVED_ROOM)
		NumRemovedActive--;
	else if (collider->Room == phLevelRoom::EMPTY)
		return;
	Rooms[collider->Room].RemoveActive(collider, Active);
}

// 0x00589640
void phLevelSimple::DetachInactive(phLevelInst *inst)
{
	if (inst->Room >= EVERYWHERE_ROOM)
		NumInactive--;
	else if (inst->Room == REMOVED_ROOM)
		NumRemovedInactive--;
	else if (inst->Room == phLevelRoom::EMPTY)
		return;
	Rooms[inst->Room].RemoveInactive(inst, Inactive);
}

// 0x00589690
void phLevelSimple::DetachFixed(phLevelInst *inst)
{
	if (inst->Room >= EVERYWHERE_ROOM)
		NumFixed--;
	else if (inst->Room == REMOVED_ROOM)
		NumRemovedFixed--;
	else if (inst->Room == phLevelRoom::EMPTY)
		return;
	Rooms[inst->Room].RemoveFixed(inst, Fixed);
}

// 0x005896E0
void phLevelSimple::DetachStatic(phLevelInst *inst)
{
	if (inst->Room >= EVERYWHERE_ROOM)
		NumStatic--;
	else if (inst->Room == REMOVED_ROOM)
		NumRemovedStatic--;
	else if (inst->Room == phLevelRoom::EMPTY)
		return;
	Rooms[inst->Room].RemoveStatic(inst, Static);
}

// 0x0058CB10
void phLevelSimple::ReleaseInactive(phLevelInst *inst)
{
	inst->Inst = 0;
	inst->Room = phLevelRoom::EMPTY;
	Rooms[FREE_ROOM].AddInactive(inst, Inactive, FREE_ROOM);
}

// 0x0058CB70
void phLevelSimple::ReleaseFixed(phLevelInst *inst)
{
	inst->Inst = 0;
	inst->Room = phLevelRoom::EMPTY;
	Rooms[FREE_ROOM].AddFixed(inst, Fixed, FREE_ROOM);
}

// 0x0058CBD0
void phLevelSimple::ReleaseStatic(phLevelInst *inst)
{
	inst->Inst = 0;
	inst->Room = phLevelRoom::EMPTY;
	Rooms[FREE_ROOM].AddStatic(inst, Static, FREE_ROOM);
}

// 0x0058CC30
void phLevelSimple::AttachActive(phLevelCollider *collider)
{
	int room = CalcRoomIndex(collider->Collider->GetMatrix().d);
	unsigned short index = (unsigned short)(collider - Active);
	if (room == REMOVED_ROOM) {
		Warningf("phLevelSimple:AttachActive - removing");
		Rooms[REMOVED_ROOM].AddActive(collider, Active, room);
		States[collider->Collider->LevelIndex] = STATE_ACTIVE;
		Indices[collider->Collider->LevelIndex] = index;
		NumRemovedActive++;
		return;
	}
	if (IsUpdating) {
		Rooms[room].AddAsleep(collider, Active, room);
		States[collider->Collider->LevelIndex] = STATE_ASLEEP;
		NumAsleep++;
	} else {
		Rooms[room].AddActive(collider, Active, room);
		States[collider->Collider->LevelIndex] = STATE_ACTIVE;
		NumActive++;
	}
	Indices[collider->Collider->LevelIndex] = index;
	if (!HasMoved(index)) {
		Moving[NumMoving] = index;
		NumMoving++;
		SetMoved(index);
	}
}

// 0x0058CD70
void phLevelSimple::AttachInactive(phLevelInst *inst)
{
	int room = CalcRoomIndex(inst->Inst->GetPosition());
	if (room == REMOVED_ROOM) {
		Warningf("phLevelSimple:AttachInactive - removing");
		Rooms[REMOVED_ROOM].AddInactive(inst, Inactive, room);
		NumRemovedInactive++;
		return;
	}
	Rooms[room].AddInactive(inst, Inactive, room);
	States[inst->Inst->LevelIndex] = STATE_INACTIVE;
	Indices[inst->Inst->LevelIndex] = (unsigned short)(inst - Inactive);
	NumInactive++;
}

// 0x0058CE10
void phLevelSimple::AttachFixed(phLevelInst *inst)
{
	int room = CalcRoomIndex(inst);
	if (room == REMOVED_ROOM) {
		Warningf("phLevelSimple:AttachFixed - removing");
		Rooms[REMOVED_ROOM].AddFixed(inst, Fixed, room);
		NumRemovedFixed++;
		return;
	}
	float overhang;
	if (ComputeOverhang(room, inst->Inst, &overhang)) {
		room = EVERYWHERE_ROOM;
		if (DebugFlags & DEBUG_EVERYWHERE)
			Warningf("phLevelSimple:AttachFixed - object put into EVERYWHERE_ROOM");
	} else
		UpdateRoomOverhang(overhang);
	Rooms[room].AddFixed(inst, Fixed, room);
	NumFixed++;
}

// 0x0058CEC0
void phLevelSimple::AttachStatic(phLevelInst *inst, bool canOverhang)
{
	int room = CalcRoomIndex(inst);
	if (room == REMOVED_ROOM) {
		Warningf("phLevelSimple:AttachStatic - removing");
		Rooms[REMOVED_ROOM].AddStatic(inst, Static, room);
		NumRemovedStatic++;
		return;
	}
	if (canOverhang) {
		float overhang;
		if (ComputeOverhang(room, inst->Inst, &overhang)) {
			room = EVERYWHERE_ROOM;
			if (DebugFlags & DEBUG_EVERYWHERE)
				Warningf("phLevelSimple:AttachStatic - object put into EVERYWHERE_ROOM");
		}
	}
	Rooms[room].AddStatic(inst, Static, room);
	NumStatic++;
}

// 0x0058CF60
int phLevelSimple::AddFixedObject(phInst *inst)
{
	phLevelInst *fixed = GetFreeFixed();
	if (fixed) {
		unsigned short levelIndex = GetFreeIndex();
		fixed->Inst = inst;
		inst->LevelIndex = levelIndex;
		States[levelIndex] = STATE_FIXED;
		Indices[levelIndex] = (unsigned short)(fixed - Fixed);
		AttachFixed(fixed);
		return levelIndex;
	}
	Errorf("phLevelSimple:AddFixedObject - ran out of fixed objects");
	inst->LevelIndex = phInst::NoLevelIndex;
	return phInst::NoLevelIndex;
}

// 0x0058D100
int phLevelSimple::AddStaticObject(phInst *inst, bool canOverhang)
{
	phLevelInst *object = GetFreeStatic();
	if (object) {
		unsigned short levelIndex = GetFreeIndex();
		object->Inst = inst;
		inst->LevelIndex = levelIndex;
		((phInstBreakable *)object->Inst)->StartLevelIndex = levelIndex;
		States[levelIndex] = STATE_STATIC;
		Indices[levelIndex] = (unsigned short)(object - Static);
		AttachStatic(object, canOverhang);
		UpdateRoomOverhang(object->Inst->Archetype->Bound->GetOverhang());
		return levelIndex;
	}
	Errorf("phLevelSimple:AddStaticObject - ran out of static objects");
	inst->LevelIndex = phInst::NoLevelIndex;
	return phInst::NoLevelIndex;
}

// 0x0058D1A0
void phLevelSimple::DisableFixed(phLevelInst *inst)
{
	DetachFixed(inst);
	Rooms[REMOVED_ROOM].AddFixed(inst, Fixed, REMOVED_ROOM);
	NumRemovedFixed++;
}

// 0x0058D210
void phLevelSimple::DisableActive(phLevelCollider *collider)
{
	DetachActive(collider);
	Rooms[REMOVED_ROOM].AddActive(collider, Active, REMOVED_ROOM);
	NumRemovedActive++;
}

// 0x0058D280
void phLevelSimple::DisableAsleep(phLevelCollider *collider)
{
	DetachAsleep(collider);
	Rooms[REMOVED_ROOM].AddActive(collider, Active, REMOVED_ROOM);
	NumRemovedActive++;
}

// 0x0058D2F0
void phLevelSimple::DisableInactive(phLevelInst *inst)
{
	DetachInactive(inst);
	Rooms[REMOVED_ROOM].AddInactive(inst, Inactive, REMOVED_ROOM);
	NumRemovedInactive++;
}

// 0x0058D360
void phLevelSimple::DisableStatic(phLevelInst *inst)
{
	DetachStatic(inst);
	Rooms[REMOVED_ROOM].AddStatic(inst, Static, REMOVED_ROOM);
	NumRemovedStatic++;
}

// 0x0058D3D0
void phLevelSimple::DisableObject(int levelIndex)
{
	switch (States[levelIndex]) {
	case STATE_ACTIVE:
		DisableActive(&Active[Indices[levelIndex]]);
		break;
	case STATE_ASLEEP:
		DisableAsleep(&Active[Indices[levelIndex]]);
		break;
	case STATE_INACTIVE:
		DisableInactive(&Inactive[Indices[levelIndex]]);
		break;
	case STATE_STATIC:
		DisableStatic(&Static[Indices[levelIndex]]);
		break;
	case STATE_FIXED:
		DisableFixed(&Fixed[Indices[levelIndex]]);
		break;
	case STATE_NONEXISTANT:
		Quitf("phLevelSimple:DisableObject - States[%d] == STATE_NONEXISTANT", levelIndex);
		break;
	}
}

// 0x0058DF20
void phLevelSimple::DisableStatic(int index)
{
	DisableStatic(&Static[index]);
}

// 0x0058D650
void phLevelSimple::UpdateActive(phLevelCollider *collider)
{
	if (CalcRoomIndex(collider->Collider->GetMatrix().d) != collider->Room) {
		DetachActive(collider);
		AttachActive(collider);
	}
}

// 0x0058D690
void phLevelSimple::UpdateInactive(phLevelInst *inst)
{
	if (CalcRoomIndex(inst->Inst->GetPosition()) != inst->Room) {
		DetachInactive(inst);
		AttachInactive(inst);
	}
}

// 0x0058D6D0
void phLevelSimple::UpdateStatic(phLevelInst *inst)
{
	if (inst->Room != REMOVED_ROOM && CalcRoomIndex(inst) != inst->Room) {
		DetachStatic(inst);
		AttachStatic(inst, false);
	}
}

// 0x0058D710
void phLevelSimple::UpdateFixed(phLevelInst *inst)
{
	DetachFixed(inst);
	AttachFixed(inst);
}

// 0x0058D730
void phLevelSimple::UpdateObject(int levelIndex)
{
	if (levelIndex >= 0 && levelIndex < MaxObjects) {
		switch (States[levelIndex]) {
		case STATE_ACTIVE:
			UpdateActive(&Active[Indices[levelIndex]]);
			break;
		case STATE_INACTIVE:
			UpdateInactive(&Inactive[Indices[levelIndex]]);
			break;
		case STATE_FIXED:
			UpdateFixed(&Fixed[Indices[levelIndex]]);
			break;
		case STATE_STATIC:
			UpdateStatic(&Static[Indices[levelIndex]]);
			break;
		}
	}
}

// 0x0058DFD0
void phLevelSimple::UpdateActive(int index)
{
	UpdateActive(&Active[index]);
}

// 0x0058DFF0
void phLevelSimple::UpdateStatic(int index)
{
	UpdateStatic(&Static[index]);
}

// 0x0058E010
void phLevelSimple::UpdateFixed(int index)
{
	UpdateFixed(&Fixed[index]);
}

// 0x0058DF40
void phLevelSimple::UpdateAllActive()
{
	for (int i = EVERYWHERE_ROOM; i < NumRooms; i++) {
		phLevelCollider *next;
		for (phLevelCollider *collider = Rooms[i].GetFirstActive(Active); collider; collider = next) {
			next = collider->GetNext(Active);
			UpdateActive(collider);
		}
	}
}

// 0x0058DDC0
void phLevelSimple::ReleaseActive(phLevelCollider *collider)
{
	if (collider->InactiveInst)
		ReleaseInactive(collider->InactiveInst);
	collider->Collider = &collider->OwnCollider;
	collider->StaysAwake = false;
	collider->IsToDeactivate = false;
	collider->InactiveInst = 0;
	collider->Room = phLevelRoom::EMPTY;
	Rooms[FREE_ROOM].AddActive(collider, Active, FREE_ROOM);
}

// 0x0058DE40
int phLevelSimple::AddActiveObject(phCollider *collider, bool disabled)
{
	phLevelCollider *object = GetFreeActive();
	if (object) {
		unsigned short levelIndex = GetFreeIndex();
		collider->LevelIndex = levelIndex;
		if (collider->Inst)
			collider->Inst->LevelIndex = levelIndex;
		object->Collider = collider;
		object->StaysAwake = true;
		object->IsToDeactivate = false;
		phLevelInst *inactive = GetFreeInactive();
		inactive->Inst = object->Collider->Inst;
		object->InactiveInst = inactive;
		if (disabled) {
			DisableActive(object);
			States[levelIndex] = STATE_ACTIVE;
			Indices[levelIndex] = (unsigned short)(object - Active);
		} else {
			UpdateRoomOverhang(object->Collider->Inst->Archetype->Bound->GetOverhang());
			AttachActive(object);
		}
		return levelIndex;
	}
	Errorf("phLevelSimple:AddActiveObject(phCollider) - ran out of active objects");
	collider->LevelIndex = phInst::NoLevelIndex;
	return phInst::NoLevelIndex;
}

// 0x0058E030
bool phLevelSimple::DeactivateActive(int index)
{
	phLevelCollider *collider = &Active[index];
	if (IsUpdating) {
		if (!collider->StaysAwake) {
			collider->IsToDeactivate = true;
			return true;
		}
		return false;
	}
	DetachActive(collider);
	phLevelInst *inst = collider->InactiveInst;
	collider->InactiveInst = 0;
	AttachInactive(inst);
	States[inst->Inst->LevelIndex] = STATE_INACTIVE;
	Indices[inst->Inst->LevelIndex] = (unsigned short)(inst - Inactive);
	ReleaseActive(collider);
	return true;
}


// 0x0058E0F0
void phLevelSimple::Init()
{
	phLevel::Init();
	AllocRooms();
	MaxObjects = MaxFixed + MaxStatic + MaxInactive + MaxActive;
	States = NEW unsigned char[MaxObjects];
	Indices = NEW unsigned short[MaxObjects];
	FreeIndices = NEW unsigned short[MaxObjects];

	Fixed = NEW phLevelInst[MaxFixed];
	Static = NEW phLevelInst[MaxStatic];
	Inactive = NEW phLevelInst[MaxInactive];
	Active = NEW phLevelCollider[MaxActive];
	Moving = NEW unsigned short[MaxActive];
	IsMoving = NEW unsigned char[(MaxActive + 7) / 8];

	int i;
	for (i = 0; i < MaxObjects; i++) {
		FreeIndices[i] = (unsigned short)i;
		States[i] = STATE_NONEXISTANT;
		Indices[i] = 0xffff;
	}
	NumObjects = 0;
	for (i = 0; i < MaxFixed; i++)
		ReleaseFixed(&Fixed[i]);
	NumFixed = 0;
	for (i = 0; i < MaxStatic; i++)
		ReleaseStatic(&Static[i]);
	NumStatic = 0;
	for (i = 0; i < MaxInactive; i++)
		ReleaseInactive(&Inactive[i]);
	NumInactive = 0;
	for (i = 0; i < MaxActive; i++)
		ReleaseActive(&Active[i]);
	NumActive = 0;
	NumAsleep = 0;
	NumMoving = 0;
	memset(IsMoving, 0, (MaxActive + 7) >> 3);
	NumRemovedActive = 0;
	NumRemovedInactive = 0;
	NumRemovedStatic = 0;
	NumRemovedFixed = 0;
	Unknown9C[0] = 0;
	Unknown9C[1] = 0;
	Unknown9C[2] = 0;
	Unknown9C[3] = 0;
	Unknown9C[4] = 0;
	Unknown9C[5] = 0;
	Unknown9C[6] = 0;
	Unknown9C[7] = 0;
	IsInitialized = true;
}

// 0x0058E4B0
void phLevelSimple::PutBack(int index, int startIndex)
{
	phLevelInst *object = &Static[Indices[startIndex]];
	if (index != startIndex) {
		switch (States[index]) {
		case STATE_ACTIVE: {
			phLevelCollider *collider = &Active[Indices[index]];
			collider->Collider->LevelIndex = phInst::NoLevelIndex;
			DetachActive(collider);
			ReleaseActive(collider);
			break;
		}
		case STATE_ASLEEP: {
			phLevelCollider *collider = &Active[Indices[index]];
			collider->Collider->LevelIndex = phInst::NoLevelIndex;
			DetachAsleep(collider);
			ReleaseActive(collider);
			break;
		}
		case STATE_INACTIVE: {
			phLevelInst *inst = &Inactive[Indices[index]];
			DetachInactive(inst);
			ReleaseInactive(inst);
			break;
		}
		default:
			Quitf("phLevelSimple:Reset() - bad static broken state");
			break;
		}
		object->Inst->LevelIndex = ((phInstBreakable *)object->Inst)->StartLevelIndex;
		States[index] = STATE_NONEXISTANT;
		Indices[index] = 0xffff;
		ReleaseIndex((unsigned short)index);
	}
	DetachStatic(object);
	AttachStatic(object, false);
}

// 0x0058B880
bool phLevelSimple::TestSphere(const Vector3 &center, float radius, phIntersection *intersection, const phInst *ignore, int includeFlags)
{
	bool isHit = false;
	const Matrix34 *hitMatrix = 0;
	CullRoomsSphere(center, radius);
	int isFixed = includeFlags & CULL_FIXED;
	int isInactive = includeFlags & CULL_INACTIVE;
	int isActive = includeFlags & CULL_ACTIVE;
	int isStatic = includeFlags & CULL_STATIC;
	intersection->Depth = -0.1f;
	intersection->Inst = 0;
	Vector3 local, position, normal;
	float depth;
	const phArchetype *archetype;
	for (int i = 0; i < NumCulledRooms; i++) {
		int room = CulledRooms[i];
		if (isFixed) {
			for (phLevelInst *entry = Rooms[room].GetFirstFixed(Fixed); entry; entry = entry->GetNext(Fixed)) {
				phInst *inst = entry->Inst;
				if (inst != ignore && (inst->Archetype->TypeFlags & includeFlags)) {
					if (IsInSphere(center, radius, inst, inst->Matrix, includeFlags)) {
						const Matrix34 &matrix = inst->Matrix;
						const phBound *bound = inst->Archetype->Bound;
						matrix.UnTransform(center, local);
						if (bound->TestSphere(local, radius, position, normal, depth) && depth > intersection->Depth) {
							intersection->Inst = inst;
							intersection->Part = 0;
							intersection->Index = 0;
							intersection->Position = position;
							intersection->Normal = normal;
							intersection->Depth = depth;
							isHit = true;
							hitMatrix = &matrix;
						}
					}
				}
			}
		}
		if (isActive) {
			for (phLevelCollider *entry = Rooms[room].GetFirstActive(Active); entry; entry = entry->GetNext(Active)) {
				phCollider *collider = entry->Collider;
				archetype = collider->Inst->Archetype;
				if (collider->Inst != ignore && (archetype->TypeFlags & includeFlags)) {
					if (IsInSphere(center, radius, collider->Inst, collider->GetMatrix(), includeFlags)) {
						const Matrix34 &matrix = collider->GetMatrix();
						const phBound *bound = archetype->Bound;
						matrix.UnTransform(center, local);
						if (bound->TestSphere(local, radius, position, normal, depth) && depth > intersection->Depth) {
							intersection->Inst = collider->Inst;
							intersection->Part = 0;
							intersection->Index = 0;
							intersection->Position = position;
							intersection->Normal = normal;
							intersection->Depth = depth;
							isHit = true;
							hitMatrix = &matrix;
						}
					}
				}
			}
		}
		if (isInactive) {
			for (phLevelInst *entry = Rooms[room].GetFirstInactive(Inactive); entry; entry = entry->GetNext(Inactive)) {
				phInst *inst = entry->Inst;
				archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					if (IsInSphere(center, radius, inst, inst->Matrix, includeFlags)) {
						const Matrix34 &matrix = inst->Matrix;
						const phBound *bound = archetype->Bound;
						matrix.UnTransform(center, local);
						if (bound->TestSphere(local, radius, position, normal, depth) && depth > intersection->Depth) {
							intersection->Inst = inst;
							intersection->Part = 0;
							intersection->Index = 0;
							intersection->Position = position;
							intersection->Normal = normal;
							intersection->Depth = depth;
							isHit = true;
							hitMatrix = &matrix;
						}
					}
				}
			}
		}
		if (isStatic) {
			for (phLevelInst *entry = Rooms[room].GetFirstStatic(Static); entry; entry = entry->GetNext(Static)) {
				phInst *inst = entry->Inst;
				archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					if (IsInSphere(center, radius, inst, inst->Matrix, includeFlags)) {
						const Matrix34 &matrix = inst->Matrix;
						const phBound *bound = archetype->Bound;
						matrix.UnTransform(center, local);
						if (bound->TestSphere(local, radius, position, normal, depth) && depth > intersection->Depth) {
							intersection->Inst = inst;
							intersection->Part = 0;
							intersection->Index = 0;
							intersection->Position = position;
							intersection->Normal = normal;
							intersection->Depth = depth;
							isHit = true;
							hitMatrix = &matrix;
						}
					}
				}
			}
		}
	}
	if (isHit)
		intersection->Transform(*hitMatrix);
	return isHit;
}

// 0x0058CA10
void phLevelSimple::Shutdown()
{
	phLevel::Shutdown();
	if (IsInitialized) {
		FreeRooms();
		delete[] States;
		States = 0;
		delete[] Indices;
		Indices = 0;
		delete[] FreeIndices;
		FreeIndices = 0;
		delete[] Fixed;
		Fixed = 0;
		delete[] Static;
		Static = 0;
		delete[] Inactive;
		Inactive = 0;
		delete[] Active;
		Active = 0;
		delete[] Moving;
		Moving = 0;
		delete[] IsMoving;
		IsMoving = 0;
	}
	IsInitialized = false;
}

// 0x00587880
void phLevelSimple::InitRooms(const Vector3 &worldMin, const Vector3 &worldMax, float roomSize)
{
	RoomSize = roomSize;
	InvRoomSize = 1.0f / RoomSize;
	MinRoomX = (short)floor(worldMin.x * InvRoomSize);
	MaxRoomX = (short)ceil(worldMax.x * InvRoomSize);
	MinRoomZ = (short)floor(worldMin.z * InvRoomSize);
	MaxRoomZ = (short)ceil(worldMax.z * InvRoomSize);
	WorldMin.x = MinRoomX * RoomSize;
	WorldMax.x = MaxRoomX * RoomSize;
	WorldMin.z = MinRoomZ * RoomSize;
	WorldMax.z = MaxRoomZ * RoomSize;
	WorldMin.y = worldMin.y;
	WorldMax.y = worldMax.y;
	if (WorldMax.y < WorldMin.y)
		Warningf("phLevelSimple:InitRooms - WorldMax.y < WorldMin.y.  No problem, only x and z are used for phLevelSimple");
}

// 0x00587EB0
void phLevelSimple::NotifyInstChange(int levelIndex)
{
	switch (States[levelIndex]) {
	case STATE_ACTIVE:
	case STATE_ASLEEP: {
		phLevelCollider *collider = &Active[Indices[levelIndex]];
		collider->InactiveInst->Inst = collider->Collider->Inst;
		collider->Collider->Inst->LevelIndex = (unsigned short)levelIndex;
		UpdateRoomOverhang(collider->Collider->Inst->Archetype->Bound->GetOverhang());
		break;
	}
	case STATE_INACTIVE:
	case STATE_FIXED:
	case STATE_STATIC:
		Warningf("phLevelSimple:NotifyInstChange - no-op on non-colliders");
		break;
	}
}

// 0x00587F50
int phLevelSimple::GetNextActive()
{
	if (ActiveCursor == 0xffff)
		ActiveCursor = 0;
	else
		ActiveCursor++;
	if (ActiveCursor >= NumMoving)
		return 0xffff;
	while (Active[Moving[ActiveCursor]].Room < EVERYWHERE_ROOM) {
		ClearMoved(Moving[ActiveCursor]);
		NumMoving--;
		if (ActiveCursor == NumMoving)
			return 0xffff;
		Moving[ActiveCursor] = Moving[NumMoving];
	}
	if (IsUpdating) {
		int index = Moving[ActiveCursor];
		if (States[Active[index].Collider->LevelIndex] != STATE_ACTIVE)
			return GetNextActive();
		return index;
	}
	return Moving[ActiveCursor];
}

// 0x005880F0
bool phLevelSimple::IsInSphere(const Vector3 &center, float radius, const phInst *inst, const Matrix34 &matrix, int includeFlags) const
{
	const phArchetype *archetype = inst->Archetype;
	if ((includeFlags & archetype->TypeFlags) && (archetype->IncludeFlags & 2)) {
		const phBound *bound = archetype->Bound;
		Vector3 position;
		bound->GetWorldOffset(matrix, position);
		float x = center.x - position.x;
		float y = center.y - position.y;
		float z = center.z - position.z;
		float distance = bound->GetRadius() + radius;
		if (z * z + y * y + x * x < distance * distance)
			return true;
	}
	return false;
}

// 0x00588180
bool phLevelSimple::IsInCircle(const Vector3 &center, float radius, const phInst *inst, const Matrix34 &matrix, int includeFlags) const
{
	const phArchetype *archetype = inst->Archetype;
	if ((includeFlags & archetype->TypeFlags) && (archetype->IncludeFlags & 2)) {
		const phBound *bound = archetype->Bound;
		Vector3 position;
		bound->GetWorldOffset(matrix, position);
		float x = center.x - position.x;
		float z = center.z - position.z;
		float distance = bound->GetRadius() + radius;
		if (x * x + z * z < distance * distance)
			return true;
	}
	return false;
}

// 0x0058A190
bool phLevelSimple::ActivateAll()
{
	for (int i = EVERYWHERE_ROOM; i < NumRooms; i++) {
		phLevelInst *next;
		phLevelInst *inst;
		for (inst = Rooms[i].GetFirstStatic(Static); inst; inst = next) {
			next = inst->GetNext(Static);
			ActivateStatic(inst - Static);
		}
		// the original never moves on to the next one either
		inst = Rooms[i].GetFirstInactive(Inactive);
		while (inst)
			ActivateInactive(inst - Inactive);
	}
	return true;
}

// 0x0058B260
bool phLevelSimple::TestSegments(int count, const phSegment *const *segments, const Vector3 *center, float radius, const Matrix34 *matrix,
	phIntersection *const *intersections, const phInst *ignore, int includeFlags)
{
	if (radius < 0.0f)
		return phLevel::TestSegments(count, segments, center, radius, matrix, intersections, ignore, includeFlags);
	const Matrix34 *matrices[MaxSegments];
	unsigned short hits[MaxSegments];
	int i;
	for (i = 0; i < count; i++) {
		matrices[i] = 0;
		intersections[i]->Inst = 0;
		intersections[i]->Distance = 2.0f;
	}
	phSegmentGroup group(count, segments, ORIGIN, 0, *center, radius, *matrix, intersections, hits);
	CullRoomsSphere(group.Center, group.Radius);
	int isFixed = includeFlags & CULL_FIXED;
	int isInactive = includeFlags & CULL_INACTIVE;
	int isActive = includeFlags & CULL_ACTIVE;
	int isStatic = includeFlags & CULL_STATIC;
	for (i = 0; i < NumCulledRooms; i++) {
		int room = CulledRooms[i];
		if (isFixed) {
			for (phLevelInst *entry = Rooms[room].GetFirstFixed(Fixed); entry; entry = entry->GetNext(Fixed)) {
				phInst *inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				const Matrix34 &instMatrix = inst->Matrix;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					bound->GetWorldOffset(instMatrix, group.BoundCenter);
					group.BoundMatrix = &instMatrix;
					if (IsInSphere(group.Center, group.Radius, inst, instMatrix, includeFlags) && bound->TestSegments(group)) {
						for (int j = 0; j < group.NumHits; j++) {
							int hit = hits[j];
							matrices[hit] = &instMatrix;
							intersections[hit]->Inst = inst;
						}
					}
				}
			}
		}
		if (isActive) {
			for (phLevelCollider *entry = Rooms[room].GetFirstActive(Active); entry; entry = entry->GetNext(Active)) {
				phInst *inst = entry->Collider->Inst;
				const phArchetype *archetype = inst->Archetype;
				const Matrix34 &instMatrix = *entry->Collider->Matrix;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					bound->GetWorldOffset(instMatrix, group.BoundCenter);
					group.BoundMatrix = &instMatrix;
					if (IsInSphere(group.Center, group.Radius, inst, instMatrix, includeFlags) && bound->TestSegments(group)) {
						for (int j = 0; j < group.NumHits; j++) {
							int hit = hits[j];
							matrices[hit] = &instMatrix;
							intersections[hit]->Inst = inst;
						}
					}
				}
			}
		}
		if (isInactive) {
			for (phLevelInst *entry = Rooms[room].GetFirstInactive(Inactive); entry; entry = entry->GetNext(Inactive)) {
				phInst *inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				const Matrix34 &instMatrix = inst->Matrix;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					bound->GetWorldOffset(instMatrix, group.BoundCenter);
					group.BoundMatrix = &instMatrix;
					if (IsInSphere(group.Center, group.Radius, inst, instMatrix, includeFlags) && bound->TestSegments(group)) {
						for (int j = 0; j < group.NumHits; j++) {
							int hit = hits[j];
							matrices[hit] = &instMatrix;
							intersections[hit]->Inst = inst;
						}
					}
				}
			}
		}
		if (isStatic) {
			for (phLevelInst *entry = Rooms[room].GetFirstStatic(Static); entry; entry = entry->GetNext(Static)) {
				phInst *inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				const Matrix34 &instMatrix = inst->Matrix;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					bound->GetWorldOffset(instMatrix, group.BoundCenter);
					group.BoundMatrix = &instMatrix;
					if (IsInSphere(group.Center, group.Radius, inst, instMatrix, includeFlags) && bound->TestSegments(group)) {
						for (int j = 0; j < group.NumHits; j++) {
							int hit = hits[j];
							matrices[hit] = &instMatrix;
							intersections[hit]->Inst = inst;
						}
					}
				}
			}
		}
	}
	bool isHit = false;
	for (i = 0; i < count; i++) {
		if (matrices[i]) {
			intersections[i]->Transform(*matrices[i]);
			isHit = true;
		}
	}
	return isHit;
}

// 0x0058DA80
void phLevelSimple::Reset()
{
	phLevelInst *inst;
	phLevelInst *nextInst;
	for (inst = Rooms[REMOVED_ROOM].GetFirstStatic(Static); inst; inst = nextInst) {
		nextInst = inst->GetNext(Static);
		static_cast<phInstBreakable *>(inst->Inst)->PutBack(this);
	}
	phLevelCollider *collider;
	phLevelCollider *nextCollider;
	int i;
	for (i = REMOVED_ROOM; i < NumRooms; i++) {
		for (inst = Rooms[i].GetFirstFixed(Fixed); inst; inst = nextInst) {
			nextInst = inst->GetNext(Fixed);
			if (inst->Inst && (inst->Inst->Flags & phInst::NOT_PERMANENT))
				DeleteObject(inst->Inst->LevelIndex);
		}
		for (inst = Rooms[i].GetFirstStatic(Static); inst; inst = nextInst) {
			nextInst = inst->GetNext(Static);
			if (inst->Inst && (inst->Inst->Flags & phInst::NOT_PERMANENT))
				DeleteObject(inst->Inst->LevelIndex);
		}
		for (inst = Rooms[i].GetFirstInactive(Inactive); inst; inst = nextInst) {
			nextInst = inst->GetNext(Inactive);
			if (inst->Inst && (inst->Inst->Flags & phInst::NOT_PERMANENT))
				DeleteObject(inst->Inst->LevelIndex);
		}
		for (collider = Rooms[i].GetFirstActive(Active); collider; collider = nextCollider) {
			nextCollider = collider->GetNext(Active);
			if (collider->Collider && collider->Collider->Inst && (collider->Collider->Inst->Flags & phInst::NOT_PERMANENT))
				DeleteObject(collider->Collider->LevelIndex);
		}
		for (collider = Rooms[i].GetFirstAsleep(Active); collider; collider = nextCollider) {
			nextCollider = collider->GetNext(Active);
			if (collider->Collider && collider->Collider->Inst && (collider->Collider->Inst->Flags & phInst::NOT_PERMANENT))
				DeleteObject(collider->Collider->LevelIndex);
		}
	}
	NumMoving = 0;
	memset(IsMoving, 0, (MaxActive + 7) >> 3);
	for (i = EVERYWHERE_ROOM; i < NumRooms; i++) {
		for (collider = Rooms[i].GetFirstActive(Active); collider; collider = nextCollider) {
			nextCollider = collider->GetNext(Active);
			DetachActive(collider);
			AttachActive(collider);
		}
	}
	SortRooms();
	ResetCullRoom();
}

// 0x0058D4A0
bool phLevelSimple::EnableObject(int levelIndex, int)
{
	switch (States[levelIndex]) {
	case STATE_ACTIVE: {
		phLevelCollider *collider = &Active[Indices[levelIndex]];
		DetachActive(collider);
		AttachActive(collider);
		break;
	}
	case STATE_ASLEEP: {
		phLevelCollider *collider = &Active[Indices[levelIndex]];
		DetachAsleep(collider);
		AttachActive(collider);
		break;
	}
	case STATE_INACTIVE: {
		phLevelInst *inst = &Inactive[Indices[levelIndex]];
		DetachInactive(inst);
		AttachInactive(inst);
		break;
	}
	case STATE_STATIC: {
		phLevelInst *inst = &Static[Indices[levelIndex]];
		inst->Inst->LevelIndex = ((phInstBreakable *)inst->Inst)->StartLevelIndex;
		DetachStatic(inst);
		AttachStatic(inst, false);
		break;
	}
	case STATE_FIXED: {
		phLevelInst *inst = &Fixed[Indices[levelIndex]];
		DetachFixed(inst);
		AttachFixed(inst);
		break;
	}
	}
	return true;
}

// 0x0058D5B0
void phLevelSimple::MoveActive(int levelIndex, const Matrix34 &matrix)
{
	if (levelIndex >= 0 && levelIndex < MaxObjects && (States[levelIndex] == STATE_ACTIVE || States[levelIndex] == STATE_ASLEEP)) {
		phLevelCollider *collider = &Active[Indices[levelIndex]];
		DetachActive(collider);
		collider->Collider->InertialCS->Reset();
		collider->Collider->Inst->Matrix = matrix;
		collider->Collider->Init(collider->Collider->Inst, collider->Collider->InertialCS, collider->Collider->Sleep);
		collider->Collider->Reset();
		if (collider->Collider->Sleep)
			collider->Collider->Sleep->Init(collider->Collider->InertialCS);
		AttachActive(collider);
	}
}

// 0x0058CFE0
int phLevelSimple::AddActiveObject(phInst *inst, bool staysAwake)
{
	phLevelCollider *collider = GetFreeActive();
	if (collider) {
		unsigned short levelIndex = GetFreeIndex();
		inst->LevelIndex = levelIndex;
		collider->Collider = &collider->OwnCollider;
		collider->Collider->LevelIndex = levelIndex;
		const phArchetype *archetype = inst->Archetype;
		phInertialCS *ics = &collider->OwnInertialCS;
		ics->Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
		ics->Reset();
		phLevelInst *inactive = GetFreeInactive();
		inactive->Inst = inst;
		collider->InactiveInst = inactive;
		collider->Collider->Init(inactive->Inst, ics, &collider->OwnSleep);
		collider->OwnSleep.Init(ics);
		collider->StaysAwake = staysAwake;
		collider->IsToDeactivate = false;
		AttachActive(collider);
		collider->Collider->Inst->Activated(this);
		UpdateRoomOverhang(inst->Archetype->Bound->GetOverhang());
		return levelIndex;
	}
	Errorf("phLevelSimple:AddActiveObject(phInst) - ran out of active objects");
	inst->LevelIndex = phInst::NoLevelIndex;
	return phInst::NoLevelIndex;
}

// 0x0058D7D0
phCollider *phLevelSimple::ActivateInactive(int index)
{
	phLevelCollider *collider = GetFreeActive();
	if (collider) {
		phLevelInst *inst = &Inactive[index];
		DetachInactive(inst);
		collider->InactiveInst = inst;
		collider->Collider = &collider->OwnCollider;
		collider->Collider->LevelIndex = inst->Inst->LevelIndex;
		const phArchetype *archetype = inst->Inst->Archetype;
		phInertialCS *ics = &collider->OwnInertialCS;
		ics->Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
		ics->Freeze();
		collider->Collider->Init(inst->Inst, ics, &collider->OwnSleep);
		collider->Collider->MaxMove = 0.0f;
		collider->Collider->IsSlow = true;
		collider->OwnSleep.Init(ics);
		collider->StaysAwake = false;
		collider->IsToDeactivate = false;
		AttachActive(collider);
		collider->Collider->Inst->Activated(this);
		return collider->Collider;
	}
	return 0;
}

// 0x0058D8C0
phCollider *phLevelSimple::ActivateStatic(int index)
{
	unsigned short levelIndex = GetFreeIndex();
	phLevelCollider *collider = GetFreeActive();
	if (collider) {
		phLevelInst *object = &Static[index];
		object->Inst->LevelIndex = levelIndex;
		DisableStatic(object);
		phLevelInst *inst = GetFreeInactive();
		inst->Inst = object->Inst;
		collider->InactiveInst = inst;
		collider->Collider = &collider->OwnCollider;
		collider->Collider->LevelIndex = levelIndex;
		const phArchetype *archetype = inst->Inst->Archetype;
		phInertialCS *ics = &collider->OwnInertialCS;
		ics->Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
		ics->Freeze();
		collider->Collider->Init(inst->Inst, ics, &collider->OwnSleep);
		collider->Collider->MaxMove = 0.0f;
		collider->Collider->IsSlow = true;
		collider->OwnSleep.Init(ics);
		collider->StaysAwake = false;
		collider->IsToDeactivate = false;
		States[levelIndex] = STATE_ACTIVE;
		Indices[levelIndex] = (unsigned short)(collider - Active);
		AttachActive(collider);
		collider->Collider->Inst->Activated(this);
		return collider->Collider;
	}
	return 0;
}

// 0x0058E5A0
void phLevelSimple::DeleteObject(int levelIndex)
{
	RemoveFromCull(levelIndex);
	phCollider *collider = 0;
	phInst *inst = 0;
	switch (States[levelIndex]) {
	case STATE_ACTIVE: {
		phLevelCollider *object = &Active[Indices[levelIndex]];
		collider = object->Collider;
		inst = collider->Inst;
		DetachActive(object);
		ReleaseActive(object);
		break;
	}
	case STATE_ASLEEP: {
		phLevelCollider *object = &Active[Indices[levelIndex]];
		collider = object->Collider;
		inst = collider->Inst;
		DetachAsleep(object);
		ReleaseActive(object);
		break;
	}
	case STATE_INACTIVE: {
		phLevelInst *object = &Inactive[Indices[levelIndex]];
		inst = object->Inst;
		DetachInactive(object);
		ReleaseInactive(object);
		break;
	}
	case STATE_STATIC: {
		phLevelInst *object = &Static[Indices[levelIndex]];
		inst = object->Inst;
		DetachStatic(object);
		ReleaseStatic(object);
		break;
	}
	case STATE_FIXED: {
		phLevelInst *object = &Fixed[Indices[levelIndex]];
		inst = object->Inst;
		DetachFixed(object);
		ReleaseFixed(object);
		break;
	}
	}
	Indices[levelIndex] = phInst::NoLevelIndex;
	States[levelIndex] = STATE_NONEXISTANT;
	if (collider)
		collider->LevelIndex = phInst::NoLevelIndex;
	if (inst) {
		if (inst->IsBreakable()) {
			phInstBreakable *breakable = (phInstBreakable *)inst;
			if (breakable->StartLevelIndex != phInst::NoLevelIndex)
				breakable->StartLevelIndex = phInst::NoLevelIndex;
		}
		inst->LevelIndex = phInst::NoLevelIndex;
	}
	ReleaseIndex((unsigned short)levelIndex);
}

// 0x005C3560
void phLevelSimple::Virtual04()
{
}

// 0x00563260
void phLevelSimple::Virtual54(int, int)
{
}

// 0x00563260
void phLevelSimple::Virtual58(int, int)
{
}

// 0x004BD000
bool phLevelSimple::VirtualA4()
{
	return false;
}

// 0x005C3560
void phLevelSimple::VirtualC4()
{
}
