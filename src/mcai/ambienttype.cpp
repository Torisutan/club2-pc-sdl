// What all vehicles of a kind have in common. The names of the tuning values are in the exe, all others are ours.
#include "mcai/ambientvehicle.h"

#include <math.h>
#include <string.h>

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/parser.h"
#include "data/qsort.h"
#include "gfx/cubemap.h"
#include "gfx/material.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "mceffects/carreflection.h"
#include "mcaudio/impactsound.h"
#include "mclevel/envmap.h"
#include "mclevel/level.h"
#include "model/getpivot.h"
#include "ph/archmgr.h"
#include "ph/bound.h"
#include "ph/boundbox.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"


extern int Ps2PositionBits;

static const char *BodySuffixes[aiAmbientVehicleType::NumLods] = { "_BODY_H", "_BODY_M", "_BODY_L" };	// 0x00662CD8
static const char *TrailerSuffixes[aiAmbientVehicleType::NumLods] = { "_TRAILER_H", "_TRAILER_M", "_TRAILER_L" };	// 0x00662CE4
static const char *HeadLightNames[2] = { "HLIGHTGLOW0", "HLIGHTGLOW1" };	// 0x00662CF0
static const char *TailLightNames[2] = { "TLIGHT0", "TLIGHT1" };	// 0x00662CF8
static const char *LeftLightNames[2] = { "SLIGHT_LEFTFRONT", "SLIGHT_LEFTREAR" };	// 0x00662D00
static const char *RightLightNames[2] = { "SLIGHT_RIGHTFRONT", "SLIGHT_RIGHTREAR" };	// 0x00662D08
static const char *SirenNames[10] = { "coplight0", "coplight1", "coplight2", "coplight3", "coplight4", "coplight5", "coplight6", "coplight7",
	"coplight8", "coplight9" };                          // 0x00662D10
static const char *SirenGeometryNames[10] = { "coplightgeom0", "coplightgeom1", "coplightgeom2", "coplightgeom3", "coplightgeom4",
	"coplightgeom5", "coplightgeom6", "coplightgeom7", "coplightgeom8", "coplightgeom9" };	// 0x00662D38
static const char *SirenShellNames[2] = { "coplightshellgeom0", "coplightshellgeom1" };	// 0x00662D60

Vector2 SteerDirections[512];                            // 0x0069B7A8, x and z

// What Begin changes and End restores.
static bool VehicleSavedZTest;                                  // 0x0069B790
static gfxBlendSet VehicleSavedBlend;                           // 0x0069B794
static bool VehicleSavedZWrite;                                 // 0x0069B798
static gfxCullMode VehicleSavedCull;                            // 0x0069B79C
static unsigned char VehicleSavedAlphaRef;                      // 0x0069B7A0

// 0x004F3490
static int CompareVehicles(const void *a, const void *b)
{
	return *(aiAmbientVehicle *const *)a < *(aiAmbientVehicle *const *)b ? -1 : 1;
}

// 0x004F34B0
int aiAmbientVehicleType::AddInstance()
{
	if (Kind == KIND_18WHEELER) {
		NumInstances++;
		return NumInstances - 1;
	}
	return NumInstances;
}

// 0x004F34D0
void aiAmbientVehicleType::RemoveInstance(int index)
{
	if (Kind == KIND_18WHEELER) {
		if (index >= 0)
			NumInstances--;
	} else {
		NumInstances = 0;
	}
}

// 0x004F3500
void aiAmbientVehicleType::FindKind()
{
	if (strstr(Name, "bus"))
		Kind = KIND_BUS;
	else if (strstr(Name, "taxi"))
		Kind = KIND_TAXI;
	else if (strstr(Name, "truck"))
		Kind = KIND_TRUCK;
	else if (strstr(Name, "ambulance"))
		Kind = KIND_AMBULANCE;
	else if (strstr(Name, "fire"))
		Kind = KIND_FIRETRUCK;
	else if (strstr(Name, "18wheeler"))
		Kind = KIND_18WHEELER;
	else
		Kind = KIND_CAR;
}

