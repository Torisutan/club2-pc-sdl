// All names are ours, except phLevel, EVERYWHERE_ROOM, STATE_NONEXISTANT and the file names.
#ifndef PH_LEVEL_H
#define PH_LEVEL_H

#include "ph/collider.h"
#include "ph/inst.h"
#include "ph/sleep.h"
#include "vector/vector3.h"

class phIntersection;
class phMaterial;

class phSegment;

// An instance that does not move, in a list with the others of the same room.
struct phLevelInst {
	enum { NO_INDEX = 0xffff };

	phLevelInst()
	{
		Inst = 0;
		Room = NO_INDEX;
		Next = NO_INDEX;
		Previous = NO_INDEX;
	}

	phLevelInst *GetNext(phLevelInst *array) const { return Next != NO_INDEX ? &array[Next] : 0; }	// not inlined at 0x00479240
	phLevelInst *GetPrevious(phLevelInst *array) const { return Previous != NO_INDEX ? &array[Previous] : 0; }	// 0x005889C0
	void Unlink(phLevelInst *array)
	{
		if (Next != NO_INDEX)
			array[Next].Previous = Previous;
		if (Previous != NO_INDEX)
			array[Previous].Next = Next;
		Next = NO_INDEX;
		Previous = NO_INDEX;
	}
	void InsertBefore(phLevelInst *inst, phLevelInst *array)
	{
		inst->Next = (unsigned short)(this - array);
		inst->Previous = Previous;
		if (Previous != NO_INDEX)
			array[Previous].Next = (unsigned short)(inst - array);
		Previous = (unsigned short)(inst - array);
	}
	phLevelInst *Sort(phLevelInst *list, phLevelInst *array);	// by index
	int GetIndex(const phLevelInst *array) const { return this - array; }
	int SortList(phLevelInst *array) { return Sort(this, array)->GetIndex(array); }	// the new first one

	unsigned short Next;                 // +0x00
	unsigned short Previous;             // +0x02
	unsigned short Room;                 // +0x04
	phInst *Inst;                        // +0x08
};

// The same for a moving instance.
struct phLevelCollider {
	enum { NO_INDEX = 0xffff };

	phLevelCollider()
	{
		Room = NO_INDEX;
		Collider = &OwnCollider;
		StaysAwake = false;
		Unknown07 = false;
		InactiveInst = 0;
		Next = NO_INDEX;
		Previous = NO_INDEX;
	}

	phLevelCollider *GetNext(phLevelCollider *array) const { return Next != NO_INDEX ? &array[Next] : 0; }	// 0x00588970
	phLevelCollider *GetPrevious(phLevelCollider *array) const { return Previous != NO_INDEX ? &array[Previous] : 0; }	// 0x00588990
	void Unlink(phLevelCollider *array)
	{
		if (Next != NO_INDEX)
			array[Next].Previous = Previous;
		if (Previous != NO_INDEX)
			array[Previous].Next = Next;
		Next = NO_INDEX;
		Previous = NO_INDEX;
	}
	void InsertBefore(phLevelCollider *collider, phLevelCollider *array)
	{
		collider->Next = (unsigned short)(this - array);
		collider->Previous = Previous;
		if (Previous != NO_INDEX)
			array[Previous].Next = (unsigned short)(collider - array);
		Previous = (unsigned short)(collider - array);
	}
	phLevelCollider *Sort(phLevelCollider *list, phLevelCollider *array);	// by index
	int GetIndex(const phLevelCollider *array) const { return this - array; }
	int SortList(phLevelCollider *array) { return Sort(this, array)->GetIndex(array); }	// the new first one

	unsigned short Next;                 // +0x00
	unsigned short Previous;             // +0x02
	unsigned short Room;                 // +0x04
	bool StaysAwake;                     // +0x06
	bool Unknown07;                      // +0x07
	phCollider *Collider;                // +0x08
	phCollider OwnCollider;              // +0x0C, for an instance without a collider
	phLevelInst *InactiveInst;           // +0x84, kept to put the instance in when it stops
	phInertialCS OwnInertialCS;          // +0x88
	phSleep OwnSleep;                    // +0x234
};

// All instances, by how they move, and for each of those the ones that the last cull found.
class phLevel {
public:
	enum { STATE_ACTIVE, STATE_INACTIVE, STATE_FIXED, STATE_STATIC, STATE_ASLEEP, STATE_NONEXISTANT };
	enum { MaxCulled = 128 };
	enum { AllTypes = 0x1f };
	enum { CULL_FIXED = 1, CULL_ACTIVE = 2, CULL_INACTIVE = 4, CULL_STATIC = 8 };	// which objects to cull

