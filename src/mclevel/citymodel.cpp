#include "mclevel/citymodel.h"
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/tokenizer.h"
#include "gfx/cpv.h"
#include "gfx/geometry.h"
#include "gfx/image.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "mceffects/carreflection.h"
#include "mcgame/mcdata.h"
#include "mcgame/pcoptions.h"
#include "mclevel/envmap.h"
#include "mclevel/level.h"
#include "mclevel/pvs.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"


static bool CityFogOn = true;
int mcCityModelData::NextUnknown30 = 6;

// 0x00525F20
void mcCityModelManager::Begin(int pass)
{
	gfxRenderState::SetWorld(M44_IDENTITY);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetAlphaCompare(gfxCompareGreater);
	gfxRenderState::SetZWriteEnable(true);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetAlphaRef(AlphaRef);
	gfxRenderState::SetCull(gfxCullClockwise);
	gfxRenderState::SetLighting(false);
	if (pass == 4) {
		gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);
	} else {
		mcCarReflection::Begin(mcCarReflection::MODE_WINDOWS);
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	}
	gfxRenderState::SetFog(CityFogOn);
	if (pass == 4) {
		LEVEL->SetFog(true);
		return;
	}
	LEVEL->SetFog(false);
	if (pass == 2) {
		gfxRenderState::SetAlphaCompare(gfxCompareAlways);
		gfxRenderState::SetSrcBlend(gfxBlendOne);
		gfxRenderState::SetDestBlend(gfxBlendSrcAlpha);
		mcCarReflection::Begin(mcCarReflection::MODE_DETAIL);
	}
}

// 0x00526000
void mcCityModelManager::End(int pass)
{
	gfxRenderState::SetAlphaCompare(gfxCompareGreater);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	if (pass == PASS_REFLECTION) {
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		gfxRenderState::SetZCompare(gfxCompareLessEqual);
		gfxRenderState::SetZWriteEnable(true);
		gfxRenderState::SetColorWrite(true, true);
	}
	gfxRenderState::SetColorWrite(true, false);
	mcCarReflection::End();
	gfxRenderState::SetCull(gfxCullClockwise);
}

// 0x00526060
void mcCityModelManager::Draw(int pass)
{
	mcPVS *pvs = LEVEL->Pvs;
	int view = LEVEL->View;
	if (!pvs || !LEVEL->UsePvs) {
		mcCullableManager::Draw(pass);
		return;
	}
	int i;
	int count = pvs->NumCityModels[view];
	for (i = 0; i < count; i++)
		pvs->VisibleCityModels[view][i]->Draw(pass);
	if (pass == PASS_ENVMAP && LEVEL->EnvMap) {
		if (PCOptions.GetEnvironmentMapping()) {
			count = pvs->NumReflectionCityModels[view];
			for (i = 0; i < count; i++)
				pvs->ReflectionCityModels[view][i]->AddToEnvMap();
		}
		LEVEL->EnvMap->DrawObjects();
	}
}

// 0x00526120
void mcCityModel::FreeCpvs()
{
	for (int i = 0; i < mcCityModelData::NUM_LODS; i++) {
		if (Cpvs[i]) {
			Cpvs[i]->Release();
			Cpvs[i] = 0;
		}
		if (ExtraCpvs[i]) {
			ExtraCpvs[i]->Release();
			ExtraCpvs[i] = 0;
		}
	}
}

// 0x00526160
void mcCityModel::SetBounds(const Vector3 &min, const Vector3 &max)
{
	int x, z;
	LEVEL->GetCell(min, x, z);
	MinX = x;
	MinZ = z;
	LEVEL->GetCell(max, x, z);
	MaxX = x;
	MaxZ = z;
}

// 0x005261C0
int mcCityModel::GetUnknown30() const
{
	return ((mcCityModelType *)Type)->Data->Unknown30;
}

// The name of a part of the models, as the files have it.
// 0x005261D0
const char *FUN_005261d0(int part)
{
	if (part == mcCityModelData::PART_MAIN)
		return "main";
	if (part == mcCityModelData::PART_WIND)
		return "wind";
	if (part == mcCityModelData::PART_REFLECTION)
		return "refl";
	return part == mcCityModelData::PART_EMISSIVE ? "emissive" : "***invalid***";
}

