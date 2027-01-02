// The names of the room functions of phLevelSimple that have a message in the exe are proven, all others are ours.
#ifndef PH_LEVELSIMPLE_H
#define PH_LEVELSIMPLE_H

#include "ph/level.h"

// The first object of each kind in one room. The objects are linked by their indices.
struct phLevelRoom {
	enum { EMPTY = 0xffff };
	enum { ACTIVE_LIST, INACTIVE_LIST, STATIC_LIST, ASLEEP_LIST, FIXED_LIST, NumLists };

	phLevelRoom();
	~phLevelRoom() {}

	phLevelCollider *GetFirstActive(phLevelCollider *array) const { return First[ACTIVE_LIST] != EMPTY ? &array[First[ACTIVE_LIST]] : 0; }
	phLevelCollider *GetFirstAsleep(phLevelCollider *array) const { return First[ASLEEP_LIST] != EMPTY ? &array[First[ASLEEP_LIST]] : 0; }
	phLevelInst *GetFirstInactive(phLevelInst *array) const { return First[INACTIVE_LIST] != EMPTY ? &array[First[INACTIVE_LIST]] : 0; }
	phLevelInst *GetFirstStatic(phLevelInst *array) const { return First[STATIC_LIST] != EMPTY ? &array[First[STATIC_LIST]] : 0; }
	phLevelInst *GetFirstFixed(phLevelInst *array) const { return First[FIXED_LIST] != EMPTY ? &array[First[FIXED_LIST]] : 0; }

	phLevelCollider *TakeActive(phLevelCollider *array)
	{
		if (First[ACTIVE_LIST] != EMPTY) {
			phLevelCollider *collider = &array[First[ACTIVE_LIST]];
			First[ACTIVE_LIST] = collider->Next;
			collider->Unlink(array);
			return collider;
		}
		return 0;
	}

	phLevelInst *TakeInst(int list, phLevelInst *array)
	{
		if (First[list] != EMPTY) {
			phLevelInst *inst = &array[First[list]];
			First[list] = inst->Next;
			inst->Unlink(array);
			return inst;
		}
		return 0;
	}

	void AddActive(phLevelCollider *collider, phLevelCollider *array, int room)
	{
		if (First[ACTIVE_LIST] != EMPTY)
			array[First[ACTIVE_LIST]].InsertBefore(collider, array);
		collider->Room = (unsigned short)room;
		First[ACTIVE_LIST] = (unsigned short)(collider - array);
	}
	void AddAsleep(phLevelCollider *collider, phLevelCollider *array, int room)
	{
		if (First[ASLEEP_LIST] != EMPTY)
			array[First[ASLEEP_LIST]].InsertBefore(collider, array);
		collider->Room = (unsigned short)room;
		First[ASLEEP_LIST] = (unsigned short)(collider - array);
	}
	void AddInactive(phLevelInst *inst, phLevelInst *array, int room)
	{
		if (First[INACTIVE_LIST] != EMPTY)
			array[First[INACTIVE_LIST]].InsertBefore(inst, array);
		inst->Room = (unsigned short)room;
		First[INACTIVE_LIST] = (unsigned short)(inst - array);
	}
	void AddStatic(phLevelInst *inst, phLevelInst *array, int room)
	{
		if (First[STATIC_LIST] != EMPTY)
			array[First[STATIC_LIST]].InsertBefore(inst, array);
		inst->Room = (unsigned short)room;
		First[STATIC_LIST] = (unsigned short)(inst - array);
	}
	void AddFixed(phLevelInst *inst, phLevelInst *array, int room)
	{
		if (First[FIXED_LIST] != EMPTY)
			array[First[FIXED_LIST]].InsertBefore(inst, array);
		inst->Room = (unsigned short)room;
		First[FIXED_LIST] = (unsigned short)(inst - array);
	}

