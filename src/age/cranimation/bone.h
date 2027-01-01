// crBoneData, Load_v100 and Load_v101 are in the messages of the exe. The file name and the other names are ours.
#ifndef CRANIMATION_BONE_H
#define CRANIMATION_BONE_H

#include "vector/matrix34.h"

class datBaseTokenizer;
struct datResource;

struct crBone {
	crBone();

	Matrix34 Local;                      // +0x00, relative to the parent
	Vector3 Unknown30;                   // +0x30
	Vector3 Offset;                      // +0x3C, Local.d in the default pose
	int Dofs;                            // +0x48
	Matrix34 *Global;                    // +0x4C
};

// How a bone can move.
enum {
	DOF_UNLIMITED = 0x1,                 // all rotations, without limits
	DOF_ROTATE_X = 0x2,
	DOF_ROTATE_Y = 0x4,
	DOF_ROTATE_Z = 0x8,
	DOF_LIMIT_ROTATE_X = 0x10,
	DOF_LIMIT_ROTATE_Y = 0x20,
	DOF_LIMIT_ROTATE_Z = 0x40,
	DOF_TRANSLATE_X = 0x80,
	DOF_TRANSLATE_Y = 0x100,
	DOF_TRANSLATE_Z = 0x200,
	DOF_LIMIT_TRANSLATE_X = 0x400,
	DOF_LIMIT_TRANSLATE_Y = 0x800,
	DOF_LIMIT_TRANSLATE_Z = 0x1000,
	DOF_SCALE_X = 0x2000,
	DOF_SCALE_Y = 0x4000,
	DOF_SCALE_Z = 0x8000,
	DOF_LIMIT_SCALE_X = 0x10000,
	DOF_LIMIT_SCALE_Y = 0x20000,
	DOF_LIMIT_SCALE_Z = 0x40000,
	DOF_VISIBILITY = 0x80000,

	DOF_ROTATE = DOF_ROTATE_X | DOF_ROTATE_Y | DOF_ROTATE_Z,
	DOF_TRANSLATE = DOF_TRANSLATE_X | DOF_TRANSLATE_Y | DOF_TRANSLATE_Z
};

class crBoneData {
public:
	crBoneData();
	crBoneData(datResource &resource);

	void AddChild(crBoneData *child);

	// Versions 100 and 101 to 103 of the file. Children take the next free bone.
	bool Load_v100(datBaseTokenizer &tokenizer, crBoneData *&next, int &index);
	bool Load_v101(datBaseTokenizer &tokenizer, crBoneData *&next, int &index);

	char Name[64];                       // +0x00
	int Dofs;                            // +0x40
	crBoneData *Next;                    // +0x44, the next child of Parent
	crBoneData *Child;                   // +0x48
	crBoneData *Parent;                  // +0x4C
	Vector3 Offset;                      // +0x50, from the parent
	int Unknown5C;                       // +0x5C
	unsigned short Index;                // +0x60
	short MirrorOffset;                  // +0x62, from the first value of this bone to that of the bone Mirror
	signed char Mirror;                  // +0x64, the same bone on the other side of the body, or -1
	unsigned char TranslateCount;        // +0x65
	unsigned char RotateCount;           // +0x66
	unsigned char ScaleCount;            // +0x67
	Vector3 RotateMin;                   // +0x68
	Vector3 RotateMax;                   // +0x74
	Vector3 Position;                    // +0x80, in the default pose
};

#endif
