#include "mclevel/instcitymodel.h"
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


const char *FUN_005261d0(int part);	// citymodel.cpp

bool LoadingAlpha;	// 0x006C2944, what is loaded is a tree or something like it
static bool InstCityFogOn = true;

// 0x00526D00
void mcInstCityModelManager::Begin(int pass)
{
	gfxRenderState::SetWorld(M44_IDENTITY);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetAlphaCompare(gfxCompareGreater);
	gfxRenderState::SetAlphaRef(AlphaRef);
	gfxRenderState::SetCull(gfxCullClockwise);
	gfxRenderState::SetZWriteEnable(true);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetLighting(false);
	if (pass == 4) {
		gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);
	} else {
		mcCarReflection::Begin(mcCarReflection::MODE_WINDOWS);
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	}
	if (LEVEL) {
		gfxRenderState::SetFog(InstCityFogOn);
		if (pass == 4) {
			LEVEL->SetFog(true);
			return;
		}
		LEVEL->SetFog(false);
	}
	if (pass == 2) {
		gfxRenderState::SetAlphaCompare(gfxCompareAlways);
		gfxRenderState::SetSrcBlend(gfxBlendOne);
		gfxRenderState::SetDestBlend(gfxBlendSrcAlpha);
		mcCarReflection::Begin(mcCarReflection::MODE_DETAIL);
	}
}

// 0x00526DE0
void mcInstCityModelManager::End(int pass)
{
	gfxRenderState::SetAlphaCompare(gfxCompareGreater);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	if (pass == PASS_REFLECTION) {
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		gfxRenderState::SetZCompare(gfxCompareLessEqual);
		gfxRenderState::SetColorWrite(true, false);
	}
	mcCarReflection::End();
	gfxRenderState::SetCull(gfxCullClockwise);
}

// 0x00526E30
void mcInstCityModelManager::Draw(int pass)
{
	mcPVS *pvs = LEVEL->Pvs;
	int view = LEVEL->View;
	if (!pvs || !LEVEL->UsePvs) {
		mcCullableManager::Draw(pass);
		return;
	}
	int i;
	int count = pvs->NumInstModels[view];
	if (pass == 0x20) {
		for (i = count - 1; i >= 0; i--)
			pvs->VisibleInstModels[view][i]->Draw(0x20);
		return;
	}
	for (i = 0; i < count; i++)
		pvs->VisibleInstModels[view][i]->Draw(pass);
	if (pass == PASS_ENVMAP && LEVEL->EnvMap) {
		mcCarReflection::End();
		if (PCOptions.GetEnvironmentMapping()) {
			count = pvs->NumReflectionInstModels[view];
			for (i = 0; i < count; i++) {
				if (!pvs->ReflectionInstModels[view][i]->IsAlpha)
					pvs->ReflectionInstModels[view][i]->AddToEnvMap();
			}
			for (i = count - 1; i >= 0; i--) {
				if (pvs->ReflectionInstModels[view][i]->IsAlpha)
					pvs->ReflectionInstModels[view][i]->AddToEnvMap();
			}
		}
		LEVEL->EnvMap->DrawObjects();
	}
}

// 0x00526F80
void mcInstCityModel::LoadCpvs(const char *path, int *)
{
	for (int lod = 0; lod < mcCityModelData::NUM_LODS; lod++) {
		Cpvs[lod] = 0;
		ExtraCpvs[lod] = 0;
		mcCityModelType *type = (mcCityModelType *)Type;
		if (CurrentRace.UseCpvs) {
			char name[256];
			if (type->Data->Models[lod][mcCityModelData::PART_MAIN]) {
				formatf(name, sizeof(name), "%s_%d_%s", CpvName, lod, FUN_005261d0(mcCityModelData::PART_MAIN));
				gfxModel *model = ((mcCityModelType *)Type)->Data->Models[lod][mcCityModelData::PART_MAIN];
				Cpvs[lod] = gfxCPVChannel::Load(path, name, model);
			}
			if (type->Data->Models[lod][mcCityModelData::PART_REFLECTION]) {
				formatf(name, sizeof(name), "%s_%d_%s", CpvName, lod, FUN_005261d0(mcCityModelData::PART_REFLECTION));
				gfxModel *model = ((mcCityModelType *)Type)->Data->Models[lod][mcCityModelData::PART_REFLECTION];
				ExtraCpvs[lod] = gfxCPVChannel::Load(path, name, model);
			}
			if (type->Data->Models[lod][mcCityModelData::PART_EMISSIVE]) {
				formatf(name, sizeof(name), "%s_%d_%s", CpvName, lod, FUN_005261d0(mcCityModelData::PART_EMISSIVE));
				gfxModel *model = ((mcCityModelType *)Type)->Data->Models[lod][mcCityModelData::PART_EMISSIVE];
				ExtraCpvs[lod] = gfxCPVChannel::Load(path, name, model);
			}
		}
	}
}