// 0x004F35C0
void aiAmbientVehicleType::LoadModels()
{
	int i;
	for (i = 0; i < NumLods; i++) {
		char name[100];
		formatf(name, sizeof(name), "%s%s", Name, BodySuffixes[i]);
		Models[i] = gfxGetModel("model", name, 0, 0x112);
		formatf(name, sizeof(name), "%s%s", Name, TrailerSuffixes[i]);
		TrailerModels[i] = gfxGetModel("model", name, gfxModel::Binary, 0x112);
	}
	// A model that is missing is the same as the next better or simpler one.
	for (i = NumLods - 2; i >= 0; i--) {
		if (!Models[i]) {
			Models[i] = Models[i + 1];
			if (Models[i])
				Models[i]->RefCount++;
		}
		if (!TrailerModels[i]) {
			TrailerModels[i] = TrailerModels[i + 1];
			if (TrailerModels[i])
				TrailerModels[i]->RefCount++;
		}
	}
	for (i = 1; i < NumLods; i++) {
		if (!Models[i]) {
			Models[i] = Models[i - 1];
			if (Models[i])
				Models[i]->RefCount++;
		}
		if (!TrailerModels[i]) {
			TrailerModels[i] = TrailerModels[i - 1];
			if (TrailerModels[i])
				TrailerModels[i]->RefCount++;
		}
	}
}

// 0x004F36D0
void aiAmbientVehicleType::ChangeTexture()
{
	if (!CurrentTexture)
		return;
	bool found = false;
	for (int i = 0; i < NumLods; i++) {
		gfxModel *model = Models[i];
		gfxShader **shaders = model->Shaders;
		for (int j = 0; j < model->ShaderCount; j++) {
			if (shaders[j]->Texture0 == CurrentTexture) {
				shaders[j]->Texture0 = Textures[TextureIndex];
				found = true;
			}
		}
	}
	if (found) {
		CurrentTexture = Textures[TextureIndex];
	} else {
		Warningf("Failed to change palette");
		CurrentTexture = 0;
	}
}

// 0x004F3790
void aiAmbientVehicleType::RestoreTexture()
{
	if (!CurrentTexture)
		return;
	for (int i = 0; i < NumLods; i++) {
		gfxModel *model = Models[i];
		gfxShader **shaders = model->Shaders;
		for (int j = 0; j < model->ShaderCount; j++) {
			if (shaders[j]->Texture0 == Textures[TextureIndex])
				shaders[j]->Texture0 = FirstTexture;
		}
	}
	Warningf("Didn't find it");
}

// 0x004F3840
void aiAmbientVehicleType::FileIO(datParser &parser)
{
	parser.AddValue("CenterOfGravity", &CenterOfGravity);
	parser.AddValue("SuspensionTension", &SuspensionTension);
	parser.AddValue("SuspensionDamping", &SuspensionDamping);
	parser.AddValue("SuspensionTravel", &SuspensionTravel);
	parser.AddValue("TireGrip", &TireGrip);
	parser.AddValue("TireTension", &TireTension);
	parser.AddValue("TireDamping", &TireDamping);
	parser.AddValue("TireStretch", &TireStretch);
	parser.AddValue("SpeedCoeff", &SpeedCoeff);
	parser.AddValue("ImpulseLimit", &ImpulseLimit);
	parser.AddValue("CollideFriction", &CollideFriction);
	parser.AddValue("CollideElasticity", &CollideElasticity);
	parser.AddString("SoundDrive", SoundDrive, sizeof(SoundDrive));
	parser.AddValue("SoundDriveVolume", &SoundDriveVolume);
	parser.AddValue("SoundDriveInnerRadius", &SoundDriveInnerRadius);
	parser.AddValue("SoundDriveOuterRadius", &SoundDriveOuterRadius);
	parser.AddValue("SoundDriveDriveIdle", &SoundDriveDriveIdle);
	parser.AddValue("SoundDriveDriveFast", &SoundDriveDriveFast);
	parser.AddString("SoundHorn", SoundHorn, sizeof(SoundHorn));
	parser.AddString("SoundHornLoop", SoundHornLoop, sizeof(SoundHornLoop));
	parser.AddValue("SoundHornVolume", &SoundHornVolume);
	parser.AddValue("SoundHornInnerRadius", &SoundHornInnerRadius);
	parser.AddValue("SoundHornOuterRadius", &SoundHornOuterRadius);
	parser.AddString("SoundSpecial1", SoundSpecial1, sizeof(SoundSpecial1));
	parser.AddString("SoundSpecial2", SoundSpecial2, sizeof(SoundSpecial2));
	parser.AddValue("SoundSpecialVolume", &SoundSpecialVolume);
	parser.AddValue("HornTune1", HornTune1, NumHornTimes);
	parser.AddValue("SoundSkidPitchScale", &SoundSkidPitchScale);
	parser.AddValue("SoundSkidPitchMin", &SoundSkidPitchMin);
	parser.AddValue("SoundSkidPitchMax", &SoundSkidPitchMax);
	parser.AddValue("SoundSkidVolumeScale", &SoundSkidVolumeScale);
	parser.AddValue("SoundSkidVolumeMin", &SoundSkidVolumeMin);
	parser.AddValue("SoundSkidVolumeMax", &SoundSkidVolumeMax);
	if (ImpactSound)
		ImpactSound->FileIO(*parser.AddParser("ImpactSound"));
}

