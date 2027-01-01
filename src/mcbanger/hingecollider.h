// The name of the file is unknown: it stands after archetype.cpp and has no strings. All names are ours.
#ifndef MCBANGER_HINGECOLLIDER_H
#define MCBANGER_HINGECOLLIDER_H

#include "ph/collider.h"
#include "ph/constrainedics.h"
#include "ph/sleep.h"

// Moves a banger that stays on a hinge.
class mcHingeCollider : public phCollider {
public:
	virtual void Reset();

	Vector3 RestoreAxis;                 // +0x78, in the world
	float StartTime;                     // +0x84
};

// The colliders for the bangers on a hinge. The oldest one gives way to a new one.
class mcHingeColliderMgr {
public:
	enum { MaxColliders = 4 };

	mcHingeColliderMgr();

	mcHingeCollider *Get();
	void Update();
	void Reset();
	int GetNumUsed() const { return NumUsed; }

private:
	mcHingeCollider *Take(int index);
	void Release(int index);

	phSleep Sleeps[MaxColliders];        // +0x000
	phConstrainedICS InertialCSs[MaxColliders];	// +0x130
	mcHingeCollider Colliders[MaxColliders];	// +0x8D0
	int NumUsed;                         // +0xAF0
	bool Used[MaxColliders];             // +0xAF4
};

extern mcHingeColliderMgr HINGECOLLIDERMGR;	// 0x006968B8

#endif
