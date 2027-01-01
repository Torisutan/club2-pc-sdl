// The file name is ragdollmgr.c. crRagdollMgr::AddType is in a message of the exe, the other names are ours.
#ifndef CRANIMATION_RAGDOLLMGR_H
#define CRANIMATION_RAGDOLLMGR_H

#include "cranimation/ragdolltype.h"

class crRagdoll;
class crSkeletonData;
class phArchetypeDamp;
class phInst;

class crRagdollMgr {
public:
	static crRagdollMgr *Create();

	crRagdollMgr();

	void InitTypes(int count);
	void KillTypes();
	crRagdollType *AddType(const char *name, const crSkeletonData *skeleton);
	crRagdollType *GetType(const char *name, const crSkeletonData *skeleton); // adds it if there is a skeleton
	bool ReleaseType(crRagdollType *type);
	bool RemoveType(crRagdollType *type);

	// The arrays can be 0, and the limits are those of the types if they are 0.
	bool Init(int count, bool hasInsts, phInst **insts, phArchetypeDamp **archetypes, int boundCount, int linkCount);
	void Kill();
	crRagdoll *GetFree(crRagdollType *type);

	crRagdollType *Types;                // +0x00
	crRagdoll *Ragdolls;                 // +0x04
	phInst **Insts;                      // +0x08
	phArchetypeDamp **Archetypes;        // +0x0C
	int TypeCount;                       // +0x10
	int RagdollCount;                    // +0x14
};

extern crRagdollMgr *RAGDOLLMGR;

#endif
