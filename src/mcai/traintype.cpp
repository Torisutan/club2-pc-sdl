// All names are ours, and so is the name of the file.
#include "mcai/traintype.h"

#include "core/output.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "model/getpivot.h"
#include "ph/archetype.h"
#include "ph/archmgr.h"
#include "ph/bound.h"


static gfxCullMode TrainSavedCull;                            // 0x0069C7B8

// 0x004F6BA0
void mcTrainType::Unload()
{
	if (Archetype) {
		Archetype->Release();
		Archetype = 0;
	}
	for (int i = 0; i < NumModels; i++) {
		if (Models[i]) {
			gfxReleaseModel(Models[i]);
			Models[i] = 0;
		}
	}
}

// 0x004F6BE0
void mcTrainType::LoadModels(const char *name)
{
	Unload();
	formatf(ModelName, sizeof(ModelName), "%s", name);

	char suffixes[NumModels][30] = { "_BODY_H", "_HLIGHTGEOM0_H" };
	for (int i = 0; i < NumModels; i++) {
		char path[70];
		formatf(path, sizeof(path), "%s%s", name, suffixes[i]);
		Displayf(" Loading Train  %s", path);
		Models[i] = gfxGetModel("model", path, 0, 0x112);
	}

	char glow[30] = "HLIGHTGLOW0";
	HasGlow = GetPivot(Glow, ModelName, glow);
	if (!HasGlow)
		Warningf("Has no glow %s , %s", ModelName, glow);

	char bound[30];
	formatf(bound, sizeof(bound), "%s_BOUND", name);
	Archetype = phArchetypeMgr::GetInstance()->GetArchetype(bound, true, 0, phArchetype::ARCHETYPE_PHYS);
	Archetype->SetTypeFlags(0x8000, false);
	Archetype->SetTypeFlags(0x10000, true);
	Archetype->SetIncludeFlags(0x4000, false);
	Archetype->AddRef();

	phBound *box = Archetype->GetBound();
	Vector3 size;
	size.Subtract(box->Max, box->Min);
	HalfWidth = size.x * 0.5f;
	HalfLength = size.z * 0.5f;
}

// 0x004F6E10
void mcTrainTypeManager::Begin(int pass)
{
	switch (pass) {
	case 1:
		gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
		break;
	case 8:
		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
		gfxRenderState::SetLighting(true);
		break;
	case 0x40:
		gfxRenderState::SetLighting(false);
		gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetZCompare(gfxCompareLessEqual);
		gfxRenderState::SetZWriteEnable(false);
		TrainSavedCull = gfxRenderState::GetCull();
		gfxRenderState::SetCull(gfxCullNone);
		break;
	}
}

// 0x004F6E90
void mcTrainTypeManager::End(int pass)
{
	switch (pass) {
	case 1:
		return;
	case 8:
		gfxRenderState::SetLighting(false);
		break;
	case 0x40:
		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
		gfxRenderState::SetZWriteEnable(true);
		gfxRenderState::SetCull(TrainSavedCull);
		break;
	}
}

// 0x004F6ED0
mcTrainType::mcTrainType()
{
	Archetype = 0;
	for (int i = 0; i < NumModels; i++)
		Models[i] = 0;
	ModelName[0] = 0;
	Manager = mcTrainTypeManager::GetInstance();
	Manager->AddType(this);
	HasGlow = false;
	Glow.Identity();
}

// 0x004F6F30
mcTrainType::~mcTrainType()
{
	Unload();
}

// 0x004F6F50
mcTrainTypeManager::mcTrainTypeManager() : mcCullableManagerOf<mcTrainTypeManager>(8, 3, 100.0f)
{
}
