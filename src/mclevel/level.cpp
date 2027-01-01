// The file name is in the exe. The names are ours, except the ones in the files that are read here.
#include "mclevel/level.h"

#include <malloc.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/tokenizer.h"
#include "fx/track.h"
#include "gfx/color.h"
#include "gfx/light.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcaudio/mcsoundref.h"
#include "mcgame/mcdata.h"
#include "mclevel/cullable.h"
#include "mclevel/envmap.h"
#include "mclevel/instcitymodel.h"
#include "mclevel/glows.h"
#include "mclevel/pvs.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"


mcLevel *LEVEL;                                          // 0x006C263C

float CellSize = 40.0f;                                  // 0x00662E64

// What FindLights has found so far.
static int FarthestLight;                                // 0x006C262C
static float Unknown006C2630;
static float FarthestDistance;                           // 0x006C2634, squared
static int NumFoundLights;                               // 0x006C2638

// 0x00517AB0
void mcLevel::Reset()
{
	if (SoundRefs)
		SoundRefs->Stop();
	Skyhat.Reset();
	if (Pvs)
		Pvs->Reset();
}

// 0x00517AE0
void mcLevel::Update()
{
	Skyhat.Update(1.0f / 60.0f);
	if (SoundRefs)
		SoundRefs->Update();
}

