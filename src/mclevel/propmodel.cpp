// The file name is in the exe. See propmodel.h for the names.
#include "mclevel/propmodel.h"

#include <math.h>
#include <new.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/timemgr.h"
#include "data/tokenizer.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/viewport.h"
#include "mceffects/carreflection.h"
#include "mcgame/mcdata.h"
#include "mclevel/level.h"
#include "mclevel/light.h"
#include "mclevel/propdata.h"
#include "memory/allocator.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"


// 0x005210A0
mcPropModelManager::~mcPropModelManager()
{
	delete[] Cells;
}

// 0x005210C0
void mcPropModelManager::Begin(int pass)
{
	if (pass == PASS_REFLECTION) {
		gfxRenderState::SetBlendSet((gfxBlendSet)9, 0x80);
		gfxRenderState::SetZCompare(gfxCompareAlways);
		gfxRenderState::SetZWriteEnable(false);
	} else {
		mcCarReflection::Begin(mcCarReflection::MODE_WINDOWS);
		gfxRenderState::SetFog(true);
	}
	gfxRenderState::SetWorld(M34_IDENTITY);
}

// 0x00521120
void mcPropModelManager::End(int pass)
{
	mcCarReflection::End();
	if (pass == PASS_REFLECTION) {
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		gfxRenderState::SetZCompare(gfxCompareLessEqual);
		gfxRenderState::SetZWriteEnable(true);
	}
}

// 0x00521150
void mcPropModelManager::RemoveFromCell(mcPropModel *prop)
{
	if (prop->Cell != -1) {
		mcPropModel *p = Cells[prop->Cell];
		mcPropModel *previous = 0;
		for (; p; p = p->NextInCell) {
			if (p == prop) {
				if (previous)
					previous->NextInCell = p->NextInCell;
				else
					Cells[prop->Cell] = p->NextInCell;
				return;
			}
			previous = p;
		}
		prop->Cell = -1;
	}
}

// 0x005211A0
void mcPropModelManager::AddToCell(mcPropModel *prop)
{
	prop->Cell = LEVEL->GetCellIndex(prop->GetPosition());
	if (prop->Cell != -1) {
		prop->NextInCell = Cells[prop->Cell];
		Cells[prop->Cell] = prop;
	}
}

// 0x005211E0
void mcPropModelManager::ChangeCell(mcPropModel *prop)
{
	short cell = LEVEL->GetCellIndex(prop->Matrix->d);
	if (prop->Cell != cell) {
		RemoveFromCell(prop);
		prop->Cell = cell;
		if (cell != -1) {
			prop->NextInCell = Cells[cell];
			Cells[cell] = prop;
		}
	}
}

// 0x00521230
void mcPropModelManager::RemoveFar(mcPropModel *prop)
{
	if (prop->Cell == -1) {
		mcPropModel *previous = 0;
		for (mcPropModel *p = FirstFar; p; p = p->NextInCell) {
			if (p == prop) {
				if (previous)
					previous->NextInCell = p->NextInCell;
				else
					FirstFar = p->NextInCell;
				return;
			}
			previous = p;
		}
	}
}

// 0x00521270
void mcPropModelManager::AddFar(mcPropModel *prop)
{
	if (prop->Cell == -1) {
		prop->NextInCell = FirstFar;
		FirstFar = prop;
	}
}

// 0x00521290
int mcPropModelManager::GetCell(int x, int z) const
{
	if (x < 0 || x >= LEVEL->CellsX || z < 0 || z >= LEVEL->CellsZ)
		return -1;
	return LEVEL->CellsX * z + x;
}

// 0x005212D0
void mcPropModel::InitLights()
{
	NumLights = ((mcPropModelType *)Type)->Data->GetNumLights();
	if (NumLights) {
#line 454
		Lights = NEW mcLight *[NumLights];
		memset(Lights, 0, NumLights * sizeof(*Lights));
		for (int i = 0; i < NumLights; i++) {
			const mcPropModelType *type = (mcPropModelType *)Type;
			Lights[i] = LEVEL->AddLight(*Matrix, &type->Data->Lights[i]);
		}
	}
}

// 0x00521360
void mcPropModel::FreeLights()
{
	if (NumLights) {
		for (int i = 0; i < NumLights; i++) {
			if (Lights[i])
				LEVEL->RemoveLight(Lights[i]);
		}
	}
	NumLights = 0;
	delete[] Lights;
}

// 0x005213B0
const Vector3 &mcPropModel::GetCenter()
{
	static Vector3 center;
	center.Dot(Type->GetCenter(), *Matrix);
	return center;
}