// 0x004F3BD0
void aiAmbientVehicleType::InitPhysics()
{
	phArchetype *archetype = Archetypes[0];
	float mass = archetype->GetMass();
	Weight = archetype->GetGravityScale() * mass * 9.8f;
	SuspensionSpring = Weight * SuspensionTension / NumWheels / SuspensionTravel;
	float load = Weight / NumWheels;                     // for each wheel
	SuspensionDamper = 2.0f * sqrtf(SuspensionSpring * load) * SuspensionDamping;
	TireSpring = 2.0f * (TireTension / TireStretch * load);
	TireDamper = 2.0f * sqrtf(TireSpring * load) * TireDamping;
	BreakImpulse2 = ImpulseLimit * ImpulseLimit;

	CenterHeight = Archetypes[0]->GetBound()->Offset.y * CenterOfGravity;
	Vector3 center(0.0f, CenterHeight, 0.0f);
	Archetypes[0]->GetBound()->SetCentroid(center);
	Material.SetFriction(CollideFriction);
	Material.SetElasticity(CollideElasticity);

	Vector3 points[2 * MaxWheels];
	int count = 0;
	for (int i = 0; i < NumWheels; i++) {
		Vector3 position = WheelPositions[i];
		Vector3 top, bottom;
		position.y = 0.0f;
		top.AddScaled(position, YAXIS, 0.5f);
		points[count++] = top;
		bottom.AddScaled(position, YAXIS, -(SuspensionTravel + 0.05f));
		points[count++] = bottom;
	}
	Vector3 max, min;
	ComputeBoundSphere(count, points, sizeof(Vector3), &min, &max, &BoundCenter, &BoundRadius);
	BoundHalfSize = BoundCenter - min;
	BoundHalfSize.TakeMax(max - BoundCenter);
}

// 0x004F3E90
void aiAmbientVehicleManager::Begin(int pass)
{
	switch (pass) {
	case 1:
		VehicleSavedBlend = gfxRenderState::GetBlendSet();
		gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
		break;
	case 0x20:
		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
		gfxRenderState::SetLighting(true);
		if (LEVEL->EnvMap)
			LEVEL->EnvMap->SetTexture(1, 0);
		mcCarReflection::Begin(3);
		gfxCubeMap::BeginReflection(true);
		break;
	case 0x10:
		VehicleSavedBlend = gfxRenderState::GetBlendSet();
		VehicleSavedZTest = gfxRenderState::GetZTestEnable();
		VehicleSavedZWrite = gfxRenderState::GetZWriteEnable();
		VehicleSavedAlphaRef = gfxRenderState::GetAlphaRef();
		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
		gfxRenderState::SetZTestEnable(true);
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::SetAlphaRef(0);
		break;
	case 0x40:
		gfxRenderState::SetLighting(false);
		gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetZTestEnable(true);
		gfxRenderState::SetZWriteEnable(false);
		VehicleSavedCull = gfxRenderState::GetCull();
		gfxRenderState::SetCull(gfxCullNone);
		break;
	}
	gfxRenderState::SetCull(gfxCullNone);
}

