// Names: crSkeleton in OpenMM2, code/midtown2/cr/crskeleton.h (GPL-3.0): Init, Update and Attach. The rest is ours.
#ifndef CRANIMATION_SKELETON_H
#define CRANIMATION_SKELETON_H

#include "cranimation/bone.h"
#include "vector/matrix34.h"

class Matrix44;
class crSkeletonData;

class crSkeleton {
public:
	crSkeleton(int count, bool keepPrevious);
	virtual ~crSkeleton();
	virtual void Update();

	void Init(const crSkeletonData &data, const Matrix34 *root);
	void Attach(Matrix34 *matrices) const;
	void Attach(Matrix44 *matrices) const;
	void SwapBuffers();
	void Reset();

	const crSkeletonData *Data;          // +0x04
	crBone *Bones;                       // +0x08
	Matrix34 *Globals;                   // +0x0C
	const Matrix34 *Root;                // +0x10
	unsigned char *Parents;              // +0x14, the index of the parent of each bone
	Matrix34 *PreviousGlobals;           // +0x18, or 0
	Vector3 *Offsets;                    // +0x1C, or 0
};

#endif
