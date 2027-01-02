// The file name, the class name aiTrafficLight and SetAssociatedBanger are from texts in the exe; the other names are ours.
#include "mcai/trafficlight.h"

#include <float.h>
#include <SDL3/SDL_stdinc.h>
#include <string.h>

#include "core/output.h"
#include "data/stream.h"
#include "data/tagfile.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "mcai/ambienttraffic.h"
#include "mcai/railnetwork.h"
#include "mcbanger/archetype.h"
#include "mcbanger/banger.h"
#include "mclevel/glows.h"
#include "mclevel/level.h"


static gfxCullMode LightSavedCull;                            // 0x0069C7DC

// 0x004FD260
aiTrafficLightMgr::~aiTrafficLightMgr()
{
	delete[] Cells;
}

// 0x004FD280
void aiTrafficLightMgr::Begin(int pass)
{
	if (pass == 0x40) {
		gfxRenderState::SetLighting(false);
		gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetZCompare(gfxCompareLessEqual);
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::FUN_005ee8f0(1.0f);
		LightSavedCull = gfxRenderState::GetCull();
		gfxRenderState::SetCull(gfxCullNone);
	}
}

// 0x004FD2D0
void aiTrafficLightMgr::End(int pass)
{
	if (pass == 0x40) {
		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
		gfxRenderState::SetZWriteEnable(true);
		gfxRenderState::FUN_005ee8f0(0.0f);
		gfxRenderState::SetCull(LightSavedCull);
	}
}

// 0x004FD310
void aiTrafficLightMgr::Add(aiTrafficLight *light)
{
	if (!LEVEL)
		return;
	int x, z;
	LEVEL->GetCell(light->GetPosition(), x, z);
	if (x >= 0 && x < LEVEL->CellsX && z >= 0 && z < LEVEL->CellsZ) {
		x >>= 2;
		z >>= 2;
		int cell = (LEVEL->CellsX >> 2) * z + x;
		light->NextInCell = Cells[cell];
		Cells[cell] = light;
	}
}

// 0x004FD3A0
int aiTrafficLightMgr::GetCell(int x, int z) const
{
	if (x >= 0 && x < LEVEL->CellsX >> 2 && z >= 0 && z < LEVEL->CellsZ >> 2)
		return (LEVEL->CellsX >> 2) * z + x;
	return -1;
}


// 0x004FD3F0
aiTrafficLight *aiTrafficLightMgr::FindNearest(const Vector3 &position) const
{
	aiTrafficLight *nearest = 0;
	float distance = FLT_MAX;
	int lastZ = (LEVEL->CellsZ >> 2) - 1;
	int lastX = (LEVEL->CellsX >> 2) - 1;
	for (int z = 0; z <= lastZ; z++) {
		for (int x = 0; x <= lastX; x++) {
			for (aiTrafficLight *light = Cells[GetCell(x, z)]; light; light = light->NextInCell) {
				Vector3 offset;
				offset.x = light->Matrix.d.x - position.x;
				offset.y = light->Matrix.d.y - position.y;
				offset.z = light->Matrix.d.z - position.z;
				float distance2 = offset.z * offset.z + offset.y * offset.y + offset.x * offset.x;
				if (distance2 < distance) {
					distance = distance2;
					nearest = light;
				}
			}
		}
	}
	return nearest;
}

// 0x004FD4D0
void aiTrafficLight::GetGlowMatrix(Matrix34 &matrix, int glow) const
{
	matrix.Dot(((aiTrafficLightType *)Type)->Glows[glow], Matrix);
}

// 0x004FD500
void aiTrafficLight::SetState(int state)
{
	if (state == STATE_OFF)
		State &= STATE_OFF;
	else
		State = (unsigned char)((State & (STATE_OFF | FLAG_STOP_SIGN)) | state);
	for (int i = 0; i < NumNodes; i++)
		RAILNETWORK->SetWait(Nodes[i], State & STATE_RED || State & STATE_YELLOW);
}

// 0x004FD560
void aiTrafficLight::SetAssociatedBanger(mcBanger *banger)
{
	if (banger && Banger)
		Errorf("aiTrafficLight:SetAssociatedBanger - duplicate (%f,%f)", Matrix.d.x, Matrix.d.z);
	Banger = banger;
}

// 0x004FD5A0
aiTrafficLightType::~aiTrafficLightType()
{
	Archetype->Release();
	for (int i = 0; i < NumLods; i++) {
		if (Models[i])
			gfxReleaseModel(Models[i]);
	}
}