// 0x004F4020
void aiAmbientVehicleManager::End(int pass)
{
	switch (pass) {
	case 1:
		gfxRenderState::SetBlendSet(VehicleSavedBlend, 128);
		break;
	case 0x20:
		gfxRenderState::SetLighting(false);
		gfxCubeMap::EndReflection();
		mcCarReflection::End();
		break;
	case 0x10:
		gfxRenderState::SetBlendSet(VehicleSavedBlend, 128);
		gfxRenderState::SetZTestEnable(VehicleSavedZTest);
		gfxRenderState::SetZWriteEnable(VehicleSavedZWrite);
		gfxRenderState::SetAlphaRef(VehicleSavedAlphaRef);
		break;
	case 0x40:
		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
		gfxRenderState::SetZWriteEnable(true);
		gfxRenderState::SetCull(VehicleSavedCull);
		break;
	}
	gfxRenderState::SetCull(gfxCullClockwise);
}

// 0x004F4150
void aiAmbientVehicleLists::Sort()
{
	for (int i = 0; i < NumLists; i++) {
		if (Lists[i].Vehicles.GetCount() > 0)
			ageQsort(&Lists[i].Vehicles[0], Lists[i].Vehicles.GetCount(), sizeof(aiAmbientVehicle *), CompareVehicles);
	}
}

// 0x004F4190
void aiAmbientVehicleType::Unload()
{
	if (!Loaded) {
		Quitf("UnLoading an Ambient Type that has not yet loaded or already unloaded");
		return;
	}
	Loaded = false;
	int i, j;
	for (i = 0; i < NumArchetypes; i++)
		Archetypes[i]->Release();
	delete[] Archetypes;
	NumArchetypes = 0;

	RestoreTexture();
	gfxReleaseTexture(FirstTexture);
	for (i = 0; i < NumTextures; i++) {
		if (Textures[i])
			gfxReleaseTexture(Textures[i]);
	}
	delete[] Textures;
	Textures = 0;

	for (i = 0; i < NumLods; i++) {
		if (Models[i])
			gfxReleaseModel(Models[i]);
		if (TrailerModels[i])
			gfxReleaseModel(TrailerModels[i]);
		for (j = 0; j < MaxWheels; j++) {
			if (WheelModels[i][j])
				gfxReleaseModel(WheelModels[i][j]);
		}
	}
	gfxReleaseTexture(Unknown4A8[0]);
	gfxReleaseTexture(Unknown4A8[1]);
	gfxReleaseTexture(Unknown4A8[2]);
	gfxReleaseTexture(Unknown4A8[3]);
	for (i = 0; i < 4; i++)
		gfxReleaseModel(Unknown5E4[i]);
	for (i = 0; i < 4; i++)
		gfxReleaseModel(Unknown5C0[i]);
	for (i = 0; i < 2; i++)
		gfxReleaseModel(Unknown5D0[i]);
	gfxReleaseModel(Unknown4BC);
	delete ImpactSound;
	ImpactSound = 0;
	for (i = 0; i < aiAmbientVehicleLists::NumLists; i++)
		Lists[i].Vehicles.Clear();
}