	void RemoveActive(phLevelCollider *collider, phLevelCollider *array)
	{
		if (First[ACTIVE_LIST] == collider - array)
			First[ACTIVE_LIST] = collider->Next;
		collider->Unlink(array);
		collider->Room = EMPTY;
	}
	void RemoveAsleep(phLevelCollider *collider, phLevelCollider *array)
	{
		if (First[ASLEEP_LIST] == collider - array)
			First[ASLEEP_LIST] = collider->Next;
		collider->Unlink(array);
		collider->Room = EMPTY;
	}
	void RemoveInactive(phLevelInst *inst, phLevelInst *array)
	{
		if (First[INACTIVE_LIST] == inst - array)
			First[INACTIVE_LIST] = inst->Next;
		inst->Unlink(array);
		inst->Room = EMPTY;
	}
	void RemoveStatic(phLevelInst *inst, phLevelInst *array)
	{
		if (First[STATIC_LIST] == inst - array)
			First[STATIC_LIST] = inst->Next;
		inst->Unlink(array);
		inst->Room = EMPTY;
	}
	void RemoveFixed(phLevelInst *inst, phLevelInst *array)
	{
		if (First[FIXED_LIST] == inst - array)
			First[FIXED_LIST] = inst->Next;
		inst->Unlink(array);
		inst->Room = EMPTY;
	}

	unsigned short First[NumLists];      // +0x00, the index of the first object in each list
};

// A level divided into square rooms, seen from above.
class phLevelSimple : public phLevel {
public:
	enum { FREE_ROOM, REMOVED_ROOM, EVERYWHERE_ROOM, NumSpecialRooms };

	phLevelSimple();
	virtual ~phLevelSimple();
	virtual void Init();
	virtual void Shutdown();
	virtual int AddActiveObject(phCollider *collider, bool disabled);
	virtual int AddActiveObject(phInst *inst, bool staysAwake);
	virtual int AddStaticObject(phInst *inst, bool canOverhang);
	virtual int AddFixedObject(phInst *inst);
	virtual void DeleteObject(int levelIndex);
	virtual void DeleteInst(phInst *inst);
	virtual void DeleteAll();
	virtual bool EnableObject(int levelIndex, int);
	virtual void DisableObject(int levelIndex);
	virtual void DisableStatic(int index);
	virtual void MoveActive(int levelIndex, const Matrix34 &matrix);
	virtual void UpdateAllActive();
	virtual void UpdateObject(int levelIndex);
	virtual void UpdateActive(int index);
	virtual void UpdateStatic(int index);
	virtual void UpdateFixed(int index);
	virtual void NotifyInstChange(int levelIndex);
	virtual void KeepAwake(int levelIndex);
	virtual void PutBack(int index, int startIndex);
	virtual bool IsRemoved(int levelIndex);
	virtual int GetFirstActive();
	virtual int GetNextActive();
	virtual void StartUpdate();
	virtual void EndUpdate();
	virtual phInst *GetFirstCulled();                    // 0x00588220
	void ResetCullRoom();
	virtual phInst *GetNextCulled();
	virtual phCollider *Activate(int levelIndex);
	virtual phCollider *ActivateStatic(int index);
	virtual phCollider *ActivateInactive(int index);
	virtual bool ActivateAll();
	virtual bool Deactivate(int levelIndex);
	virtual bool DeactivateActive(int index);
	virtual void Virtual04();
	virtual void Reset();
	virtual void Virtual54(int, int);
	virtual void Virtual58(int, int);
	virtual bool CullSphere(const Vector3 &center, float radius, int types);	// 0x00589730
	virtual bool CullCircle(const Vector3 &center, float radius, int types);	// 0x00589AF0
	virtual bool VirtualA4();
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection, const phInst *ignore, int includeFlags);
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, const phInst *ignore, int includeFlags);
	virtual bool TestSegments(int count, const phSegment *const *segments, const Vector3 *center, float radius, const Matrix34 *matrix,
		phIntersection *const *intersections, const phInst *ignore, int includeFlags);
	virtual bool TestSphere(const Vector3 &center, float radius, phIntersection *intersection, const phInst *ignore, int includeFlags);
	virtual bool TestSweptSphere(const Vector3 &start, const Vector3 &end, float radius, phIntersection *intersection,
		const phInst *ignore, int includeFlags, bool);
	virtual void VirtualC4();

	int CalcRoomIndex(const Vector3 &position) const;
	void InitRooms(const Vector3 &worldMin, const Vector3 &worldMax, float roomSize);
	void SortRooms();                    // puts all lists in the order of the indices
	void UpdateRoomOverhang(float overhang);
	int GetRoom(int levelIndex) const;
	bool FUN_005880f0(const Vector3 &center, float radius, const phInst *inst, const Matrix34 &matrix, int includeFlags) const;
	bool FUN_00588180(const Vector3 &center, float radius, const phInst *inst, const Matrix34 &matrix, int includeFlags) const;	// without the height

