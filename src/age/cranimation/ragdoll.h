// The file name is ragdoll.c. The names are ours.
#ifndef CRANIMATION_RAGDOLL_H
#define CRANIMATION_RAGDOLL_H

#include "ph/bound.h"
#include "ph/collider.h"
#include "ph/linkedics.h"
#include "ph/sleep.h"

class crRagdollType;
class crSkeleton;
class phBoundComposite;

// A body that falls.
class crRagdoll {
public:
	crRagdoll();
	~crRagdoll();

	void Init(int maxBounds, int maxLinks, phArchetype *archetype);
	void SetType(crRagdollType *type);
	bool InUse() const { return IsActive; }
	void SetInst(phInst *inst);
	phBoundComposite *GetBound() const;
	int GetNumBounds() const { return GetBound()->MaxBounds; }
	void Activate(crSkeleton *skeleton, phInst *inst, bool keepRoot);	// inst 0: uses the instance that it has. keepRoot: Deactivate puts the root back
	void Deactivate(crSkeleton *skeleton, bool disable);
	void Update(const crSkeleton &skeleton);
	void SaveMatrices();
	void UpdateLinks();

	crRagdollType *Type;                 // +0x00
	phInst *Inst;                        // +0x04
	phCollider Collider;                 // +0x08
	phSleep Sleep;                       // +0x80
	phLinkedICS *InertialCS;             // +0xCC
	phArchetype *Archetype;              // +0xD0
	Matrix34 *Matrices;                  // +0xD4, of each bound
	Matrix34 *LastMatrices;              // +0xD8
	Vector3 RootPosition;                // +0xDC, given back to the skeleton at the end
	bool IsActive;                       // +0xE8
};

#endif