// 0x004FD5E0
void aiTrafficLightType::LoadModels(const char *name)
{
	char path[100];
	SetName(name);
	const char *folder = LEVEL->PropFolder;
	int i;
	for (i = 0; i < NumLods; i++) {
		formatf(path, sizeof(path), "%s_%d", Name, i);
		Models[i] = 0;
	}
	for (i = NumLods - 2; i >= 0; i--) {
		if (!Models[i])
			Models[i] = Models[i + 1];
	}
	for (i = 1; i < NumLods; i++) {
		if (!Models[i])
			Models[i] = Models[i - 1];
	}
	HasSecondLight = false;
	formatf(path, sizeof(path), "%s_glow_red", Name);
	gfxModel *model = gfxGetModel(folder, path, 0, 0x142);
	if (model) {
		int count = model->GetVertexCount();
		Vector3 sum;
		sum.Zero();
		for (int j = 0; j < count; j++) {
			Vector3 vertex;
			model->GetVertex(vertex, j);
			sum.Add(vertex);
		}
		sum.InvScale(count);
		Glows[RED].Identity();
		Glows[RED].d = sum;
		Glows[RED].c.Scale(-1.0f);
	} else {
		Glows[RED].Identity();
	}
	gfxReleaseModel(model);
	formatf(path, sizeof(path), "%s_glow_green", Name);
	model = gfxGetModel(folder, path, 0, 0x142);
	if (model) {
		int count = model->GetVertexCount();
		Vector3 sum;
		sum.Zero();
		for (int j = 0; j < count; j++) {
			Vector3 vertex;
			model->GetVertex(vertex, j);
			sum.Add(vertex);
		}
		sum.InvScale(count);
		Glows[GREEN].Identity();
		Glows[GREEN].d = sum;
		Glows[GREEN].c.Scale(-1.0f);
	} else {
		Glows[GREEN].Identity();
	}
	gfxReleaseModel(model);
	Glows[YELLOW] = Glows[RED];
	Glows[YELLOW].d.Lerp(0.5f, Glows[RED].d, Glows[GREEN].d);

	formatf(path, sizeof(path), "%s_glow_red1", Name);
	model = gfxGetModel(folder, path, 0, 0x142);
	if (model) {
		HasSecondLight = true;
		int count = model->GetVertexCount();
		Vector3 sum;
		sum.Zero();
		for (int j = 0; j < count; j++) {
			Vector3 vertex;
			model->GetVertex(vertex, j);
			sum.Add(vertex);
		}
		sum.InvScale(count);
		Glows[SECOND_RED].Identity();
		Glows[SECOND_RED].d = sum;
		Glows[SECOND_RED].c.Scale(-1.0f);
	} else {
		Glows[SECOND_RED].Identity();
	}
	gfxReleaseModel(model);
	formatf(path, sizeof(path), "%s_glow_green1", Name);
	model = gfxGetModel(folder, path, 0, 0x142);
	if (model) {
		HasSecondLight = true;
		int count = model->GetVertexCount();
		Vector3 sum;
		sum.Zero();
		for (int j = 0; j < count; j++) {
			Vector3 vertex;
			model->GetVertex(vertex, j);
			sum.Add(vertex);
		}
		sum.InvScale(count);
		Glows[SECOND_GREEN].Identity();
		Glows[SECOND_GREEN].d = sum;
		Glows[SECOND_GREEN].c.Scale(-1.0f);
	} else {
		Glows[SECOND_GREEN].Identity();
	}
	gfxReleaseModel(model);
	Glows[SECOND_YELLOW] = Glows[SECOND_GREEN];
	Glows[SECOND_YELLOW].d.Lerp(0.5f, Glows[SECOND_RED].d, Glows[SECOND_GREEN].d);

	const char *archetypeName = Name;
	Archetype = mcArchetypeBreak::Get(archetypeName);
	Archetype->AddRef();
}

// 0x004FDEB0
aiTrafficLightMgr::aiTrafficLightMgr() : mcCullableManagerOf<aiTrafficLightMgr>(PASS_REFLECTION | PASS_ENVMAP | 0x40, 4, 100.0f)
{
	if (LEVEL) {
		int count = (LEVEL->CellsX >> 2) * (LEVEL->CellsZ >> 2);
		Cells = NEW aiTrafficLight *[count];
		if (!count)
			count = 1;
		memset(Cells, 0, count * sizeof(*Cells));
	} else {
		Cells = 0;
	}
}