// 0x00526210
void mcCityModelType::Load(const char *folder, const char *name, const char *extension)
{
	if (CurrentRace.UseResources) {
		Data = (mcCityModelData *)FUN_00614ef0(name, MAKE_MAGIC('C', 'M', 'I', '0'));
		return;
	}
	bool hasCpvs = false;
	int geometryHeap = gfxGeometryHeap;
	gfxGeometryHeap = 8;
	Stream *file = ASSETP->Open(folder, name, extension, false, true);
	if (!file) {
		Errorf("could not load model: %s/%s.%s", folder, name, extension);
		return;
	}
	datTokenizer tokenizer(name, file);
	char token[256];
	tokenizer.GetToken(token, sizeof(token));
	while (token[0]) {
		if (strcmp(token, "inst_cpv:") == 0) {
			hasCpvs = tokenizer.GetInt() != 0;
		} else if (strcmp(token, "bounding_sphere:") == 0) {
			Vector3 center;
			tokenizer.GetVector(center);
			Data->SetCenter(center);
			Data->Radius = tokenizer.GetFloat();
		} else if (strcmp(token, "lod") == 0) {
			int lod = tokenizer.GetInt();
			bool load = true;
			if (lod != 0 && datArgParser::Get("nolods"))
				load = false;
			tokenizer.MatchToken("{");
			tokenizer.GetToken(token, sizeof(token));
			while (strcmp(token, "}") != 0) {
				char modelName[256];
				gfxModel *model = 0;
				int part = 0;
				if (strcmp(token, "main") == 0) {
					if (!Data->Unknown30) {
						Data->Unknown30 = mcCityModelData::NextUnknown30;
						if (++mcCityModelData::NextUnknown30 == 9)
							mcCityModelData::NextUnknown30 = 6;
					}
					part = mcCityModelData::PART_MAIN;
					formatf(modelName, sizeof(modelName), "%s_%d_%s", Name, lod, token);
					if (CurrentRace.UseCpvs) {
						if (load) {
							if (hasCpvs)
								model = gfxGetModel(LEVEL->PropFolder, modelName, 2, 0x102);
							else
								model = gfxGetModel(LEVEL->PropFolder, modelName, 0, 0x142);
						}
					} else {
						if (load)
							model = gfxGetModel(LEVEL->PropFolder, modelName, 0, 0x142);
					}
				} else if (strcmp(token, "wind") == 0) {
					part = mcCityModelData::PART_WIND;
					formatf(modelName, sizeof(modelName), "%s_%d_%s", Name, lod, "wind");
					if (load)
						model = gfxGetModel(LEVEL->PropFolder, modelName, 0, 0x142);
				} else if (strcmp(token, "refl") == 0) {
					part = mcCityModelData::PART_REFLECTION;
					formatf(modelName, sizeof(modelName), "%s_%d_%s", Name, lod, token);
					if (CurrentRace.UseCpvs) {
						if (load) {
							if (hasCpvs)
								model = gfxGetModel(LEVEL->PropFolder, modelName, 2, 0x102);
							else
								model = gfxGetModel(LEVEL->PropFolder, modelName, 0, 0x142);
						}
					} else {
						if (load)
							model = gfxGetModel(LEVEL->PropFolder, modelName, 0, 0x142);
					}
				} else if (strcmp(token, "emissive") == 0) {
					part = mcCityModelData::PART_EMISSIVE;
					formatf(modelName, sizeof(modelName), "%s_%d_%s", Name, lod, token);
					if (CurrentRace.UseCpvs) {
						if (load) {
							if (hasCpvs)
								model = gfxGetModel(LEVEL->PropFolder, modelName, 2, 0x102);
							else
								model = gfxGetModel(LEVEL->PropFolder, modelName, 0, 0x142);
						}
					} else {
						if (load)
							model = gfxGetModel(LEVEL->PropFolder, modelName, 0, 0x142);
					}
				}
				if (model)
					Data->Models[lod][part] = model;
				tokenizer.GetToken(token, sizeof(token));
			}
		}
		tokenizer.GetToken(token, sizeof(token));
	}
	gfxGeometryHeap = geometryHeap;
	file->Close();
}

// 0x005266B0
void mcCityModelType::Draw(const mcCityModel *object, gfxCPVChannel *const *cpvs, gfxCPVChannel *const *reflectionCpvs,
	gfxCPVChannel *const *emissiveCpvs, int pass)
{
	if (pass == mcCullableManager::PASS_ENVMAP) {
		int lod = object->Lod;
		if (!Data->Models[lod][mcCityModelData::PART_MAIN])
			lod ^= 1;
		gfxModel *model = Data->Models[lod][mcCityModelData::PART_MAIN];
		if (model) {
			if (cpvs[lod])
				model->Draw(cpvs[lod], model->Shaders, 0);
			else
				model->Draw(model->Shaders, 0);
		}
	} else if (pass == mcCullableManager::PASS_REFLECTION) {
		int lod = 1;
		if (!Data->Models[1][mcCityModelData::PART_EMISSIVE])
			lod = 0;
		gfxModel *model = Data->Models[lod][mcCityModelData::PART_EMISSIVE];
		if (model) {
			if (emissiveCpvs[lod])
				model->Draw(emissiveCpvs[lod], model->Shaders, 0);
			else
				model->Draw(model->Shaders, 0);
		}
	} else if (pass == 2) {
		int lod = object->Lod;
		if (!Data->Models[lod][mcCityModelData::PART_REFLECTION])
			lod ^= 1;
		gfxModel *model = Data->Models[lod][mcCityModelData::PART_REFLECTION];
		if (model) {
			if (reflectionCpvs[lod])
				model->Draw(reflectionCpvs[lod]);
			else
				model->Draw(model->Shaders, 0);
		}
	} else if (pass == 4) {
		int lod = object->Lod;
		if (!Data->Models[lod][mcCityModelData::PART_WIND])
			lod ^= 1;
		gfxModel *model = Data->Models[lod][mcCityModelData::PART_WIND];
		if (model)
			model->Draw(model->Shaders, 0);
	}
}