// 0x00521440
void mcPropModelType::Load(const char *folder, const char *name, const char *extension)
{
	if (CurrentRace.UseResources && !datArgParser::Get("tunelights"))
		Data = (mcPropData *)FUN_00614ef0(name, MAKE_MAGIC('P', 'R', 'P', '0'));
	else
		Data = 0;
	if (Data)
		return;
	int numLights = 0;
	Stream *file = ASSETP->Open(folder, name, extension, false, true);
	if (!file) {
		Errorf("could not load model: %s/%s.%s", folder, name, extension);
		return;
	}
	char token[256];
	datTokenizer lightTokenizer(name, file);
	lightTokenizer.GetToken(token, sizeof(token));
	while (token[0]) {
		if (strcmp(token, "num_lights:") == 0) {
			numLights = lightTokenizer.GetInt();
			break;
		}
		lightTokenizer.GetToken(token, sizeof(token));
	}
	file->Close();
	Data = (mcPropData *)memMemoryAllocator::GetCurrent()->Allocate(sizeof(mcPropData) + numLights * sizeof(mcLightType), true, 0, 0);
	new (Data) mcPropData;
	file = ASSETP->Open(folder, name, extension, false, true);
	if (!file) {
		Errorf("could not load model: %s/%s.%s", folder, name, extension);
		return;
	}
	datTokenizer tokenizer(name, file);
	tokenizer.GetToken(token, sizeof(token));
	while (token[0]) {
		if (strcmp(token, "name:") == 0) {
			tokenizer.GetToken(token, sizeof(token));
		} else if (strcmp(token, "lods:") == 0) {
			int numLods = tokenizer.GetInt();
			tokenizer.MatchToken(":");
			for (int i = 0; i < numLods; i++) {
				int lod = tokenizer.GetInt();
				if (lod != 1) {
					char lodName[256];
					formatf(lodName, sizeof(lodName), "%s_%d", Name, lod);
					if (lod == 2)
						lod = 1;
					if (!Data->Models[lod])
						Data->Models[lod] = gfxGetModel(LEVEL->PropFolder, lodName, 0, 0x142);
				}
			}
		} else if (strcmp(token, "sphere:") == 0) {
			Vector3 center;
			tokenizer.GetVector(center);
			Data->Center = center;
			Data->Radius = tokenizer.GetFloat();
		} else if (strcmp(token, "num_lights:") == 0) {
			Data->NumLights = tokenizer.GetInt();
			if (Data->NumLights) {
				for (int i = 0; i < Data->NumLights; i++) {
					char lightName[256];
					tokenizer.MatchToken("light");
					tokenizer.GetInt();
					tokenizer.MatchIToken("{");
					tokenizer.MatchToken("name:");
					tokenizer.GetToken(lightName, sizeof(lightName));
					Data->InitLight(i, lightName);
					tokenizer.MatchToken("}");
				}
			}
		}
		tokenizer.GetToken(token, sizeof(token));
	}
	file->Close();
}


// 0x00521840
void mcPropModelType::Draw(const mcPropModel *prop, int pass)
{
	float brightness = 1.0f;
	if (prop->Flags & mcPropModel::FLAG_FLASHING) {
		const Matrix34 *matrix = prop->Matrix;
		brightness = cosf((matrix->d.z + matrix->d.x) * 7.6445427f + (matrix->c.z + 12.0f) * datTimeManager::GetElapsedTime());
	}
	if (pass == mcCullableManager::PASS_ENVMAP) {
		gfxRenderState::SetWorld(*prop->Matrix);
		int lod = prop->Lod;
		if (Data->Models[lod]) {
			if (prop->Flags & mcPropModel::FLAG_ANIM_TEXTURE) {
				gfxRenderState::SetTexTransform(0, 3, true, 0, 0);
				Matrix44 matrix;
				matrix.Identity();
				matrix.c.y = fmodf(datTimeManager::GetElapsedTime(), 1.0f);
				gfxRenderState::SetAlphaRef(0);
				gfxRenderState::SetTexMatrix(0, matrix);
			}
			gfxModel *model = Data->Models[lod];
			if (model->BoneCount < 1)
				model->Draw(model->Shaders, 0);
			else
				model->Draw(prop->Matrix, model->Shaders, 0);
			if (prop->Flags & mcPropModel::FLAG_ANIM_TEXTURE) {
				Matrix44 matrix;
				matrix.Identity();
				gfxRenderState::SetTexMatrix(0, matrix);
				gfxRenderState::SetTexTransform(0, 0, false, 0, 0);
			}
		}
	} else if (Data->NumLights && pass == 0x40) {
		if (brightness > 0.0f) {
			for (int i = 0; i < Data->NumLights; i++) {
				gfxRenderState::SetWorld(M34_IDENTITY);
				prop->Lights[i]->Draw(brightness, !(prop->Flags & mcPropModel::FLAG_FAR));
			}
		}
	} else if (Data->NumLights && pass == mcCullableManager::PASS_REFLECTION) {
		gfxRenderState::SetWorld(M34_IDENTITY);
		if (brightness > 0.0f) {
			for (int i = 0; i < Data->NumLights; i++)
				prop->Lights[i]->DrawReflection(prop->Matrix->d.y, brightness);
		}
	}
}