// 0x004FDF60
void aiTrafficLightMgr::Draw(int pass)
{
	int x, z;
	LEVEL->GetCell(LEVEL->Camera->d, x, z);
	x >>= 2;
	z >>= 2;
	for (int j = z - 1; j <= z + 1; j++) {
		for (int i = x - 1; i <= x + 1; i++) {
			int cell = GetCell(i, j);
			if (cell != -1) {
				for (aiTrafficLight *light = Cells[cell]; light; light = light->NextInCell)
					light->Draw(pass);
			}
		}
	}
}

// 0x004FE010
void aiTrafficLightMgr::Destroy()
{
	int lastZ = (LEVEL->CellsZ >> 2) - 1;
	int lastX = (LEVEL->CellsX >> 2) - 1;
	for (int z = 0; z <= lastZ; z++) {
		for (int x = 0; x <= lastX; x++) {
			for (aiTrafficLight *light = Cells[GetCell(x, z)]; light; light = light->NextInCell)
				light->SetAssociatedBanger(0);
		}
	}
}

// 0x004FE090
aiTrafficLight::~aiTrafficLight()
{
	if (Nodes)
		delete[] Nodes;
	if (Type)
		Type->Release();
	aiTrafficLightMgr::Free();
}

// 0x004FE0E0
float aiTrafficLight::GetRadius()
{
	return 8.0f;
}

// 0x004FE0F0
const Vector3 &aiTrafficLight::GetPosition()
{
	return GetMatrix().d;
}

// 0x004FE0F0, merged with GetPosition
const Vector3 &aiTrafficLight::GetCenter()
{
	return GetMatrix().d;
}

// 0x004FE100
void aiTrafficLight::Init(const char *name)
{
	Unlink();
	Type = aiTrafficLightMgr::GetInstance()->Get("", name, "");
	SetVisible(true);
}

// 0x004FE140
void aiTrafficLight::Draw(int pass)
{
	if (pass == 8) {
		if (!IsInView()) {
			Distance = 3;
			return;
		}
		Distance = (unsigned char)TRAFFIC->GetDistanceClass(GetMatrix().d);
	}
	if (Distance >= 3 || (Banger && Banger->Unknown0F))
		return;

	aiTrafficLightType *type = (aiTrafficLightType *)Type;
	switch (pass) {
	case 0x40:
		if (!(State & (STATE_OFF | FLAG_STOP_SIGN))) {
			Matrix34 glow;
			if (State & STATE_RED) {
				glow.Dot(type->Glows[aiTrafficLightType::RED], Matrix);
				if (GLOWS)
					GLOWS->AddGlow(glow, Vector4(1.0f, 0.0f, 0.0f, 1.0f));
				if (type->HasSecondLight) {
					glow.Dot(type->Glows[aiTrafficLightType::SECOND_RED], Matrix);
					if (GLOWS)
						GLOWS->AddGlow(glow, Vector4(1.0f, 0.0f, 0.0f, 1.0f));
				}
			} else if (State & STATE_YELLOW) {
				glow.Dot(type->Glows[aiTrafficLightType::YELLOW], Matrix);
				if (GLOWS)
					GLOWS->AddGlow(glow, Vector4(1.0f, 1.0f, 0.0f, 1.0f));
				if (type->HasSecondLight) {
					glow.Dot(type->Glows[aiTrafficLightType::SECOND_YELLOW], Matrix);
					if (GLOWS)
						GLOWS->AddGlow(glow, Vector4(1.0f, 1.0f, 0.0f, 1.0f));
				}
			} else if (State & STATE_GREEN) {
				glow.Dot(type->Glows[aiTrafficLightType::GREEN], Matrix);
				if (GLOWS)
					GLOWS->AddGlow(glow, Vector4(0.0f, 1.0f, 0.0f, 1.0f));
				if (type->HasSecondLight) {
					glow.Dot(type->Glows[aiTrafficLightType::SECOND_GREEN], Matrix);
					if (GLOWS)
						GLOWS->AddGlow(glow, Vector4(0.0f, 1.0f, 0.0f, 1.0f));
				}
			}
		}
		break;
	case 8:
		if (type->Models[Distance]) {
			gfxRenderState::SetWorld(GetMatrix());
			type->Models[Distance]->Draw(type->Models[Distance]->Shaders, 0);
		}
		break;
	case 1:
		if (!(State & (STATE_OFF | FLAG_STOP_SIGN))) {
			if (State & STATE_RED) {
				if (GLOWS)
					GLOWS->AddRoadLights(0, Matrix, 1, &type->Glows[aiTrafficLightType::RED], 3.0f, 15.0f, Matrix.d.y, Vector4(1.0f, 0.0f, 0.0f, 1.0f), true);
				if (type->HasSecondLight && GLOWS)
					GLOWS->AddRoadLights(0, Matrix, 1, &type->Glows[aiTrafficLightType::SECOND_RED], 3.0f, 15.0f, Matrix.d.y, Vector4(1.0f, 0.0f, 0.0f, 1.0f), true);
			} else if (State & STATE_YELLOW) {
				if (GLOWS)
					GLOWS->AddRoadLights(0, Matrix, 1, &type->Glows[aiTrafficLightType::YELLOW], 3.0f, 15.0f, Matrix.d.y, Vector4(1.0f, 1.0f, 0.0f, 1.0f), true);
				if (type->HasSecondLight && GLOWS)
					GLOWS->AddRoadLights(0, Matrix, 1, &type->Glows[aiTrafficLightType::SECOND_YELLOW], 3.0f, 15.0f, Matrix.d.y, Vector4(1.0f, 1.0f, 0.0f, 1.0f), true);
			} else if (State & STATE_GREEN) {
				if (GLOWS)
					GLOWS->AddRoadLights(0, Matrix, 1, &type->Glows[aiTrafficLightType::GREEN], 3.0f, 15.0f, Matrix.d.y, Vector4(0.0f, 1.0f, 0.0f, 1.0f), true);
				if (type->HasSecondLight && GLOWS)
					GLOWS->AddRoadLights(0, Matrix, 1, &type->Glows[aiTrafficLightType::SECOND_GREEN], 3.0f, 15.0f, Matrix.d.y, Vector4(0.0f, 1.0f, 0.0f, 1.0f), true);
			}
		}
		break;
	}
}