// 0x005267C0
mcCityModelManager::mcCityModelManager() : mcCullableManagerOf<mcCityModelManager>(PASS_REFLECTION | 2 | 4 | PASS_ENVMAP, 1, 100.0f)
{
	AlphaRef = 45;
}

// 0x00526800
mcCityModel::~mcCityModel()
{
	if (Type) {
		Type->Release();
		Type = 0;
	}
	FreeCpvs();
	mcCityModelManager::Free();
}

// 0x00526850
bool mcCityModel::Init(const char *city, const char *name)
{
	Unlink();
	Type = mcCityModelManager::GetInstance()->Get(city, name, "cc");
	for (int i = 0; i < mcCityModelData::NUM_LODS; i++) {
		Cpvs[i] = 0;
		ExtraCpvs[i] = 0;
	}
	Radius = Type->GetRadius();
	return Type ? true : false;
}

// 0x005268B0
void mcCityModel::LoadCpvs(const char *path, int *)
{
	for (int lod = 0; lod < mcCityModelData::NUM_LODS; lod++) {
		Cpvs[lod] = 0;
		ExtraCpvs[lod] = 0;
		mcCityModelType *type = (mcCityModelType *)Type;
		if (CurrentRace.UseCpvs) {
			char name[256];
			if (type->Data->Models[lod][mcCityModelData::PART_MAIN]) {
				formatf(name, sizeof(name), "%s_%d_%s", type->Name, lod, FUN_005261d0(mcCityModelData::PART_MAIN));
				gfxModel *model = ((mcCityModelType *)Type)->Data->Models[lod][mcCityModelData::PART_MAIN];
				Cpvs[lod] = gfxCPVChannel::Load(path, name, model);
			}
			if (type->Data->Models[lod][mcCityModelData::PART_REFLECTION]) {
				formatf(name, sizeof(name), "%s_%d_%s", type->Name, lod, FUN_005261d0(mcCityModelData::PART_REFLECTION));
				gfxModel *model = ((mcCityModelType *)Type)->Data->Models[lod][mcCityModelData::PART_REFLECTION];
				ExtraCpvs[lod] = gfxCPVChannel::Load(path, name, model);
			}
			if (type->Data->Models[lod][mcCityModelData::PART_EMISSIVE]) {
				formatf(name, sizeof(name), "%s_%d_%s", type->Name, lod, FUN_005261d0(mcCityModelData::PART_EMISSIVE));
				gfxModel *model = ((mcCityModelType *)Type)->Data->Models[lod][mcCityModelData::PART_EMISSIVE];
				ExtraCpvs[lod] = gfxCPVChannel::Load(path, name, model);
			}
		}
	}
}

// 0x00526A10
void mcCityModel::Draw(int pass)
{
	if (!CurrentRace.UseCpvs)
		gfxRenderState::SetAmbient(0xffffffff);
	UpdateLod();
	((mcCityModelType *)Type)->Draw(this, Cpvs, ExtraCpvs, ExtraCpvs, pass);
}

// 0x00526A50
void mcCityModel::AddToEnvMap()
{
	mcCityModelType *type = (mcCityModelType *)Type;
	if (!type)
		return;
	int lod = 1;
	if (!type->Data->Models[1][mcCityModelData::PART_MAIN])
		lod = 0;
	gfxModel *model = type->Data->Models[lod][mcCityModelData::PART_MAIN];
	if (model) {
		Matrix34 matrix;
		matrix.Identity();
		LEVEL->EnvMap->AddObject(GetUnknown30(), model, Cpvs[lod], matrix, this);
	}
}

// 0x00526B10
mcCityModelType::mcCityModelType()
{
	if (!CurrentRace.UseResources) {
#line 744
		Data = NEW mcCityModelData;
	}
	Manager = mcCityModelManager::GetInstance();
}

// 0x00526B80
const Vector3 &mcCityModelType::GetCenter()
{
	return Data->Center;
}

// 0x00526B90
float mcCityModelType::GetRadius()
{
	return Data->Radius;
}

// 0x00526BA0
mcCityModelType::~mcCityModelType()
{
	if (!CurrentRace.UseResources)
		delete Data;
}

// 0x00526BE0
mcCullableType *mcCityModelManager::Get(const char *folder, const char *name, const char *extension)
{
	mcCullableType *type = Find(name);
	if (!type) {
#line 98
		type = NEW mcCityModelType;
		Load(type, folder, name, extension);
	}
	return type;
}

// 0x00526C30
mcCityModel::mcCityModel()
{
	mcCityModelManager::Acquire();
	for (int i = 0; i < mcCityModelData::NUM_LODS; i++) {
		Cpvs[i] = 0;
		ExtraCpvs[i] = 0;
	}
}