// 0x005270E0
void mcInstCityModel::AddToEnvMap()
{
	mcCityModelType *type = (mcCityModelType *)Type;
	if (!type)
		return;
	int lod = 1;
	if (!type->Data->Models[1][mcCityModelData::PART_MAIN])
		lod = 0;
	gfxModel *model = type->Data->Models[lod][mcCityModelData::PART_MAIN];
	if (model)
		LEVEL->EnvMap->AddObject(GetUnknown30(), model, Cpvs[lod], Matrix, this);
}

// 0x00527130
void mcInstCityModel::Draw(int pass)
{
	if (!Type)
		return;
	UpdateLod();
	gfxRenderState::SetWorld(Matrix);
	if (pass == 0x20 && IsAlpha) {
		int lod = Lod;
		if (!((mcCityModelType *)Type)->Data->Models[lod][mcCityModelData::PART_MAIN])
			lod ^= 1;
		gfxCPVChannel *cpv = Cpvs[lod];
		gfxModel *model = ((mcCityModelType *)Type)->Data->Models[lod][mcCityModelData::PART_MAIN];
		if (model) {
			if (cpv)
				model->Draw(cpv);
			else
				model->Draw(model->Shaders, 0);
		}
	} else if (pass == mcCullableManager::PASS_REFLECTION) {
		int lod = 1;
		if (!((mcCityModelType *)Type)->Data->Models[1][mcCityModelData::PART_EMISSIVE])
			lod = 0;
		gfxModel *model = ((mcCityModelType *)Type)->Data->Models[lod][mcCityModelData::PART_EMISSIVE];
		if (model && Matrix.d.y < gfxRenderState::GetCamera().d.y) {
			if (ExtraCpvs[lod])
				model->Draw(ExtraCpvs[lod]);
			else
				model->Draw(model->Shaders, 0);
		}
	} else if (!IsAlpha) {
		((mcCityModelType *)Type)->Draw(this, Cpvs, ExtraCpvs, ExtraCpvs, pass);
	}
}

// 0x00527220
void mcInstCityModel::SetMatrix(const Matrix34 &matrix)
{
	Matrix.Set(matrix);
	float x = matrix.a.Mag();
	float y = matrix.b.Mag();
	float z = matrix.c.Mag();
	float scale = x > y ? x : y;
	scale = scale > z ? scale : z;
	Radius = Type->GetRadius() * scale;
	const Vector3 &center = Type->GetCenter();
	WorldCenter = center;
	WorldCenter.Dot(matrix);
}

// 0x00527390
mcInstCityModelType::~mcInstCityModelType()
{
}

