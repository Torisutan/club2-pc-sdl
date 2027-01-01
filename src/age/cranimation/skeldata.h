// Names: crSkeletonData::Load is in a message of the exe. FindBone and InitMirror: OpenMM2,
// code/midtown2/cr/crskeletondata.h (GPL-3.0), and the Midtown Madness 2 linker map. The rest is ours.
#ifndef CRANIMATION_SKELDATA_H
#define CRANIMATION_SKELDATA_H

#include "cranimation/bone.h"

class HashTable;
class Stream;
struct datResource;

class crSkeletonData {
public:
	crSkeletonData();
	crSkeletonData(datResource &resource);
	~crSkeletonData();

	bool Load(const char *name);
	bool Load(const char *dir, const char *name);
	bool Load(Stream *stream, const char *name);

	void Release() { if (--RefCount == 0) delete this; }	// our name

	// number is appended to the name if it is not 0, and side can be 'l' or 'r'.
	crBoneData *FindBone(const char *name, int number, char side) const;

	// These share a skeleton that is already loaded.
	static crSkeletonData *Create(const char *name);
	static crSkeletonData *Create(const char *dir, const char *name);

	unsigned char BoneCount;             // +0x00
	unsigned char TranslateCount;        // +0x01
	unsigned short RotateCount;          // +0x02
	unsigned short RefCount;             // +0x04
	unsigned short ScaleCount;           // +0x06
	crBoneData *Bones;                   // +0x08

private:
	void InitMirror();
	void CountDofs();

	static HashTable Table;
};

#endif