// 0x004F4390
void aiAmbientVehicleType::Load(short count)
{
	if (Loaded) {
		Quitf("The Ambient Type has already been initialized");
		return;
	}
	Loaded = true;
	int quality = Ps2PositionBits;
	Ps2PositionBits = 16;
	LoadModels();

	const int maxTextures = 8;
#line 536
	Textures = NEW gfxTexture *[maxTextures];
	unsigned char numTextures;
	for (numTextures = 0; numTextures < maxTextures; numTextures++) {
		char textureName[256];
		formatf(textureName, sizeof(textureName), "%s-%c", Name, 'a' + numTextures);
		Textures[numTextures] = gfxGetTexture(textureName, true, true);
		if (!Textures[numTextures])
			break;
	}
	if (numTextures > 0) {
		CurrentTexture = FirstTexture = gfxGetTexture(Name, true, false);
		NumTextures = numTextures;
		ChangeTexture();
	} else {
		CurrentTexture = 0;
	}

	int i;
	char name[100];
	NumWheels = 0;
	for (i = 0; i < MaxWheels; i++) {
		Matrix34 pivot;
		formatf(name, sizeof(name), "WHL%d", i);
		if (GetPivot(pivot, Name, name)) {
			WheelPositions[NumWheels] = pivot.d;
			int wheel = i & 0xfffe;                      // the right one has the model of the left one
			for (int lod = 0; lod <= 1; lod++) {
				if (lod == 0)
					formatf(name, sizeof(name), "%s_WHL%d_H", Name, wheel);
				else
					formatf(name, sizeof(name), "%s_WHL%d_M", Name, wheel);
				WheelModels[lod][NumWheels] = gfxGetModel("model", name, gfxModel::Binary, 0x112);
			}
			NumWheels++;
		}
	}
	for (i = 0; i < 2; i++) {
		formatf(name, sizeof(name), "%s_blightgeom%d_h", Name, i);
		Unknown5E4[i] = gfxGetModel("model", name, 0, 0x112);
	}
	for (i = 0; i < 2; i++) {
		formatf(name, sizeof(name), "%s_hlightgeom%d_h", Name, i);
		Unknown5E4[2 + i] = gfxGetModel("model", name, 0, 0x112);
	}
	formatf(name, sizeof(name), "%s_shadow_l", Name);
	Unknown4BC = gfxGetModel("model", name, 0, 0x112);

	if (WheelPositions[0].y != 0.0f)
		WheelSpin = 512.0f / (WheelPositions[0].y * (2 * PI));
	AxleOffset = -WheelPositions[0].z;
	Vector2 left(WheelPositions[0].x, AxleOffset + WheelPositions[0].z);
	Vector2 right(WheelPositions[1].x, AxleOffset + WheelPositions[1].z);
	Unknown320 = 1.0f / (left.Mag() + right.Mag());

	Unknown4A8[0] = gfxGetTexture("fx_hlight_glow", false, false);
	Unknown4A8[1] = gfxGetTexture("fx_hlight_star", false, false);
	Unknown4A8[2] = gfxGetTexture("fx_hlight_reflect", false, false);
	Unknown4A8[3] = gfxGetTexture("fx_rearlight_glow", false, false);

	for (i = 0; i < 2; i++) {
		if (GetPivot(LightMatrices[0][i], Name, HeadLightNames[i]))
			HasLights |= 1;
		if (GetPivot(LightMatrices[1][i], Name, TailLightNames[i]))
			HasLights |= 2;
		if (GetPivot(LightMatrices[2][i], Name, LeftLightNames[i]))
			HasLights |= 4;
		if (GetPivot(LightMatrices[3][i], Name, RightLightNames[i]))
			HasLights |= 8;
	}

	float sirenAngles[10] = { 0.0f, PI * 0.5f, PI, PI * 1.5f, 0.0f, PI * 0.5f, PI, PI * 1.5f, 0.0f, PI * 0.5f };
	NumSirens = 0;
	Unknown5DC = 0;
	Unknown5E0 = 0;
	char sirenName[64];
	for (i = 0; i < 4; i++) {
		if (GetPivot(SirenMatrices[NumSirens], Name, SirenGeometryNames[i])) {
			SirenMatrices[NumSirens].RotateY(sirenAngles[i]);
			formatf(sirenName, sizeof(sirenName), "%s_%s_h", Name, SirenNames[i]);
			gfxModel *model = gfxGetModel(sirenName, 0x112, 0x112);
			if (model)
				SirenColors[NumSirens] = model->Shaders[0]->Material->Diffuse;
			else
				SirenColors[NumSirens].Set(1.0f);
			gfxReleaseModel(model);
			NumSirens++;
		}
		formatf(sirenName, sizeof(sirenName), "%s_%s_h", Name, SirenGeometryNames[i]);
		Unknown5C0[Unknown5DC] = gfxGetModel(sirenName, 0x112, 0x112);
		if (Unknown5C0[Unknown5DC])
			Unknown5DC++;
	}
	for (i = 0; i < 2; i++) {
		formatf(sirenName, sizeof(sirenName), "%s_%s_h", Name, SirenShellNames[i]);
		Unknown5D0[i] = gfxGetModel(sirenName, 0x112, 0x112);
		if (Unknown5D0[i])
			Unknown5E0++;
	}

	if (Kind == KIND_18WHEELER) {
		// Each truck has its own, because the bound moves with the trailer.
		NumArchetypes = count + 10;
#line 705
		Archetypes = NEW phArchetype *[NumArchetypes];
		formatf(name, sizeof(name), "%s_BOUND", Name);
		Archetypes[0] = phArchetypeMgr::GetInstance()->GetArchetype(name, true, 0, phArchetype::ARCHETYPE_PHYS);
		Archetypes[0]->AddRef();
		BoundOffset.Set(Archetypes[0]->GetBound()->Offset);
		for (i = 1; i < NumArchetypes; i++) {
			phBound *bound = Archetypes[0]->GetBound();
			phBound *copy;
			switch (bound->GetType()) {
			case phBound::BOX:
#line 723
				copy = NEW phBoundBox;
				break;
			case phBound::COMPOSITE:
#line 727
				copy = NEW phBoundComposite(static_cast<phBoundComposite *>(bound)->GetNumBounds());
				break;
			default:
				Errorf("aiAmbientType:: bound type %d not supported", bound->GetType());
				copy = 0;
				break;
			}
			copy->Copy(Archetypes[0]->GetBound());
			Archetypes[i] = phArchetypeMgr::GetInstance()->CreateArchetype(copy, name, false, phArchetype::ARCHETYPE_PHYS,
				phArchetype::DefaultDensity);
			Archetypes[i]->AddRef();
		}
	} else {
		NumArchetypes = 1;
#line 749
		Archetypes = NEW phArchetype *[1];
		formatf(name, sizeof(name), "%s_BOUND", Name);
		Archetypes[0] = phArchetypeMgr::GetInstance()->GetArchetype(name, true, 0, phArchetype::ARCHETYPE_PHYS);
		Archetypes[0]->AddRef();
		BoundOffset.Set(Archetypes[0]->GetBound()->Offset);
	}

	Vector3 max = Archetypes[0]->GetBound()->Max;
	Vector3 min = Archetypes[0]->GetBound()->Min;
	parFileIO::Load();
	float halfWidth = (max.x - min.x) * 0.5f;
	HalfSize.x = halfWidth;
	float halfLength = (max.z - min.z) * 0.5f;
	HalfSize.y = halfLength;
	Height = max.y - min.y;
	Unknown1C0 = max.z;
	FrontLength = -min.z;
	Unknown1D8 = halfWidth * halfWidth + halfLength * halfLength;
	Radius = sqrtf(Unknown1D8);
	if (Kind == KIND_18WHEELER) {
		Radius *= 1.5f;
		Unknown1D8 = Radius * Radius;
		Warningf("Adjusting Semi Truck Radius ");
	}

	Material.SetName(Name);
	Material.SetFriction(CollideFriction);
	Material.SetElasticity(CollideElasticity);
	for (i = 0; i < NumArchetypes; i++)
		Archetypes[i]->GetBound()->SetMaterial(&Material);

	float cameraHeight = 5.0f;
	datArgParser::Get("camambcollideheight", 0, cameraHeight);
	for (i = 0; i < NumArchetypes; i++) {
		Archetypes[i]->SetTypeFlags(0x100, true);
		Archetypes[i]->SetTypeFlags(0x8000, true);
		Archetypes[i]->SetIncludeFlags(0x4000, true);
		phBound *bound = Archetypes[i]->GetBound();
		if (bound) {
			if (bound->Max.y - bound->Min.y > cameraHeight)
				Archetypes[i]->SetTypeFlags(0x10000, true);
			else
				Archetypes[i]->SetTypeFlags(0x20000, true);
		}
	}
	InitPhysics();
#line 819
	ImpactSound = NEW mcImpactSound(true);
	ImpactSound->Init();
	Ps2PositionBits = quality;
}

