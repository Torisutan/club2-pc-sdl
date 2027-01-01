// The file name is ragdolltype.c. All names are ours.
#ifndef CRANIMATION_RAGDOLLTYPE_H
#define CRANIMATION_RAGDOLLTYPE_H

#include <string.h>
#include "ph/archetype.h"
#include "ph/linkedics.h"
#include "vector/matrix34.h"

#include "ph/bound.h"

class crSkeleton;
class crSkeletonData;

// Bones that go with a part, and where they are on it.
class crRagdollBones {
public:
	crRagdollBones();
	~crRagdollBones();

	void Init(int count);
	void Kill()
	{
		delete[] Matrices;
		Matrices = 0;
		delete[] Bones;
		Bones = 0;
	}

	Matrix34 *Matrices;
	int *Bones;
	int Count;
};

struct crRagdollPart {
	crRagdollPart()
	{
		Matrix.Identity();
		Bone = -1;
	}

	Matrix34 Matrix;                     // from the bone to the part
	int Bone;                            // +0x30
	crRagdollBones Bones;                // +0x34
};

// What the ragdolls of one kind of person share.
class crRagdollType {
public:
	enum { NAME_SIZE = 32 };

	crRagdollType();
	~crRagdollType();

	bool Load(const crSkeletonData *skeleton, const char *name);
	void FUN_0057ee00(const crSkeleton &skeleton);       // the bones in the pose for which the parts were made, a guess
	void Unload();
	void SetName(const char *name);
	void AddRef() { RefCount++; }
	void Release();
	phBoundComposite *GetBound() const;
	int GetNumBounds() const { return GetBound()->MaxBounds; }
	bool IsUsed() const { return strcmp(Name, "") != 0; }

	phArchetype *Archetype;              // +0x00
	phLinkedBody Body;                   // +0x04
	const crSkeletonData *Skeleton;      // +0x18
	crRagdollPart *Parts;                // +0x1C
	Matrix34 RootMatrix;                 // +0x20
	int RootBone;                        // +0x50
	crRagdollBones Bones;                // +0x54, those of no part
	char Name[NAME_SIZE];                // +0x60, empty if the type is free
	int RefCount;                        // +0x80

private:
	bool LoadParts();
};

#endif
