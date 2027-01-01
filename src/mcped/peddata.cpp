// The file name is ours: the code is after that of the brain in the exe.
#include "mcped/pedmodel.h"

#include "cranimation/animation.h"
#include "cranimation/ragdollmgr.h"
#include "cranimation/skeldata.h"
#include "gfx/model.h"
#include "ph/archetype.h"


// 0x00546DD0
mcPedModelData::mcPedModelData()
{
	Skeleton = 0;
	for (int i = 0; i < NUM_LODS; i++)
		Lods[i] = 0;
	for (int j = 0; j < NUM_ANIMATIONS; j++)
		Animations[j] = 0;
	Archetype = 0;
	Ragdoll = 0;
}

// 0x00546E00
void mcPedModelData::SetArchetype(phArchetype *archetype)
{
	if (archetype)
		archetype->AddRef();
	if (Archetype)
		Archetype->Release();
	Archetype = archetype;
}

// 0x00546E40
mcPedModelData::~mcPedModelData()
{
	for (int i = 0; i < NUM_ANIMATIONS; i++) {
		if (Animations[i])
			Animations[i]->Release();
	}
	for (int j = 0; j < NUM_LODS; j++) {
		if (Lods[j])
			gfxReleaseModel(Lods[j]);
	}
	if (Skeleton)
		Skeleton->Release();
	SetArchetype(0);
	if (Ragdoll)
		RAGDOLLMGR->ReleaseType(Ragdoll);
}