// 0x005273A0
void mcInstCityModelType::Load(const char *folder, const char *name, const char *extension)
{
	if (CurrentRace.UseResources) {
		Data = (mcCityModelData *)FUN_00614ef0(name, MAKE_MAGIC('C', 'M', 'I', '0'));
		return;
	}
	int modelHeap = gfxModelHeap;
	int imageHeap = gfxImageHeap;
	gfxModelHeap = 9;
	gfxImageHeap = 8;
	int geometryHeap = gfxGeometryHeap;
	gfxGeometryHeap = 5;
	Stream *file = ASSETP->Open(folder, name, extension, false, true);
	if (!file) {
		Errorf("could not load model: %s/%s.%s", folder, name, extension);
		gfxGeometryHeap = geometryHeap;
		return;
	}
	datTokenizer tokenizer(name, file);
	char token[256];
	tokenizer.GetToken(token, sizeof(token));
	while (token[0]) {
		if (strcmp(token, "inst_cpv:") == 0) {
			tokenizer.GetInt();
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
				char modelName[256] = "";
				gfxModel *model = 0;
				int part = 0;
				if (strcmp(token, "main") == 0) {
					if (!LoadingAlpha && !Data->Unknown30) {
						Data->Unknown30 = mcCityModelData::NextUnknown30;
						if (++mcCityModelData::NextUnknown30 == 9)
							mcCityModelData::NextUnknown30 = 6;
					}
					part = mcCityModelData::PART_MAIN;
					formatf(modelName, sizeof(modelName), "%s_%d_%s", Name, lod, token);
					if (CurrentRace.UseCpvs) {
						if (load)
							model = gfxGetModel(LEVEL->PropFolder, modelName, 2, 0x102);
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
						if (load)
							model = gfxGetModel(LEVEL->PropFolder, modelName, 2, 0x102);
					} else {
						if (load)
							model = gfxGetModel(LEVEL->PropFolder, modelName, 0, 0x142);
					}
				} else if (strcmp(token, "emissive") == 0) {
					part = mcCityModelData::PART_EMISSIVE;
					formatf(modelName, sizeof(modelName), "%s_%d_%s", Name, lod, token);
					if (CurrentRace.UseCpvs) {
						if (load)
							model = gfxGetModel(LEVEL->PropFolder, modelName, 0, 0x142);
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
	gfxModelHeap = modelHeap;
	gfxImageHeap = imageHeap;
	gfxGeometryHeap = geometryHeap;
	file->Close();
}

// 0x00527810
mcInstCityModelManager::mcInstCityModelManager() :
	mcCullableManagerOf<mcInstCityModelManager>(PASS_REFLECTION | 2 | 4 | PASS_ENVMAP | 0x20, 0, 100.0f)
{
	AlphaRef = 110;
}

// 0x00527850
mcInstCityModel::~mcInstCityModel()
{
	delete[] CpvName;
	if (Type) {
		Type->Release();
		Type = 0;
	}
	mcInstCityModelManager::Free();
}

// 0x005278B0
const Vector3 &mcInstCityModel::GetPosition()
{
	return Matrix.d;
}

// 0x005278C0
const Vector3 &mcInstCityModel::GetCenter()
{
	return WorldCenter;
}

// 0x005278D0
bool mcInstCityModel::Init(const char *city, const char *name, const char *owner, const char *extension)
{
	Unlink();
	if (!CurrentRace.UseResources) {
		char cpvName[256];
		formatf(cpvName, sizeof(cpvName), "%s_%s%s", owner, name, extension);
#line 515
		CpvName = StringDuplicate(cpvName, __FILE__, __LINE__);
	}
	int underscores = 0;
	LoadingAlpha = false;
	int i = 0;
	for (; name[i]; i++) {
		if (name[i] == '_')
			underscores++;
		if (underscores == 2)
			break;
	}
	if (name[i]) {
		const char *kind = &name[i + 1];
		if (strncmp(kind, "alpha", 5) == 0 || strstr(kind, "tree") || strstr(kind, "treecard")) {
			IsAlpha = true;
			LoadingAlpha = true;
		}
	}
	Type = mcInstCityModelManager::GetInstance()->Get(city, name, "cc");
	if (!Type)
		return false;
	for (i = 0; i < mcCityModelData::NUM_LODS; i++) {
		Cpvs[i] = 0;
		ExtraCpvs[i] = 0;
	}
	Radius = Type->GetRadius();
	return Type ? true : false;
}

// 0x00527A20
mcInstCityModelType::mcInstCityModelType()
{
	Manager = mcInstCityModelManager::GetInstance();
}

// 0x00527A60
mcCullableType *mcInstCityModelManager::Get(const char *folder, const char *name, const char *extension)
{
	mcCullableType *type = Find(name);
	if (!type) {
#line 97
		type = NEW mcInstCityModelType;
		Load(type, folder, name, extension);
	}
	return type;
}

// 0x00527AB0
mcInstCityModel::mcInstCityModel()
{
	mcInstCityModelManager::Acquire();
	IsAlpha = false;
	CpvName = 0;
}