private:
	// Find the rooms that something can touch. In the exe their messages name them.
	void CullRoomsSphere(const Vector3 &center, float radius) const;
	void CullRoomsHotdog(const Vector3 &start, const Vector3 &end, float radius) const;
	void CullRoomsSegment(const Vector3 &start, const Vector3 &end) const;
	int GetRoomIndex(int x, int z) const { return x * (MaxRoomZ - MinRoomZ + 1) + z + NumSpecialRooms; }

	void AllocRooms();
	void FreeRooms();
	bool ComputeOverhang(int room, const phInst *inst, float *overhang) const;	// how far it reaches out of the room; true if that is too far
	void FUN_00589eb0(int levelIndex);
	phInst *FUN_00589f80();              // culls the current room

	bool HasMoved(int index) const
	{
		unsigned char bit = (unsigned char)(1 << (index & 7));
		return (IsMoving[index >> 3] & bit) != 0;
	}
	void ClearMoved(int index) { IsMoving[index >> 3] &= ~(1 << (index & 7)); }
	void SetMoved(int index) { IsMoving[index >> 3] |= 1 << (index & 7); }

	unsigned short GetFreeIndex();
	void ReleaseIndex(unsigned short index);

	int CalcRoomIndex(const phLevelInst *inst) const;
	phLevelInst *GetFreeInactive();
	phLevelCollider *GetFreeActive();
	phLevelInst *GetFreeFixed();
	phLevelInst *GetFreeStatic();
	void ReleaseInactive(phLevelInst *inst);
	void ReleaseFixed(phLevelInst *inst);
	void ReleaseStatic(phLevelInst *inst);
	void ReleaseActive(phLevelCollider *collider);

	void DetachAsleep(phLevelCollider *collider);
	void DetachActive(phLevelCollider *collider);
	void DetachInactive(phLevelInst *inst);
	void DetachFixed(phLevelInst *inst);
	void DetachStatic(phLevelInst *inst);

	void AttachActive(phLevelCollider *collider);
	void AttachInactive(phLevelInst *inst);
	void AttachFixed(phLevelInst *inst);
	void AttachStatic(phLevelInst *inst, bool canOverhang);

	void DisableFixed(phLevelInst *inst);
	void DisableActive(phLevelCollider *collider);
	void DisableAsleep(phLevelCollider *collider);
	void DisableInactive(phLevelInst *inst);
	void DisableStatic(phLevelInst *inst);

	void UpdateActive(phLevelCollider *collider);
	void UpdateInactive(phLevelInst *inst);
	void UpdateStatic(phLevelInst *inst);
	void UpdateFixed(phLevelInst *inst);

protected:
	int CullState;                       // +0x70, GetNextCulled goes through the lists of a room in the order of the states
	phLevelCollider *CullCollider;       // +0x74, the last object of that list, or 0
	phLevelInst *CullInactive;           // +0x78
	phLevelInst *CullFixed;              // +0x7C
	phLevelInst *CullStatic;             // +0x80
	unsigned short *FreeIndices;         // +0x84, a stack of level indices
	unsigned short NumAsleep;            // +0x88
	unsigned short NumMoving;            // +0x8A
	unsigned short *Moving;              // +0x8C, indices of the active objects, for GetFirstActive
	unsigned char *IsMoving;             // +0x90, one bit for each active object
	unsigned short NumRemovedActive;     // +0x94
	unsigned short NumRemovedInactive;   // +0x96
	unsigned short NumRemovedStatic;     // +0x98
	unsigned short NumRemovedFixed;      // +0x9A
	unsigned short Unknown9C[8];         // +0x9C
	Vector3 WorldMin;                    // +0xAC
	Vector3 WorldMax;                    // +0xB8
	short MinRoomX;                      // +0xC4
	short MaxRoomX;                      // +0xC6
	short MinRoomZ;                      // +0xC8
	short MaxRoomZ;                      // +0xCA
	float RoomSize;                      // +0xCC
	float InvRoomSize;                   // +0xD0
	float MaxRoomOverhang;               // +0xD4
	unsigned short NumRooms;             // +0xD8
	unsigned short NumWorldRooms;        // +0xDA
	phLevelRoom *Rooms;                  // +0xDC

	unsigned short CullRoomX;            // +0xE0
	unsigned short CullRoomZ;            // +0xE2
	unsigned short MinCullRoomX;         // +0xE4
	unsigned short MaxCullRoomX;         // +0xE6
	unsigned short MaxCullRoomZ;         // +0xE8

	static Vector3 DefaultWorldMin;
	static Vector3 DefaultWorldMax;
};

#endif