// 0x00517B10
void mcLevel::LoadCpvs()
{
	char path[256];
	formatf(path, sizeof(path), "%s/%s_%s", Folder, CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
	Displayf("\tLoading cpvs: %s_%s", CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
	int unknown = 1;
	if (CurrentRace.UseCpvs) {
		for (int i = 0; i < NumHoods; i++) {
			Displayf("\t\tLoading hood CPVs %d: %s....", i, Hoods[i].Name);
			Hoods[i].LoadCpvs(path, &unknown);
		}
	}
}

// 0x00517BE0
void mcLevel::FreeCpvs()
{
	for (int i = 0; i < NumHoods; i++)
		Hoods[i].FreeCpvs();
}

// 0x00517C20
void mcLevel::FreeConditions()
{
	Skyhat.Free();
	if (EnvMap) {
		EnvMap->SetName(0);
		EnvMap->Free();
	}
	Conditions.Free();
}

// 0x00517C60
void mcLevel::DrawView(const Matrix34 &camera)
{
	Camera = &camera;
	gfxRenderState::SetCamera(camera);
	gfxPipeline::m_Viewport->ComputeCullPlanes(0);
	gfxPipeline::ClearColor = PackColor(Conditions.ReflBkColor);
	if (Pvs && UsePvs)
		Pvs->UpdateCameraPosition(View, camera.d);
	if (GLOWS)
		GLOWS->UpdateCamera();
	mcCullableManager::DrawAll();
	if (lvlTrackManagerList::Instance) {
		gfxRenderState::SetZWriteEnable(false);
		vglColor(0xffffffff);
		lvlTrackManagerList::Instance->Draw();
		gfxRenderState::SetCull(gfxCullClockwise);
	}
}

// 0x00517D10
void PositionToCell(const Vector3 &position, int &x, int &z)
{
	x = (int)floorf(position.x / CellSize);
	z = (int)floorf(position.z / CellSize);
}

// 0x00517D60
void CellToPosition(int x, int z, Vector3 &center)
{
	float half = CellSize * 0.5f;
	center.x = x * CellSize + half;
	center.y = 0.0f;
	center.z = z * CellSize + half;
}

// 0x00517DA0
void mcLevel::SetFog(bool forLights)
{
	gfxRenderState::SetFogMode(gfxFogLinear);
	float indoor = 0.0f;                                 // 1 would be the fog of a room
	Vector3 lightning(1.0f, 1.0f, 1.0f);
	Vector3 color;
	color.Lerp(indoor, Conditions.FogColor, Conditions.IndoorFogColor);
	float brightness = Skyhat.GetLightningColor(lightning);
	lightning.Set(brightness * 0.1f, brightness * 0.1f, brightness * 0.1f);
	color.Add(lightning);
	if (color.x < 0.0f)
		color.x = 0.0f;
	if (color.y < 0.0f)
		color.y = 0.0f;
	if (color.z < 0.0f)
		color.z = 0.0f;
	if (color.x > 1.0f)
		color.x = 1.0f;
	if (color.y > 1.0f)
		color.y = 1.0f;
	if (color.z > 1.0f)
		color.z = 1.0f;
	float start = Lerp(indoor, Conditions.FogStart, Conditions.IndoorFogStart) * (1.0f - brightness);
	gfxRenderState::SetFogColor(PackColor(color));
	if (forLights) {
		gfxRenderState::SetFogStart(start);
		gfxRenderState::SetFogEnd(Lerp(indoor, Conditions.FogEnd, Conditions.IndoorFogEnd) * Conditions.LightFogScale);
	} else {
		gfxRenderState::SetFogStart(Lerp(indoor, Conditions.FogStart, Conditions.IndoorFogStart));
		gfxRenderState::SetFogEnd(Lerp(indoor, Conditions.FogEnd, Conditions.IndoorFogEnd));
	}
}

// 0x00518000
bool mcLevel::FUN_00518000()
{
	return Pvs && Pvs->Unknown0007[0];
}

// 0x00518020
void mcLevel::SetSun(int index)
{
	gfxLight light;
	gfxRenderState::SetAmbient(PackColor((const Vector3 &)Conditions.AmbientLight));
	memset(&light, 0, sizeof(light));
	light.Type = gfxLight::Directional;
	light.Direction.Set(Conditions.DirectionalLightDirection.x, Conditions.DirectionalLightDirection.y, Conditions.DirectionalLightDirection.z);
	light.Direction.Normalize();
	light.Diffuse.Set(Conditions.DirectionalLightColor.x, Conditions.DirectionalLightColor.y, Conditions.DirectionalLightColor.z, Conditions.DirectionalLightColor.w);
	light.Range = 1000.0f;
	light.Attenuation0 = Conditions.LightAttenuation;
	light.Falloff = Conditions.LightFalloff;
	gfxRenderState::SetLight(index, &light);
	gfxRenderState::LightEnable(index, true);
}


// 0x00518130
void mcLevel::FindLightsInCell(int x, int z, const Vector3 &position, mcLight **lights, float *distances, int count)
{
	for (mcLight *light = Lights[z * CellsX + x]; light; light = light->Next) {
		if (position.y < light->Position.y) {
			float dx = light->Position.x - position.x;
			float dy = light->Position.y - position.y;
			float dz = light->Position.z - position.z;
			float distance = dx * dx + dy * dy + dz * dz;
			if (distance > FarthestDistance && NumFoundLights == count) {
				// All that have been found are nearer.
			} else {
				if (NumFoundLights < count) {
					lights[NumFoundLights] = light;
					distances[NumFoundLights] = distance;
					if (Unknown006C2630 > distance) {
						Unknown006C2630 = distance;
						FarthestDistance = distance;
						FarthestLight = NumFoundLights;
					}
					NumFoundLights++;
				} else {
					lights[FarthestLight] = light;
					distances[FarthestLight] = distance;
					for (int i = 0; i < NumFoundLights; i++) {
						if (distances[i] > distance)
							FarthestLight = i;
					}
					Unknown006C2630 = distances[FarthestLight];
					FarthestDistance = Unknown006C2630;
				}
			}
		}
	}
}

// 0x005182E0
void mcLevel::RemoveLight(mcLight *light)
{
	mcLight **link = &Lights[light->Cell];
	while (*link) {
		if (*link == light) {
			*link = light->Next;
			delete light;
			return;
		}
		link = &(*link)->Next;
	}
	Errorf("Failed to find light");
}

// 0x00518330
bool mcLevel::IsInside(const Vector3 &position) const
{
	if (position.x > Min.x && position.x < Max.x && position.z > Min.z && position.z < Max.z)
		return true;
	return false;
}

// 0x00518380
void mcLevel::SetFrameRate(int rate)
{
	if (Pvs)
		Pvs->SetFrameRate(rate);
}

// 0x005183A0
void mcLevel::ShowAll()
{
	for (int i = 0; i < NumHoods; i++) {
		mcHood &hood = Hoods[i];
		int j;
		for (j = 0; j < hood.NumUnique; j++)
			hood.Unique[j]->Show();
		for (j = 0; j < hood.NumInstances; j++)
			hood.Instances[j]->Show();
	}
}

// 0x00518420
void mcLevel::LoadGlobalLighting(const char *path)
{
	Stream *stream = ASSETP->Open(path, "global_lighting", "gt", false, true);
	if (!stream) {
		Errorf("could not open global lighting file");
		Ambient.Set(0.1f, 0.1f, 0.1f);
		DirectionalColor.Set(0.1f, 0.1f, 0.1f);
		DirectionalDirection.Set(0.1f, 0.1f, 0.1f);
	} else {
		Ambient.Zero();
		DirectionalColor.Zero();
		datTokenizer tokenizer("global_lighting", stream);
		char token[256];
		while (tokenizer.GetToken(token, sizeof(token))) {
			// The brightest one counts.
			Vector3 color;
			if (strcmp(token, "ambient") == 0) {
				tokenizer.MatchToken("{");
				tokenizer.MatchToken("color:");
				tokenizer.GetVector(color);
				tokenizer.MatchToken("}");
				if (color.Mag2() > Ambient.Mag2())
					Ambient = color;
			} else if (strcmp(token, "directional") == 0) {
				tokenizer.MatchToken("{");
				tokenizer.MatchToken("color:");
				tokenizer.GetVector(color);
				tokenizer.MatchToken("direction:");
				if (color.Mag2() > DirectionalColor.Mag2()) {
					DirectionalColor = color;
					tokenizer.GetVector(DirectionalDirection);
				} else {
					tokenizer.GetVector(color);
				}
				tokenizer.MatchToken("}");
			} else {
				Quitf("bad global lighting file");
			}
		}
		stream->Close();
	}
	DirectionalDirection.Normalize();
}

// 0x005186E0
void mcLevel::LoadSoundRefs(const char *path)
{
	Stream *stream = ASSETP->Open(path, Name, "sndref", false, true);
	if (!stream) {
		Warningf("could not open sound reference file");
		return;
	}
	datTokenizer tokenizer(Name, stream);
	tokenizer.MatchToken("num_sound_refs:");
	NumSoundRefs = tokenizer.GetInt();
	char tunePath[256];
	strcpy(tunePath, "tune/audio/");
	strcat(tunePath, path);
	if (NumSoundRefs > 0) {
#line 1470
		SoundRefs = NEW mcSoundRefs;
		SoundRefs->Load(tokenizer, tunePath, NumSoundRefs);
	}
	stream->Close();
}

// 0x00518810
mcLevel::mcLevel()
{
	LEVEL = this;
	mcLight::InitTextures();
	Name = 0;
	NumHoods = 0;
	Hoods = 0;
	Pvs = 0;
	UsePvs = true;
	DrawDistance = 150.0f;
	Min.Zero();
	Max.Zero();
	NumCells = 0;
	CellsX = 0;
	CellsZ = 0;
	Lights = 0;
	Camera = 0;
	View = 0;
	FirstCellX = 0;
	FirstCellZ = 0;
	Ambient.Zero();
	DirectionalColor.Zero();
	DirectionalDirection.Zero();
	NumSoundRefs = 0;
	SoundRefs = 0;
	EnvMap = 0;
}

// 0x00518910
void mcLevel::Load(const char *city)
{
	Name = StringDuplicate(city, "level.cpp", 196);
	formatf(Folder, sizeof(Folder), "city\\%s", Name);
	formatf(PropFolder, sizeof(PropFolder), "%s\\models", Folder);
	Stream *stream = ASSETP->Open(Folder, Name, "lvl", false, true);
	if (!stream)
		Quitf("could not open level: %s", Name);
	datTokenizer tokenizer(Name, stream);
	Printf("Loading Level: %s...\n", Name);
	char token[256];
	while (tokenizer.GetToken(token, sizeof(token))) {
		if (strcmp("numhoods:", token) == 0) {
			tokenizer.GetToken(token, sizeof(token));
			NumHoods = atoi(token);
#line 223
			Hoods = NEW mcHood[NumHoods];
		} else if (strcmp("hood", token) == 0) {
			tokenizer.GetToken(token, sizeof(token));
			int hood = atoi(token);
			if (hood >= NumHoods)
				Quitf("error, hood out of range");
			tokenizer.GetToken(token, sizeof(token));
			if (strcmp(token, "{") != 0)
				Quitf("error processing level %s", Name);
			tokenizer.GetToken(token, sizeof(token));
			if (strcmp(token, "name:") != 0)
				Quitf("error processing level %s", Name);
			tokenizer.GetToken(token, sizeof(token));
			Hoods[hood].Init(token);
			tokenizer.GetToken(token, sizeof(token));
			if (strcmp(token, "}") != 0)
				Quitf("error processing level %s", Name);
		} else if (strcmp("extents_min", token) == 0) {
			tokenizer.MatchToken("{");
			tokenizer.GetVector(Min);
			tokenizer.MatchToken("}");
		} else if (strcmp("extents_max", token) == 0) {
			tokenizer.MatchToken("{");
			tokenizer.GetVector(Max);
			tokenizer.MatchToken("}");
		} else if (strcmp("dimensions", token) == 0) {
			tokenizer.MatchToken("{");
			CellsX = tokenizer.GetInt();
			CellsZ = tokenizer.GetInt();
			tokenizer.MatchToken("}");
			NumCells = CellsX * CellsZ;
		} else if (strcmp("props", token) == 0) {
			tokenizer.MatchToken("{");
			tokenizer.MatchToken("}");
		}
	}
	stream->Close();
	PositionToCell(Min, FirstCellX, FirstCellZ);

	Printf("\tLoading Hoods (%d total)...\n", NumHoods);
	for (int i = 0; i < NumHoods; i++) {
		if (CurrentRace.Hoods[i]) {
			Printf("\t\tLoading hood %d: %s....\n", i, Hoods[i].Name);
			Hoods[i].Load(Folder);
		}
	}

	Printf("\tLoading PVS\n");
	if (!datArgParser::Get("nopvs")) {
#line 317
		Pvs = NEW mcPVS;
		UsePvs = Pvs->Load();
		if (!UsePvs) {
			delete Pvs;
			Pvs = 0;
		}
	}
	if (!EnvMap) {
#line 333
		EnvMap = NEW mcEnvMap;
		EnvMap->Init();
	}
	ShowAll();
#line 342
	Lights = NEW mcLight *[GetNumCells()];
	memset(Lights, 0, NumCells * sizeof(mcLight *));
	LoadSoundRefs(Folder);
}

// 0x00518EA0
void mcLevel::LoadConditions()
{
	char path[256];
	formatf(path, sizeof(path), "%s/%s_%s", Folder, CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
	Displayf("\tLoading condition: %s_%s", CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
	LoadGlobalLighting(path);
	char name[256];
	formatf(name, sizeof(name), "%s_%s_%s", Name, CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
	Conditions.Init(name);
	Conditions.Load();
	if (EnvMap) {
		EnvMap->SetName(name);
		EnvMap->Load();
		EnvMap->LoadTextures();
	}
	Skyhat.Init(path, CurrentRace.City, CurrentRace.TimeOfDay, CurrentRace.Weather);
	Skyhat.Load();
}

// 0x00518FD0
void mcLevel::GetCell(const Vector3 &position, int &x, int &z) const
{
	PositionToCell(position, x, z);
	x -= FirstCellX;
	z -= FirstCellZ;
}

// 0x00519010
void mcLevel::GetCellCenter(int x, int z, Vector3 &center) const
{
	CellToPosition(x + FirstCellX, z + FirstCellZ, center);
}

// 0x00519040
void mcLevel::FindLights(const Vector3 &position, mcLight **lights, int count)
{
	float *distances = (float *)_alloca(count * sizeof(float));
	memset(lights, 0, count * sizeof(mcLight *));
	FarthestLight = 0;
	NumFoundLights = 0;
	Unknown006C2630 = 0.0f;
	FarthestDistance = 999999.0f;

	int x, z;
	GetCell(position, x, z);
	int minX = x - 1;
	int maxX = x + 1;
	int minZ = z - 1;
	int maxZ = z + 1;
	minX = minX < 0 ? 0 : minX;
	if (maxX >= CellsX)
		maxX = CellsX - 1;
	minZ = minZ < 0 ? 0 : minZ;
	if (maxZ >= CellsZ)
		maxZ = CellsZ - 1;
	for (z = minZ; z <= maxZ; z++) {
		for (x = minX; x <= maxX; x++)
			FindLightsInCell(x, z, position, lights, distances, count);
	}
}

// 0x00519140
mcLight *mcLevel::AddLight(const Matrix34 &matrix, mcLightType *type)
{
	int x, z;
	GetCell(matrix.d, x, z);
	short cell = z * CellsX + x;
#line 1148
	return Lights[cell] = NEW mcLight(matrix, type, Lights[cell], cell);
}

// 0x005191D0
mcLevel::~mcLevel()
{
	delete SoundRefs;
	delete EnvMap;
	if (Lights) {
		for (int i = 0; i < NumCells; i++)
			delete Lights[i];
		delete[] Lights;
	}
	delete Pvs;
	delete[] Hoods;
	if (Name)
		delete Name;
	mcLight::FreeTextures();
	LEVEL = 0;
}

// 0x005192E0
int mcLevel::GetCellIndex(const Vector3 &position) const
{
	int x, z;
	GetCell(position, x, z);
	if (x >= 0 && x < CellsX && z >= 0 && z < CellsZ)
		return CellsX * z + x;
	return -1;
}

// 0x00519330
Vector4 mcLevel::FUN_00519330(int count, const Vector3 &position)
{
	mcLight *lights[20];
	FindLights(position, lights, count);
	Vector4 color(Conditions.AmbientLight);
	for (int i = 0; i < count; i++) {
		mcLight *light = lights[i];
		if (light && !(light->Position.y < position.y)) {
			float dx = light->Position.x - position.x;
			float dy = light->Position.y - position.y;
			float dz = light->Position.z - position.z;
			float radius = Conditions.AmbientTweakRadius;
			float intensity = 1.0f - (dx * dx + dy * dy + dz * dz) / (radius * radius);
			if (intensity < 0.0f)
				intensity = 0.0f;
			else if (intensity > 1.0f)
				intensity = 1.0f;
			intensity *= Conditions.AmbientTweakConstant;
			Vector4 add;
			add = light->Type->Color;
			add.Scale(intensity);
			color.Add(add);
		}
	}
	if (color.x > 1.0f)
		color.x = 1.0f;
	if (color.y > 1.0f)
		color.y = 1.0f;
	if (color.z > 1.0f)
		color.z = 1.0f;
	return color;
}


// 0x005198F0
Vector4 mcLevel::GetLight(const Vector3 &position, float brightness, int count)
{
	mcLight *lights[20];
	FindLights(position, lights, 2);
	int i;
	for (i = 0; i < 2; i++) {
		if (lights[i])
			lights[i]->Apply(i, position, brightness);
	}
	FindLights(position, lights, count);
	Vector4 color(Conditions.AmbientLight);
	for (i = 0; i < count; i++) {
		mcLight *light = lights[i];
		if (light && !(light->Position.y < position.y)) {
			float dx = light->Position.x - position.x;
			float dy = light->Position.y - position.y;
			float dz = light->Position.z - position.z;
			float radius = Conditions.AmbientTweakRadius;
			float intensity = 1.0f - (dx * dx + dy * dy + dz * dz) / (radius * radius);
			if (intensity < 0.0f)
				intensity = 0.0f;
			else if (intensity > 1.0f)
				intensity = 1.0f;
			Vector4 add;
			add = light->Type->Color;
			add.Scale(intensity * (light->Type->Intensity * 0.02f) * Conditions.AmbientTweakConstant);
			color.Add(add);
		}
	}
	color.Scale(brightness);
	if (color.x > 1.0f)
		color.x = 1.0f;
	if (color.y > 1.0f)
		color.y = 1.0f;
	if (color.z > 1.0f)
		color.z = 1.0f;
	SetSun(2);
	gfxRenderState::SetAmbient(PackColor((const Vector3 &)color));
	return color;
}

// 0x00519FB0
Vector4 mcLevel::GetVehicleLight(const Vector3 &position)
{
	return GetLight(position, Conditions.AmbientVehicleModifier, 4);
}