// 0x00521A30
mcPropModelManager::mcPropModelManager() : mcCullableManagerOf<mcPropModelManager>(PASS_REFLECTION | PASS_ENVMAP | 0x40, 2, 100.0f)
{
#line 51
	Cells = NEW mcPropModel *[LEVEL->GetNumCells()];
	memset(Cells, 0, LEVEL->NumCells * sizeof(*Cells));
	FirstFar = 0;
}

// 0x00521AD0
void mcPropModelManager::Draw(int pass)
{
	int x, z;
	LEVEL->GetCell(LEVEL->Camera->d, x, z);
	int range = CurrentRace.NumViews == 1 ? 5 : 3;
	if (LEVEL->FUN_00518000())
		range = 3;
	if (pass == PASS_REFLECTION)
		range = 2;
	float cellSize = CellSize;
	Vector3 center;
	LEVEL->GetCellCenter(x - range, z - range, center);
	Vector4 sphere;
	sphere.Set(center, cellSize * 0.70711f);
	for (int j = z - range; j <= z + range; j++) {
		for (int i = x - range; i <= x + range; i++) {
			int cell = GetCell(i, j);
			if (cell != -1) {
				mcPropModel *prop = Cells[cell];
				if (prop && !gfxPipeline::m_Viewport->IsSphereOutside(sphere)) {
					for (; prop; prop = prop->NextInCell)
						prop->Draw(pass);
				}
			}
			sphere.x += cellSize;
		}
		sphere.x -= (range * 2 + 1) * cellSize;
		sphere.z += cellSize;
	}
	for (mcPropModel *prop = FirstFar; prop; prop = prop->NextInCell)
		prop->Draw(pass);
}

// 0x00521C60
mcPropModel::~mcPropModel()
{
	Hide();
	mcPropModelManager::GetInstance()->RemoveFromCell(this);
	mcPropModelManager::GetInstance()->RemoveFar(this);
	FreeLights();
	if (Type)
		Type->Release();
	mcPropModelManager::Free();
}

// 0x00521CD0
const Vector3 &mcPropModel::GetPosition()
{
	return Matrix->d;
}

// 0x00521CE0
void mcPropModel::Init(const char *, const char *name)
{
	Unlink();
	Type = mcPropModelManager::GetInstance()->Get(LEVEL->Folder, name, "pdef");
}

// 0x00521D10
void mcPropModel::InitPart(const char *, const char *name)
{
	Unlink();
	Type = mcPropModelManager::GetInstance()->Get(LEVEL->PropFolder, name, "mm");
}

// 0x00521D40
void mcPropModel::Draw(int pass)
{
	if (IsShown() && IsInView()) {
		UpdateLod();
		((mcPropModelType *)Type)->Draw(this, pass);
	} else {
		Lod = -1;
	}
}

// 0x00521D80
void mcPropModel::SetMatrix(const Matrix34 *matrix, bool visibleFromFar)
{
	if (!Matrix) {
		Matrix = matrix;
		if (visibleFromFar) {
			Flags |= FLAG_FAR;
			mcPropModelManager::GetInstance()->AddFar(this);
		} else {
			Flags &= ~FLAG_FAR;
			mcPropModelManager::GetInstance()->AddToCell(this);
		}
	} else {
		Matrix = matrix;
		if (!visibleFromFar) {
			Flags &= ~FLAG_FAR;
			mcPropModelManager::GetInstance()->ChangeCell(this);
		} else {
			Flags |= FLAG_FAR;
		}
	}
	for (int i = 0; i < NumLights; i++) {
		if (Lights[i])
			Lights[i]->SetMatrix(*Matrix);
	}
}

// 0x00521E20
mcPropModelType::mcPropModelType()
{
	Manager = mcPropModelManager::GetInstance();
}

// 0x00521E40
const Vector3 &mcPropModelType::GetCenter()
{
	return Data->Center;
}

// 0x00521E50
float mcPropModelType::GetRadius()
{
	return Data->Radius;
}

// 0x00521E60
mcPropModelType::~mcPropModelType()
{
	if (!CurrentRace.UseResources || datArgParser::Get("tunelights")) {
		Data->Free();
		memMemoryAllocator::GetCurrent()->Free(Data, true);
	}
}

// 0x00521EB0
mcCullableType *mcPropModelManager::Get(const char *folder, const char *name, const char *extension)
{
	mcCullableType *type = Find(name);
	if (!type) {
#line 82
		type = NEW mcPropModelType;
		Load(type, folder, name, extension);
	}
	return type;
}

// 0x00521F00
mcPropModel::mcPropModel()
{
	mcPropModelManager::Acquire();
	Flags = 0;
	NumLights = 0;
	Lights = 0;
	NextInCell = 0;
	Matrix = 0;
	Cell = -1;
}