// 0x004FE6B0
void aiTrafficLight::Reset()
{
	Distance = 0;
	SetState(STATE_GREEN);
	for (int i = 0; i < NumNodes; i++)
		RAILNETWORK->SetWait(Nodes[i], false);
}

// 0x004FE700
bool aiTrafficLight::Load(datTagFile &file, int version, bool create)
{
	file.GetFile()->Read(&Matrix, sizeof(Matrix));
	short length = 0;
	char *name = 0;
	file.GetFile()->Read(&length, sizeof(length));
	if (length) {
		name = (char *)alloca(length + 1);
		file.GetFile()->Read(name, length);
		name[length] = 0;
	}
	short unknown;
	file.GetFile()->Read(&unknown, sizeof(unknown));
	file.GetFile()->Read(&NumNodes, sizeof(NumNodes));
	if (NumNodes) {
		Nodes = NEW unsigned short[NumNodes];
		file.GetFile()->Read(Nodes, NumNodes * sizeof(unsigned short));
	}
	file.GetFile()->Read(&State, sizeof(State));
	aiTrafficLightMgr::GetInstance()->Add(this);
	if (create)
		Init(name);
	return true;
}

// 0x004FE7F0
aiTrafficLightType::aiTrafficLightType()
{
	Manager = aiTrafficLightMgr::GetInstance();
	int i;
	for (i = 0; i < NumLods; i++)
		Models[i] = 0;
	for (i = 0; i < NumGlows; i++)
		Glows[i].Identity();
	HasSecondLight = false;
	Archetype = 0;
}

// 0x004FE9D0
mcCullableType *aiTrafficLightMgr::Get(const char *, const char *name, const char *)
{
	mcCullableType *found = Find(name);
	if (found)
		return found;
	aiTrafficLightType *type = NEW aiTrafficLightType;
	type->LoadModels(name);
	AddType(type);
	return type;
}

// 0x004FEA20
aiTrafficLight::aiTrafficLight()
{
	aiTrafficLightMgr::Acquire();
	State = STATE_GREEN;
	NumNodes = 0;
	Nodes = 0;
	Distance = 0;
	NextInCell = 0;
	Banger = 0;
	Reset();
}

// 0x00546D60, merged with mcPedPath::GetDirection
const Matrix34 &aiTrafficLight::GetMatrix() const
{
	return Matrix;
}