// 0x004F4E50
void aiAmbientVehicleType::SortLists()
{
	Lists.Sort();
}

// 0x004F4E60
void aiAmbientVehicleType::SetTexture(int index)
{
	TextureIndex = index;
	ChangeTexture();
}

// 0x004F4E80
aiAmbientVehicleManager::aiAmbientVehicleManager() : mcCullableManagerOf<aiAmbientVehicleManager>(0x71, 3, 100.0f)
{
}

// 0x004F4EC0
void aiAmbientVehicleType::Load(const char *name, short count)
{
	strncpy(Name, name, sizeof(Name) - 1);
	mcCullableType::SetName(Name);
	parFileIO::SetName(Name);
	FindKind();
	if (count > 0) {
		Lists[LIST_TRAFFIC].Vehicles.Resize(count);
		Load(count);
	}
	NumInstances = 0;
}

// 0x004F4F20
aiAmbientVehicleType::~aiAmbientVehicleType()
{
	Release();
}

// LINK merged what follows with functions of other files.
// 0x004CE3F0
mcCullableType *aiAmbientVehicleManager::Get(const char *, const char *, const char *)
{
	return 0;
}

// 0x004F4F90
aiAmbientVehicleType::aiAmbientVehicleType()
{
	Loaded = false;
	Manager = aiAmbientVehicleManager::GetInstance();
	Manager->AddType(this);
	memset(Name, 0, sizeof(Name));
	CenterOfGravity = 0.5f;
	TireGrip = 0.5f;
	SuspensionTension = 1.0f;
	SuspensionDamping = 0.05f;
	SuspensionTravel = 0.15f;
	TireTension = 1.0f;
	TireDamping = 0.1f;
	TireStretch = 0.075f;
	SpeedCoeff = 1.0f;
	ImpulseLimit = 2000.0f;
	CollideFriction = 0.25f;
	CollideElasticity = 0.4f;
	SoundDrive[0] = 0;
	SoundDriveVolume = 0.8f;
	SoundDriveInnerRadius = 5.0f;
	SoundDriveOuterRadius = 50.0f;
	SoundDriveDriveIdle = 0.75f;
	SoundDriveDriveFast = 1.5f;
	SoundHorn[0] = 0;
	SoundHornLoop[0] = 0;
	SoundHornVolume = 0.5f;
	SoundHornInnerRadius = 10.0f;
	SoundHornOuterRadius = 50.0f;
	SoundSpecial1[0] = 0;
	SoundSpecial2[0] = 0;
	SoundSpecialVolume = 1.0f;
	HornTune1[0] = -1.0f;
	SoundSkidPitchScale = 0.1f;
	SoundSkidPitchMin = 1.2f;
	SoundSkidPitchMax = 0.9f;
	SoundSkidVolumeScale = 0.07f;
	SoundSkidVolumeMin = 0.1f;
	SoundSkidVolumeMax = 0.45f;
	ImpactSound = 0;
	const float halfWidth = 0.85f;
	const float halfLength = 2.2f;
	HalfSize.x = halfWidth;
	HalfSize.y = halfLength;
	Height = 2.0f;
	Unknown1C0 = halfLength;
	FrontLength = halfLength;
	Unknown1D8 = halfWidth * halfWidth + halfLength * halfLength;
	Radius = sqrtf(halfWidth * halfWidth + halfLength * halfLength);
	Weight = 9800.0f;
	SuspensionSpring = 1000.0f;
	SuspensionDamper = 50.0f;
	TireSpring = 1000.0f;
	TireDamper = 100.0f;
	BreakImpulse2 = 4000000.0f;
	Kind = KIND_CAR;

	for (int i = 0; i < NumLods; i++) {
		Models[i] = 0;
		TrailerModels[i] = 0;
		for (int j = 0; j < MaxWheels; j++) {
			WheelModels[i][j] = 0;
			WheelPositions[j].Set(0.0f, 0.0f, 0.0f);
		}
	}
	for (int i = 0; i < 4; i++)
		Unknown5E4[i] = 0;
	Textures = 0;
	NumTextures = 0;
	TextureIndex = 0;
	FirstTexture = 0;
	CurrentTexture = 0;
	NumWheels = 0;

	for (int i = 0; i < 2; i++) {
		LightMatrices[0][i] = M34_IDENTITY;
		LightMatrices[1][i] = M34_IDENTITY;
		LightMatrices[1][i].Scale(1.0f, 1.0f, -1.0f);
		LightMatrices[2][i] = M34_IDENTITY;
		LightMatrices[3][i] = M34_IDENTITY;
	}
	LightMatrices[2][1].Scale(1.0f, 1.0f, -1.0f);
	LightMatrices[3][1].Scale(1.0f, 1.0f, -1.0f);
	HasLights = 0;
	Unknown4A8[0] = 0;
	Unknown4A8[1] = 0;
	Unknown4A8[2] = 0;
	Unknown4A8[3] = 0;

	for (int i = 0; i < 4; i++) {
		SirenColors[i].Set(1.0f);
		Unknown5C0[i] = 0;
		SirenMatrices[i].Identity();
	}
	for (int i = 0; i < 2; i++)
		Unknown5D0[i] = 0;
	CenterHeight = 1.0f;
	WheelSpin = 0.0f;
	AxleOffset = 0.0f;
	for (int i = 0; i < 512; i++) {
		float angle = i * (2 * PI / 512);
		SteerDirections[i].Set(sinf(angle), cosf(angle));
	}
	NumArchetypes = 0;
	Archetypes = 0;
	NumInstances = 0;
}