	phLevel();
	virtual ~phLevel();
	virtual void Virtual04() = 0;
	virtual void Reset() = 0;            // our name
	virtual void Init();
	virtual void Shutdown();
	// The compiler puts overloads in the table in reverse order: the one for a collider is at +0x14.
	virtual int AddActiveObject(phInst *inst, bool staysAwake) = 0;
	virtual int AddActiveObject(phCollider *collider, bool disabled) = 0;
	virtual int AddStaticObject(phInst *inst, bool canOverhang) = 0;
	virtual int AddFixedObject(phInst *inst) = 0;
	virtual void DeleteObject(int levelIndex) = 0;
	virtual void DeleteInst(phInst *inst) = 0;
	virtual void DeleteAll() = 0;
	virtual bool EnableObject(int levelIndex, int) = 0;
	virtual void DisableObject(int levelIndex) = 0;
	virtual void DisableStatic(int index) = 0;
	virtual void MoveActive(int levelIndex, const Matrix34 &matrix) = 0;
	virtual void UpdateAllActive() = 0;
	virtual void UpdateObject(int levelIndex) = 0;
	virtual void UpdateActive(int index) = 0;
	virtual void UpdateStatic(int index) = 0;
	virtual void UpdateFixed(int index) = 0;
	virtual void Virtual54(int, int) = 0;
	virtual void Virtual58(int, int) = 0;
	virtual void NotifyInstChange(int levelIndex) = 0;
	virtual void KeepAwake(int levelIndex) = 0;
	virtual void PutBack(int index, int startIndex) = 0;
	virtual bool IsRemoved(int levelIndex) = 0;
	virtual int GetFirstActive() = 0;
	virtual int GetNextActive() = 0;
	virtual void StartUpdate() = 0;
	virtual void EndUpdate() = 0;
	// Fill the Culled arrays with the objects that touch a sphere, or a circle seen from above; false if there are none. Our names.
	virtual bool CullSphere(const Vector3 &center, float radius, int types) = 0;
	virtual bool CullCircle(const Vector3 &center, float radius, int types) = 0;
	virtual phInst *GetFirstCulled() = 0;
	virtual phInst *GetNextCulled() = 0;
	virtual phCollider *Activate(int levelIndex) = 0;
	virtual phCollider *ActivateStatic(int index) = 0;
	virtual phCollider *ActivateInactive(int index) = 0;
	virtual bool ActivateAll() = 0;
	virtual bool Deactivate(int levelIndex) = 0;
	virtual bool DeactivateActive(int index) = 0;
	virtual bool VirtualA4() = 0;
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection, const phInst *ignore, int includeFlags) = 0;	// our name
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, const phInst *ignore, int includeFlags) = 0;
	virtual bool TestSegments(int count, const phSegment *const *segments, const Vector3 *center, float radius, const Matrix34 *matrix,
		phIntersection *const *intersections, const phInst *ignore, int includeFlags);
	virtual bool TestSphere(const Vector3 &center, float radius, phIntersection *intersection, const phInst *ignore, int includeFlags) = 0;
	virtual bool TestSweptSphere(const Vector3 &start, const Vector3 &end, float radius, phIntersection *intersection,
		const phInst *ignore, int includeFlags, bool) = 0;
	virtual phMaterial *TestSegmentMaterial(const phSegment *segment, phIntersection *intersection, const phInst *ignore, int includeFlags);
	virtual phMaterial *GetMaterial(const phIntersection *intersection);
	virtual void VirtualC4() = 0;

	// Our name. The states are bits here.
	void SetCullSphere(const Vector3 &center, float radius, int types)
	{
		CullCenter.Set(center);
		CullRadius = radius;
		CullTypes = types;
		Unknown58 = 1;
	}

	bool IsNotStatic(int index) const;
	phCollider *GetActiveCollider(int index) const;
	phCollider *GetCollider(int levelIndex) const;
	phInst *GetStaticInst(int index) const;
	phInst *GetCulledFixedInst(int index) const;
	phInst *GetCulledInactiveInst(int index) const;
	phInst *GetCulledStaticInst(int index) const;
	phCollider *GetCulledCollider(int index) const;
	int GetCulledInactive(int index) const;

	bool IsInitialized;                  // +0x04
	bool IsUpdating;                     // +0x05, between StartUpdate and EndUpdate
	unsigned short NumObjects;           // +0x06
	unsigned short MaxObjects;           // +0x08
	unsigned short NumCulled;            // +0x0A, of all kinds together
	unsigned char *States;               // +0x0C, by level index: ACTIVE and so on
	unsigned short *Indices;             // +0x10, by level index: where it is in the array for its state

	// What Cull found is in the Culled arrays, as indices.
	unsigned short MaxFixed;             // +0x14
	unsigned short NumFixed;             // +0x16
	unsigned short MaxCulledFixed;       // +0x18
	unsigned short NumCulledFixed;       // +0x1A
	unsigned short *CulledFixed;         // +0x1C
	phLevelInst *Fixed;                  // +0x20

	unsigned short MaxActive;            // +0x24
	unsigned short NumActive;            // +0x26
	unsigned short NumActiveAtStart;     // +0x28, NumActive at StartUpdate
	unsigned short MaxCulledActive;      // +0x2A
	unsigned short NumCulledActive;      // +0x2C
	unsigned short *CulledActive;        // +0x30
	phLevelCollider *Active;             // +0x34

	unsigned short MaxInactive;          // +0x38
	unsigned short NumInactive;          // +0x3A
	unsigned short MaxCulledInactive;    // +0x3C
	unsigned short NumCulledInactive;    // +0x3E
	unsigned short *CulledInactive;      // +0x40
	phLevelInst *Inactive;               // +0x44

	unsigned short MaxStatic;            // +0x48
	unsigned short NumStatic;            // +0x4A
	unsigned short MaxCulledStatic;      // +0x4C
	unsigned short NumCulledStatic;      // +0x4E
	unsigned short *CulledStatic;        // +0x50
	phLevelInst *Static;                 // +0x54

	int Unknown58;                       // +0x58
	int CullTypes;                       // +0x5C, the type flags of the archetypes to find
	Vector3 CullCenter;                  // +0x60
	float CullRadius;                    // +0x6C
};

// The level of the game. Our name.
extern phLevel *PHLEVEL;

#endif
