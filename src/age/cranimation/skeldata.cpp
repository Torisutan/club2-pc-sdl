// The file name is in the exe, next to its allocations.
#include "cranimation/skeldata.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/hash.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include <new.h>
#include <stdio.h>
#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

static void PlaceSkeletonData(datResource &resource);

static datResourceType SkeletonDataType(MAKE_MAGIC('S', 'K', 'E', '0'), PlaceSkeletonData);

HashTable crSkeletonData::Table(101, false, 32, true, false);

// 0x005DE810
crSkeletonData::crSkeletonData()
{
	BoneCount = 0;
	Bones = 0;
	RefCount = 1;
}

// 0x005DE830
crSkeletonData::~crSkeletonData()
{
	delete[] Bones;
	Table.FUN_00612470(this);
}

// 0x005DE850
crBoneData *crSkeletonData::FindBone(const char *name, int number, char side) const
{
	char fullName[128];
	if (number)
		sprintf(fullName, "%s_%02d", name, number);
	else
		strcpy(fullName, name);
	if (side == 'l')
		strcat(fullName, "_l");
	else if (side == 'r')
		strcat(fullName, "_r");

	for (int i = 0; i < BoneCount; i++) {
		crBoneData *bone = &Bones[i];
		if (!strcmp(bone->Name, fullName))
			return bone;
	}
	return 0;
}

// 0x005DE960
void crSkeletonData::CountDofs()
{
	TranslateCount = 0;
	RotateCount = 0;
	ScaleCount = 0;
	for (int i = 0; i < BoneCount; i++) {
		if (Bones[i].Dofs & DOF_TRANSLATE_X)
			TranslateCount++;
		if (Bones[i].Dofs & DOF_TRANSLATE_Y)
			TranslateCount++;
		if (Bones[i].Dofs & DOF_TRANSLATE_Z)
			TranslateCount++;
		if (Bones[i].Dofs & DOF_ROTATE_X)
			RotateCount++;
		if (Bones[i].Dofs & DOF_ROTATE_Y)
			RotateCount++;
		if (Bones[i].Dofs & DOF_ROTATE_Z)
			RotateCount++;
		if (Bones[i].Dofs & DOF_SCALE_X)
			ScaleCount++;
		if (Bones[i].Dofs & DOF_SCALE_Y)
			ScaleCount++;
		if (Bones[i].Dofs & DOF_SCALE_Z)
			ScaleCount++;
	}
}

// Pairs each bone called ..._l with the one called ..._r.
// 0x005DE9F0
void crSkeletonData::InitMirror()
{
	for (int i = 0; i < BoneCount; i++) {
		crBoneData *bone = &Bones[i];
		int length = strlen(bone->Name);
		if (length >= 3 && bone->Name[length - 1] == 'l' && bone->Name[length - 2] == '_') {
			char other[128];
			strcpy(other, bone->Name);
			bone->MirrorOffset = 0;
			other[length - 1] = 'r';
			for (int j = 0; j < BoneCount; j++) {
				if (!strcmp(Bones[j].Name, other)) {
					crBoneData *mirror = &Bones[j];
					int step = j > i ? -1 : 1;
					// j goes back to i.
					for (; j != i; j += step) {
						if (Bones[j].Dofs & DOF_TRANSLATE_X)
							bone->MirrorOffset -= step;
						if (Bones[j].Dofs & DOF_TRANSLATE_Y)
							bone->MirrorOffset -= step;
						if (Bones[j].Dofs & DOF_TRANSLATE_Z)
							bone->MirrorOffset -= step;
						if (Bones[j].Dofs & DOF_ROTATE_X)
							bone->MirrorOffset -= step;
						if (Bones[j].Dofs & DOF_ROTATE_Y)
							bone->MirrorOffset -= step;
						if (Bones[j].Dofs & DOF_ROTATE_Z)
							bone->MirrorOffset -= step;
					}
					mirror->MirrorOffset = -bone->MirrorOffset;
					bone->Mirror = mirror->Index;
					mirror->Mirror = bone->Index;
					break;
				}
			}
		}
	}
}

// 0x005DEBB0
bool crSkeletonData::Load(Stream *stream, const char *name)
{
	datTokenizer tokenizer(name, stream);
	int version = tokenizer.CheckIToken("version:") ? tokenizer.GetInt() : 100;
	tokenizer.MatchToken("NumBones");
	BoneCount = tokenizer.GetInt();

	char token[256];
	tokenizer.GetToken(token, sizeof(token));
	if (strncmp(token, "bone", 4)) {
		stream->Close();
		Errorf("crSkeletonData::Load()- '%s' is not a valid skel file", token);
		return false;
	}

#line 128
	Bones = NEW crBoneData[BoneCount];
	crBoneData *next = Bones + 1;
	int index = 0;
	bool loaded = false;
	switch (version) {
	case 100:
		loaded = Bones->Load_v100(tokenizer, next, index);
		break;
	case 101:
	case 102:
	case 103:
		loaded = Bones->Load_v101(tokenizer, next, index);
		break;
	}
	if (loaded) {
		InitMirror();
		CountDofs();
	}
	return loaded;
}

// 0x005DED30
crSkeletonData::crSkeletonData(datResource &resource)
{
	resource.Place(Bones);
	for (int i = 0; i < BoneCount; i++)
		new (&Bones[i]) crBoneData(resource);
}

// 0x005DED80
static void PlaceSkeletonData(datResource &resource)
{
	new (resource.Data) crSkeletonData(resource);
}

// 0x005DEDA0
bool crSkeletonData::Load(const char *dir, const char *name)
{
	Stream *stream = ASSETP->Open(dir, name, "skel", false, true);
	if (!stream)
		return false;
	bool loaded = Load(stream, name);
	stream->Close();
	return loaded;
}

// 0x005DEDF0
crSkeletonData *crSkeletonData::Create(const char *dir, const char *name)
{
	crSkeletonData *data = (crSkeletonData *)FUN_00614ef0(name, MAKE_MAGIC('S', 'K', 'E', '0'));
	if (data)
		return data;
	data = (crSkeletonData *)Table.Access(name);
	if (!data) {
#line 177
		data = NEW crSkeletonData;
		data->Load(dir, name);
		Table.Insert(name, data);
	} else
		data->RefCount++;
	return data;
}

// 0x005DEE70
bool crSkeletonData::Load(const char *name)
{
	return Load("anim", name);
}

// 0x005DEE90
crSkeletonData *crSkeletonData::Create(const char *name)
{
	return Create("anim", name);
}
