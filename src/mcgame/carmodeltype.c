// The names are ours.
#include "mcgame/carmodeltype.h"
#include "core/new.h"
#include "core/output.h"
#include "gfx/material.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "data/random.h"
#include "data/resource.h"
#include "data/string.h"
#include "mcgame/mcdata.h"
#include "model/getpivot.h"
#include "ph/archmgr.h"
#include "ph/level.h"
#include "vehicle/sim.h"
#include <stdio.h>
#include <string.h>


// Of the engine, in files that are not done yet: what the name of a texture has to end in to get no material while a model loads,
// a guess, and 16 for vertices with whole numbers.
extern const char *DAT_0085ae58;
extern int Ps2PositionBits;

static gfxCullMode PanelSavedCull;                            // 0x00699470
static unsigned char SavedAlphaRef;                      // 0x00699474

// 0x004E16D0
void mcCarModelType::BreakAll()
{
	AllBroken = true;
	for (int i = 0; i < MaxPanels; i++) {
		if (i == PANEL_BUMPER_FRONT || i == PANEL_LEFT_FRONT || i == PANEL_RIGHT_FRONT || i == PANEL_HOOD)
			PanelStates[i] = PANEL_OFF;
		else
			PanelStates[i] = PANEL_DAMAGED;
	}
}


// 0x004E1710
void mcCarModelType::UpdatePanel(int panel, const Matrix34 &matrix, const Vector3 &velocity)
{
	if (panel < 0 || panel > MaxPanels)
		return;
	int state = PanelStates[panel];
	if (state == PANEL_WHOLE || state == PANEL_DAMAGED) {
		if (Panels[panel].Detached == true && Panels[panel].Archetype) {
			if (Panels[panel].LevelIndex != phInst::NoLevelIndex) {
				PHLEVEL->DeleteObject(Panels[panel].LevelIndex);
				Panels[panel].LevelIndex = phInst::NoLevelIndex;
			}
			Panels[panel].Detached = false;
		}
	} else if (state == PANEL_OFF) {
		if (panel == PANEL_BUMPER_FRONT || panel == PANEL_BUMPER_BACK || panel == PANEL_HOOD || panel == PANEL_LEFT_FRONT ||
			panel == PANEL_RIGHT_FRONT) {
			if (Panels[panel].Detached)
				return;
			phArchetype *archetype = Panels[panel].Archetype;
			Panels[panel].Matrix.Set(matrix);
			if (!archetype)
				return;
			Panels[panel].Detached = true;
			Matrix34 rotation;
			rotation.Identity();
			Matrix34 pivot;
			pivot.Set(Panels[panel].Pivot);
			Vector3 v;
			v.Set(pivot.d.x * 6.0f, (pivot.d.y + 0.5f) * 6.0f, pivot.d.z * 6.0f);
			rotation.Set(matrix);
			rotation.d.Set(0.0f, 0.0f, 0.0f);
			rotation.Transform(v);
			v += velocity * 0.6f;
			pivot.d.x *= 1.5f;
			pivot.d.z *= 1.5f;
			Matrix34 world;
			world.Dot(pivot, matrix);
			Panels[panel].Inst->Matrix.Set(world);
			Panels[panel].Collider->Init(Panels[panel].Inst, &Panels[panel].InertialCS, &Panels[panel].Sleep);
			Panels[panel].InertialCS.Reset();
			archetype->SetGravityScale(2.0f);
			archetype->SetIncludeFlags(2, false);
			Panels[panel].InertialCS.Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(),
				archetype->GetInvAngInertia());
			Panels[panel].InertialCS.SetVelocity(v);
			v.x = Random.frand(5.0f);
			v.y = Random.frand(5.0f);
			v.z = Random.frand(5.0f);
			Panels[panel].InertialCS.SetAngVelocity(v);
			Panels[panel].InertialCS.AddAngImpulse(v);
			v.x = Random.frand(0.0f, 360.0f) * 0.01745f;
			v.y = Random.frand(0.0f, 360.0f) * 0.01745f;
			v.z = Random.frand(0.0f, 360.0f) * 0.01745f;
			Panels[panel].InertialCS.Rotate(v);
			Panels[panel].InertialCS.AddPitchAcceleration(Random.frand(2.0f, 5.0f));
			Panels[panel].Sleep.Init(&Panels[panel].InertialCS);
			Panels[panel].Inst->SetArchetype(archetype);
			Panels[panel].Collider->Init(Panels[panel].Inst, &Panels[panel].InertialCS, &Panels[panel].Sleep);
			if (PHLEVEL)
				Panels[panel].LevelIndex = PHLEVEL->AddActiveObject(Panels[panel].Collider, false);
		}
	}
}

// 0x004E1AB0
gfxModel *mcCarModelType::GetPanelModel(int panel, int lod)
{
	if (panel < 0 || panel > MaxPanels)
		return 0;
	int state = PanelStates[panel];
	if (state == PANEL_WHOLE || state == PANEL_DAMAGED)
		return Panels[panel].Models[state][lod];
	if (state == PANEL_OFF)
		return Panels[panel].Models[mcCarPanel::DAMAGED][lod];
	return 0;
}


// 0x004E1B10
void mcCarModelType::LoadWheels(const char *folder, const char *name, bool highLods, bool all)
{
	char buffer[256];
	int wheel = 0;
	int count = CountPivots(name, "whl", 6);
	int i;
	for (i = 0; i < MaxWheels; i++) {
		if (wheel & 1 && count != 2) {
			Wheels[wheel][2] = Wheels[wheel - 1][2];
			if (Wheels[wheel][2])
				Wheels[wheel][2]->RefCount++;
			Wheels[wheel][1] = Wheels[wheel - 1][1];
			if (Wheels[wheel][1])
				Wheels[wheel][1]->RefCount++;
			Wheels[wheel][0] = Wheels[wheel - 1][0];
			if (Wheels[wheel][0])
				Wheels[wheel][0]->RefCount++;
			BrakeDiscs[wheel] = BrakeDiscs[wheel - 1];
			if (BrakeDiscs[wheel])
				BrakeDiscs[wheel]->RefCount++;
		} else {
			formatf(buffer, sizeof(buffer), "%s_whl%d_l", name, i);
			Wheels[wheel][2] = gfxGetModel(folder, buffer, 0, 0x112);
			formatf(buffer, sizeof(buffer), "%s_whl%d_m", name, i);
			Wheels[wheel][1] = gfxGetModel(folder, buffer, 0, 0x112);
			if (highLods || all || !((int)Wheels[wheel][2] | (int)Wheels[wheel][1])) {
				formatf(buffer, sizeof(buffer), "%s_whl%d_h", name, i);
				Wheels[wheel][0] = gfxGetModel(folder, buffer, 0, 0x112);
			}
			formatf(buffer, sizeof(buffer), "%s_brakedisc%d_h", name, i);
			BrakeDiscs[wheel] = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
		}
		formatf(buffer, sizeof(buffer), "%s_hub%d_h", name, i);
		Hubs[wheel] = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
		if (!((int)Wheels[wheel][0] | (int)Wheels[wheel][1] | (int)Wheels[wheel][2]))
			continue;
		wheel++;
	}
	for (i = 0; i < MaxWheels; i++) {
		for (int j = MaxLods - 2; j >= 0; j--) {
			if (!Wheels[i][j]) {
				Wheels[i][j] = Wheels[i][j + 1];
				if (Wheels[i][j])
					Wheels[i][j]->RefCount++;
			}
		}
		if (!Wheels[i][1]) {
			Wheels[i][1] = Wheels[i][0];
			if (Wheels[i][1])
				Wheels[i][1]->RefCount++;
		}
		if (!Wheels[i][2]) {
			Wheels[i][2] = Wheels[i][1];
			if (Wheels[i][2])
				Wheels[i][2]->RefCount++;
		}
		if (!Wheels[i][3]) {
			Wheels[i][3] = Wheels[i][2];
			if (Wheels[i][3])
				Wheels[i][3]->RefCount++;
		}
	}
	for (i = 0; i < MaxWheels; i++) {
		formatf(buffer, sizeof(buffer), "%s_shock%d_h", name, i);
		Shocks[i] = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
	}
	for (i = 0; i < MaxWheels; i++) {
		formatf(buffer, sizeof(buffer), "%s_arm%d_h", name, i);
		Arms[i] = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
	}
	for (i = 0; i < 2; i++) {
		formatf(buffer, sizeof(buffer), "%s_axle%d_h", name, i);
		Axles[i] = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
	}
}

// 0x004E1E40
void mcCarModelType::LoadDrivers(const char *folder, const char *name, bool highLods)
{
	char buffer[256];
	formatf(buffer, sizeof(buffer), "%s_driver_m", name);
	Drivers[1] = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
	if (highLods || !Drivers[1]) {
		formatf(buffer, sizeof(buffer), "%s_driver_h", name);
		Drivers[0] = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
	}
}

// 0x004E1EE0
void mcCarModelType::LoadLights(const char *folder, const char *name)
{
	char buffer[256];
	int i;
	NumHeadlights = 0;
	for (i = 0; i < 2; i++) {
		formatf(buffer, sizeof(buffer), "hlightgeom%d", i);
		if (PivotExists(name, buffer)) {
			GetPivot(Headlights[NumHeadlights], name, buffer);
			formatf(buffer, sizeof(buffer), "%s_hlightgeom%d_h", name, i);
			HeadlightModels[NumHeadlights] = gfxGetModel(folder, buffer, 0, 0x112);
			NumHeadlights++;
		}
	}
	NumTaillights = 0;
	for (i = 0; i < 2; i++) {
		formatf(buffer, sizeof(buffer), "tlightgeom%d", i);
		if (PivotExists(name, buffer)) {
			GetPivot(Taillights[NumTaillights], name, buffer);
			formatf(buffer, sizeof(buffer), "%s_tlightgeom%d_h", name, i);
			TaillightModels[NumTaillights] = gfxGetModel(folder, buffer, 0, 0x112);
			NumTaillights++;
		}
	}
	NumBrakelights = 0;
	for (i = 0; i < 2; i++) {
		formatf(buffer, sizeof(buffer), "blightgeom%d", i);
		if (PivotExists(name, buffer)) {
			GetPivot(Brakelights[NumBrakelights], name, buffer);
			formatf(buffer, sizeof(buffer), "%s_blightgeom%d_h", name, i);
			BrakelightModels[NumBrakelights] = gfxGetModel(folder, buffer, 0, 0x112);
			NumBrakelights++;
		}
	}
	NumReverseLights = 0;
	for (i = 0; i < 2; i++) {
		formatf(buffer, sizeof(buffer), "rlightgeom%d", i);
		if (PivotExists(name, buffer)) {
			GetPivot(ReverseLights[NumReverseLights], name, buffer);
			formatf(buffer, sizeof(buffer), "%s_rlightgeom%d_h", name, i);
			ReverseLightModels[NumReverseLights] = gfxGetModel(folder, buffer, 0, 0x112);
			NumReverseLights++;
		}
	}
	NumHeadlightGlows = 0;
	for (i = 0; i < 8; i++) {
		formatf(buffer, sizeof(buffer), "hlightglow%d", i);
		if (PivotExists(name, buffer)) {
			GetPivot(HeadlightGlows[NumHeadlightGlows], name, buffer);
			formatf(buffer, sizeof(buffer), "%s_hlightglow%d_l", name, i);
			gfxModel *model = gfxGetModel("model", buffer, 0, 0x112);
			if (model) {
				HeadlightGlowColors[NumHeadlightGlows] = model->Shaders[0]->Material->Diffuse;
				gfxReleaseModel(model);
			}
			NumHeadlightGlows++;
		}
	}

	// How far the lights of three kinds of police cars are turned.
	float copAngles[4] = { 0.0f, PI * 0.5f, PI, PI * 1.5f };
	float parisAngles[4] = { 0.0f, PI, PI, 0.0f };
	float otherAngles[4] = { 0.0f, PI * 0.5f, PI, PI * 1.5f };
	NumCopLights = 0;
	for (i = 0; i < 4; i++) {
		formatf(buffer, sizeof(buffer), "coplightgeom%d", i);
		if (PivotExists(name, buffer)) {
			GetPivot(CopLights[NumCopLights], name, buffer);
			CopLights[NumCopLights].Print(0);
			if (strcmp(name, "vp_pariscop") == 0)
				CopLights[NumCopLights].RotateY(parisAngles[NumCopLights]);
			else if (strcmp(name, "vp_cop_l") == 0)
				CopLights[NumCopLights].RotateY(copAngles[NumCopLights]);
			else
				CopLights[NumCopLights].RotateY(otherAngles[NumCopLights]);
			formatf(buffer, sizeof(buffer), "%s_coplight%d_h", name, NumCopLights);
			gfxModel *model = gfxGetModel(buffer, 0x112, 0x112);
			if (model)
				CopLightColors[NumCopLights] = model->Shaders[0]->Material->Diffuse;
			else
				CopLightColors[NumCopLights].Set(1.0f);
			gfxReleaseModel(model);
			formatf(buffer, sizeof(buffer), "%s_coplightgeom%d_h", name, i);
			CopLightModels[NumCopLights] = gfxGetModel(folder, buffer, 0, 0x112);
			NumCopLights++;
		}
	}
	NumCopLightShells = 0;
	for (i = 0; i < 2; i++) {
		formatf(buffer, sizeof(buffer), "coplightshellgeom%d", i);
		if (PivotExists(name, buffer)) {
			GetPivot(CopLightShells[i], name, buffer);
			formatf(buffer, sizeof(buffer), "%s_coplightshellgeom%d_h", name, i);
			CopLightShellModels[i] = gfxGetModel(folder, buffer, 0, 0x112);
			NumCopLightShells++;
		}
	}
	NumCopLightsRear = 0;
	for (i = 0; i < 8; i++) {
		formatf(buffer, sizeof(buffer), "coplightrear%d", i);
		if (PivotExists(name, buffer)) {
			GetPivot(CopLightsRear[NumCopLightsRear], name, buffer);
			NumCopLightsRear++;
			formatf(buffer, sizeof(buffer), "%s_coplightreargeom%d_h", name, i);
			CopLightRearModels[i] = gfxGetModel(folder, buffer, 0, 0x112);
		}
		CopLightRearGeoms[i].Identity();
		formatf(buffer, sizeof(buffer), "coplightreargeom%d", i);
		if (PivotExists(name, buffer))
			GetPivot(CopLightRearGeoms[i], name, buffer);
	}
	char backName[32];
	NumLightnings = 0;
	for (i = 0; i < 5; i++) {
		formatf(buffer, sizeof(buffer), "front_lightning%d", i);
		formatf(backName, sizeof(backName), "back_lightning%d", i);
		if (PivotExists(name, buffer)) {
			GetPivot(FrontLightnings[NumLightnings], name, buffer);
			GetPivot(BackLightnings[NumLightnings], name, backName);
			NumLightnings++;
		}
	}
	GetPivot(ReverseLightGlows[0], name, "rlight0");
	GetPivot(ReverseLightGlows[1], name, "rlight1");
	NumTaillightGlows = 0;
	if (PivotExists(name, "tlight0")) {
		GetPivot(TaillightGlows[NumTaillightGlows], name, "tlight0");
		NumTaillightGlows++;
	}
	if (PivotExists(name, "tlight1")) {
		GetPivot(TaillightGlows[NumTaillightGlows], name, "tlight1");
		NumTaillightGlows++;
	}
	NumSplashes = 0;
	for (i = 0; i < 8; i++) {
		formatf(buffer, sizeof(buffer), "splash%d", i);
		if (PivotExists(name, buffer)) {
			GetPivot(Splashes[NumSplashes], name, buffer);
			NumSplashes++;
		}
	}
	for (i = 0; i < 2; i++) {
		formatf(buffer, sizeof(buffer), "enginefire_%d", i);
		if (PivotExists(name, buffer)) {
			GetPivot(EngineFires[i], name, buffer);
		} else {
			EngineFires[i].Identity();
			EngineFires[i].d.y = 1.5f;
		}
	}

	HasAirbrakes = true;
	for (i = 0; i < 2; i++) {
		int j;
		for (j = 0; j < 8; j++) {
			if (i)
				formatf(buffer, sizeof(buffer), "tfeather_a%c%d", 'i', j);
			else
				formatf(buffer, sizeof(buffer), "tfeather_a%c%d", 'o', j);
			if (!PivotExists(name, buffer)) {
				HasAirbrakes = false;
				break;
			}
			GetPivot(Feathers[0][i][j], name, buffer);
			if (i)
				formatf(buffer, sizeof(buffer), "tfeather_b%c%d", 'i', j);
			else
				formatf(buffer, sizeof(buffer), "tfeather_b%c%d", 'o', j);
			if (!PivotExists(name, buffer)) {
				HasAirbrakes = false;
				break;
			}
			GetPivot(Feathers[1][i][j], name, buffer);
		}
		formatf(buffer, sizeof(buffer), "airbrake_a%d", i);
		if (!PivotExists(name, buffer)) {
			HasAirbrakes = false;
			break;
		}
		GetPivot(Airbrakes[0][i], name, buffer);
		formatf(buffer, sizeof(buffer), "%s_airbrake_a%d_h", name, i);
		AirbrakeModels[0][i] = gfxGetModel(folder, buffer, 0, 0x112);
		formatf(buffer, sizeof(buffer), "airbrake_b%d", i);
		if (!PivotExists(name, buffer)) {
			HasAirbrakes = false;
			break;
		}
		GetPivot(Airbrakes[1][i], name, buffer);
		formatf(buffer, sizeof(buffer), "%s_airbrake_b%d_h", name, i);
		AirbrakeModels[1][i] = gfxGetModel(folder, buffer, 0, 0x112);
		for (j = 0; j < 2; j++) {
			formatf(buffer, sizeof(buffer), "airbrake_a%d_pistonupper%d", i, j);
			if (!PivotExists(name, buffer)) {
				HasAirbrakes = false;
				break;
			}
			GetPivot(Pistons[0][0][i][j], name, buffer);
			formatf(buffer, sizeof(buffer), "airbrake_a%d_pistonlower%d", i, j);
			if (!PivotExists(name, buffer)) {
				HasAirbrakes = false;
				break;
			}
			GetPivot(Pistons[0][1][i][j], name, buffer);
			formatf(buffer, sizeof(buffer), "airbrake_b%d_pistonupper%d", i, j);
			if (!PivotExists(name, buffer)) {
				HasAirbrakes = false;
				break;
			}
			GetPivot(Pistons[1][0][i][j], name, buffer);
			formatf(buffer, sizeof(buffer), "airbrake_b%d_pistonlower%d", i, j);
			if (!PivotExists(name, buffer)) {
				HasAirbrakes = false;
				break;
			}
			GetPivot(Pistons[1][1][i][j], name, buffer);
		}
		if (i)
			formatf(buffer, sizeof(buffer), "%s_tfeather_a%c0_h", name, 'i');
		else
			formatf(buffer, sizeof(buffer), "%s_tfeather_a%c0_h", name, 'o');
		FeatherModels[i] = gfxGetModel(folder, buffer, 0, 0x112);
	}

	char letters[2] = { 'a', 'b' };
	const char *parts[2] = { "upper", "lower" };
	for (i = 0; i < 2; i++) {
		for (int j = 0; j < 2; j++) {
			for (int k = 0; k < 2; k++) {
				for (int l = 0; l < 2; l++) {
					formatf(buffer, sizeof(buffer), "airbrake_%c%d_piston%s%d", letters[i], j, parts[k], l);
					if (!PivotExists(name, buffer)) {
						HasAirbrakes = false;
						break;
					}
					GetPivot(Pistons[i][j][k][l], name, buffer);
				}
			}
		}
	}
	formatf(buffer, sizeof(buffer), "%s_airbrake_a%d_pistonupper%d_h", name, 0, 0);
	PistonModels[0] = gfxGetModel(folder, buffer, 0, 0x112);
	formatf(buffer, sizeof(buffer), "%s_airbrake_b%d_pistonlower%d_h", name, 0, 0);
	PistonModels[1] = gfxGetModel(folder, buffer, 0, 0x112);
	HeadlightGlow = gfxGetTexture("fx_hlight_glow", false, false);
	HeadlightStar = gfxGetTexture("fx_hlight_star", false, false);
	RearLightGlow = gfxGetTexture("fx_rearlight_glow", false, false);
}

// 0x004E2D90
void mcCarModelType::Reset()
{
	for (int i = 0; i < MaxPanels; i++) {
		PanelStates[i] = PANEL_WHOLE;
		Panels[i].Detached = false;
		if (Panels[i].LevelIndex != phInst::NoLevelIndex)
			PHLEVEL->DeleteObject(Panels[i].LevelIndex);
		Panels[i].LevelIndex = phInst::NoLevelIndex;
		Panels[i].Health = mcCarPanel::FullHealth;
	}
	HeadlightStates[0] = 0;
	HeadlightStates[1] = 0;
	AllBroken = false;
}

// 0x004E2E10
void mcCarModelManager::Begin(int pass)
{
	switch (pass) {
	case 1:
		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
		gfxRenderState::SetZCompare(gfxCompareLessEqual);
		gfxRenderState::SetZWriteEnable(true);
		PanelSavedCull = gfxRenderState::GetCull();
		gfxRenderState::SetCull(gfxCullNone);
		break;
	case 0x20:
		gfxRenderState::SetLighting(true);
		break;
	case 0x10:
		SavedAlphaRef = gfxRenderState::GetAlphaRef();
		gfxRenderState::SetAlphaRef(0);
		gfxRenderState::SetLighting(false);
		break;
	case 0x40:
		gfxRenderState::SetLighting(false);
		gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetZCompare(gfxCompareLessEqual);
		gfxRenderState::SetZWriteEnable(false);
		PanelSavedCull = gfxRenderState::GetCull();
		gfxRenderState::SetCull(gfxCullNone);
		break;
	}
	gfxRenderState::SetCull(gfxCullNone);
}

// 0x004E2F40
void mcCarModelManager::End(int pass)
{
	switch (pass) {
	case 1:
		gfxRenderState::SetCull(PanelSavedCull);
		break;
	case 0x20:
		gfxRenderState::SetLighting(false);
		break;
	case 0x10:
		gfxRenderState::SetAlphaRef(SavedAlphaRef);
		gfxRenderState::SetLighting(false);
		break;
	case 0x40:
		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
		gfxRenderState::SetZWriteEnable(true);
		gfxRenderState::SetCull(PanelSavedCull);
		break;
	}
	gfxRenderState::SetCull(gfxCullClockwise);
}

// 0x004E3030
void mcCarModelType::SetPaint(gfxModel *model, int paint)
{
	if (!model)
		return;
	gfxShader **shaders = model->Shaders;
	for (int i = 0; i < model->ShaderCount; i++) {
		gfxTexture *texture = shaders[i]->Texture0;
		if (texture && texture->Unknown00 > 0 && texture->Unknown00 <= NumPaintTextures)
			shaders[i]->Texture0 = PaintTextures[texture->Unknown00 - 1][paint];
	}
}

// 0x004E3080
void mcCarModelType::RemovePaint(gfxModel *model)
{
	if (!model)
		return;
	gfxShader **shaders = model->Shaders;
	for (int i = 0; i < model->ShaderCount; i++) {
		gfxTexture *texture = shaders[i]->Texture0;
		if (texture && texture->Unknown00 > 0 && texture->Unknown00 <= NumPaintTextures)
			shaders[i]->Texture0 = OwnTextures[texture->Unknown00 - 1];
	}
}

// 0x004E30D0
void mcCarModelType::LoadPaints(gfxModel *model, int)
{
	if (!model)
		return;
	gfxShader **shaders = model->Shaders;
	for (int i = 0; i < model->ShaderCount; i++) {
		gfxTexture *texture = shaders[i]->Texture0;
		bool palettized = false;
		if (!texture)
			continue;
		int magic;
		const char *name;
		if (CurrentRace.UseResources && (name = FUN_00615130(texture, &magic)) != 0)
			palettized = true;
		else if ((name = texture->Name) == 0)
			continue;

		char buffer[64];
		strncpy(buffer, name, sizeof(buffer) - 1);
		if (buffer[strlen(buffer) - 2] == '-')
			buffer[strlen(buffer) - 2] = 0;
		char *caret = strrchr(buffer, '^');
		if (caret)
			*caret = 0;
		bool known = false;
		for (unsigned char j = 0; j < NumPaintTextures; j++) {
			if (strcmp(PaintNames[j], buffer) == 0) {
				known = true;
				break;
			}
		}
		if (known)
			continue;

		unsigned char paint;
		for (paint = 0; paint < MaxPaints; paint++) {
			char paintName[256];
			sprintf(paintName, "%s-%c", buffer, 'a' + paint);
			if (palettized) {
				if (FUN_00614ef0(paintName, MAKE_MAGIC('P', 'A', 'L', '0')))
					PaintTextures[NumPaintTextures][paint] = gfxLoadPalettizedTexture(paintName, true, true);
				else
					PaintTextures[NumPaintTextures][paint] = 0;
			} else {
				PaintTextures[NumPaintTextures][paint] = gfxGetTexture(paintName, true, true);
			}
			if (!PaintTextures[NumPaintTextures][paint])
				break;
			PaintTextures[NumPaintTextures][paint]->Unknown00 = NumPaintTextures + 1;
		}
		if (paint > 0) {
			OwnTextures[NumPaintTextures] = shaders[i]->Texture0;
			OwnTextures[NumPaintTextures]->Unknown00 = NumPaintTextures + 1;
#line 2184 "carmodeltype.c"
			PaintNames[NumPaintTextures] = StringDuplicate(buffer, __FILE__, __LINE__);
			CurrentTextures[NumPaintTextures] = OwnTextures[NumPaintTextures];
			NumPaints = paint;
			NumPaintTextures++;
		}
	}
}

// 0x004E3360
mcCarModelType::mcCarModelType()
{
	int i;
	Manager = mcCarModelManager::GetInstance();
	for (i = 0; i < MaxLods; i++)
		Bodies[i] = 0;
	BodyOne = 0;
	for (i = 0; i < MaxWheels; i++) {
		Wheels[i][0] = 0;
		Wheels[i][1] = 0;
		Wheels[i][2] = 0;
		Wheels[i][3] = 0;
		Hubs[i] = 0;
		BrakeDiscs[i] = 0;
		Shocks[i] = 0;
		Arms[i] = 0;
	}
	for (i = 0; i < 2; i++)
		Axles[i] = 0;
	for (i = 0; i < 2; i++)
		Drivers[i] = 0;
	for (i = 0; i < MaxPanels; i++)
		PanelStates[i] = PANEL_WHOLE;
	for (i = 0; i < 2; i++)
		HeadlightStates[i] = 0;
	Drivers[0] = 0;
	Drivers[1] = 0;
	Flames[0] = 0;
	Flames[1] = 0;
	Engine = 0;
	for (i = 0; i < 8; i++)
		HeadlightModels[i] = 0;
	for (i = 0; i < 4; i++)
		TaillightModels[i] = 0;
	for (i = 0; i < 4; i++)
		BrakelightModels[i] = 0;
	for (i = 0; i < 4; i++)
		ReverseLightModels[i] = 0;
	for (i = 0; i < 8; i++)
		CopLightRearModels[i] = 0;
	for (i = 0; i < 4; i++)
		CopLightModels[i] = 0;
	for (i = 0; i < 2; i++)
		CopLightShellModels[i] = 0;
	for (i = 0; i < 2; i++)
		FeatherModels[i] = 0;
	for (i = 0; i < 2; i++) {
		AirbrakeModels[i][0] = 0;
		AirbrakeModels[i][1] = 0;
		PistonModels[i] = 0;
	}
	for (i = 0; i < 5; i++)
		Unknown37E8[i] = 10000.0f;
	HasAirbrakes = false;
	AllBroken = false;
	EngineFires[0].Identity();
	EngineFires[1].Identity();
	Shadow = 0;
	Rocket = 0;
	for (i = 0; i < MaxPaintTextures; i++)
		PaintNames[i] = 0;
	NumPaintTextures = 0;
	NumPaints = 0;
}

// 0x004E3610
void mcCarModelType::LoadBodies(const char *folder, const char *name, bool highLods, bool bike)
{
	char buffer[256];
	if (!highLods) {
		formatf(buffer, sizeof(buffer), "%s_body_vl", name);
		Bodies[3] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Bodies[3], 3);
		formatf(buffer, sizeof(buffer), "%s_body_l", name);
		Bodies[2] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Bodies[2], 2);
		if (!bike) {
			formatf(buffer, sizeof(buffer), "%s_body_one_m", name);
			BodyOne = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(BodyOne, 3);
		} else {
			formatf(buffer, sizeof(buffer), "%s_body_m", name);
			Bodies[1] = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(Bodies[1], 1);
		}
		for (int i = MaxLods - 2; i >= 0; i--) {
			if (!Bodies[i]) {
				Bodies[i] = Bodies[i + 1];
				if (Bodies[i])
					Bodies[i]->RefCount++;
			}
		}
		if (!Bodies[1]) {
			Bodies[1] = Bodies[0];
			if (Bodies[1])
				Bodies[1]->RefCount++;
		}
		if (!Bodies[2]) {
			Bodies[2] = Bodies[1];
			if (Bodies[2])
				Bodies[2]->RefCount++;
		}
		if (!Bodies[3]) {
			Bodies[3] = Bodies[2];
			if (Bodies[3])
				Bodies[3]->RefCount++;
		}
	} else {
		formatf(buffer, sizeof(buffer), "%s_body_vl", name);
		Bodies[3] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Bodies[3], 3);
		formatf(buffer, sizeof(buffer), "%s_body_l", name);
		Bodies[2] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Bodies[2], 2);
		formatf(buffer, sizeof(buffer), "%s_body_m", name);
		Bodies[1] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Bodies[1], 1);
		formatf(buffer, sizeof(buffer), "%s_body_h", name);
		Bodies[0] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Bodies[0], 0);
		for (int i = MaxLods - 2; i >= 0; i--) {
			if (!Bodies[i]) {
				Bodies[i] = Bodies[i + 1];
				if (Bodies[i])
					Bodies[i]->RefCount++;
			}
		}
		if (!Bodies[1]) {
			Bodies[1] = Bodies[0];
			if (Bodies[1])
				Bodies[1]->RefCount++;
		}
		if (!Bodies[2]) {
			Bodies[2] = Bodies[1];
			if (Bodies[2])
				Bodies[2]->RefCount++;
		}
		if (!Bodies[3]) {
			Bodies[3] = Bodies[2];
			if (Bodies[3])
				Bodies[3]->RefCount++;
		}
	}
}

// 0x004E38E0
void mcCarModelType::LoadBumpers(const char *folder, const char *name, bool highLods, bool damage)
{
	char buffer[256];
	GetPivot(Panels[PANEL_BUMPER_FRONT].Pivot, name, "pnl_bmp_frt_udmg");
	formatf(buffer, sizeof(buffer), "%s_pnl_bmp_frt_udmg_m", name);
	Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::UNDAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
	LoadPaints(Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::UNDAMAGED][1], PANEL_BUMPER_FRONT);
	if (highLods || !Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::UNDAMAGED][1]) {
		formatf(buffer, sizeof(buffer), "%s_pnl_bmp_frt_udmg_h", name);
		Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::UNDAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::UNDAMAGED][0], PANEL_BUMPER_FRONT);
	}
	if (damage) {
		formatf(buffer, sizeof(buffer), "%s_pnl_bmp_frt_dmg_m", name);
		Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::DAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::DAMAGED][1], PANEL_BUMPER_FRONT);
		if (highLods || !Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::DAMAGED][1]) {
			formatf(buffer, sizeof(buffer), "%s_pnl_bmp_frt_dmg_h", name);
			Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::DAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::DAMAGED][0], PANEL_BUMPER_FRONT);
		}
		formatf(buffer, sizeof(buffer), "%s_pnl_bmp_frt_dmg", name);
		Panels[PANEL_BUMPER_FRONT].SetArchetype(phArchetypeMgr::GetInstance()->GetArchetype(buffer, true, 0, phArchetype::ARCHETYPE_PHYS));
	} else {
		Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::DAMAGED][0] = Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::UNDAMAGED][0];
		if (Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::DAMAGED][0])
			Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::DAMAGED][0]->RefCount++;
		Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::DAMAGED][1] = Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::UNDAMAGED][1];
		if (Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::DAMAGED][1])
			Panels[PANEL_BUMPER_FRONT].Models[mcCarPanel::DAMAGED][1]->RefCount++;
	}

	GetPivot(Panels[PANEL_BUMPER_BACK].Pivot, name, "pnl_bmp_bck_udmg");
	formatf(buffer, sizeof(buffer), "%s_pnl_bmp_bck_udmg_m", name);
	Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::UNDAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
	LoadPaints(Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::UNDAMAGED][1], PANEL_BUMPER_BACK);
	if (highLods || !Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::UNDAMAGED][1]) {
		formatf(buffer, sizeof(buffer), "%s_pnl_bmp_bck_udmg_h", name);
		Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::UNDAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::UNDAMAGED][0], PANEL_BUMPER_BACK);
	}
	if (damage) {
		formatf(buffer, sizeof(buffer), "%s_pnl_bmp_bck_dmg_m", name);
		Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::DAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::DAMAGED][1], PANEL_BUMPER_BACK);
		if (highLods || !Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::DAMAGED][1]) {
			formatf(buffer, sizeof(buffer), "%s_pnl_bmp_bck_dmg_h", name);
			Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::DAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::DAMAGED][0], PANEL_BUMPER_BACK);
		}
	} else {
		Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::DAMAGED][0] = Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::UNDAMAGED][0];
		if (Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::DAMAGED][0])
			Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::DAMAGED][0]->RefCount++;
		Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::DAMAGED][1] = Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::UNDAMAGED][1];
		if (Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::DAMAGED][1])
			Panels[PANEL_BUMPER_BACK].Models[mcCarPanel::DAMAGED][1]->RefCount++;
	}
}

// 0x004E3C10
void mcCarModelType::LoadHoods(const char *folder, const char *name, bool highLods, bool damage)
{
	char buffer[256];
	GetPivot(Panels[PANEL_HOOD].Pivot, name, "pnl_hd_udmg");
	formatf(buffer, sizeof(buffer), "%s_pnl_hd_udmg_m", name);
	Panels[PANEL_HOOD].Models[mcCarPanel::UNDAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
	LoadPaints(Panels[PANEL_HOOD].Models[mcCarPanel::UNDAMAGED][1], PANEL_HOOD);
	if (highLods || !Panels[PANEL_HOOD].Models[mcCarPanel::UNDAMAGED][1]) {
		formatf(buffer, sizeof(buffer), "%s_pnl_hd_udmg_h", name);
		Panels[PANEL_HOOD].Models[mcCarPanel::UNDAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_HOOD].Models[mcCarPanel::UNDAMAGED][0], PANEL_HOOD);
	}
	if (damage) {
		formatf(buffer, sizeof(buffer), "%s_pnl_hd_dmg_m", name);
		Panels[PANEL_HOOD].Models[mcCarPanel::DAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_HOOD].Models[mcCarPanel::DAMAGED][1], PANEL_HOOD);
		if (highLods || !Panels[PANEL_HOOD].Models[mcCarPanel::DAMAGED][1]) {
			formatf(buffer, sizeof(buffer), "%s_pnl_hd_dmg_h", name);
			Panels[PANEL_HOOD].Models[mcCarPanel::DAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(Panels[PANEL_HOOD].Models[mcCarPanel::DAMAGED][0], PANEL_HOOD);
		}
		formatf(buffer, sizeof(buffer), "%s_pnl_hd_dmg", name);
		Panels[PANEL_HOOD].SetArchetype(phArchetypeMgr::GetInstance()->GetArchetype(buffer, true, 0, phArchetype::ARCHETYPE_PHYS));
	} else {
		Panels[PANEL_HOOD].Models[mcCarPanel::DAMAGED][0] = Panels[PANEL_HOOD].Models[mcCarPanel::UNDAMAGED][0];
		if (Panels[PANEL_HOOD].Models[mcCarPanel::DAMAGED][0])
			Panels[PANEL_HOOD].Models[mcCarPanel::DAMAGED][0]->RefCount++;
		Panels[PANEL_HOOD].Models[mcCarPanel::DAMAGED][1] = Panels[PANEL_HOOD].Models[mcCarPanel::UNDAMAGED][1];
		if (Panels[PANEL_HOOD].Models[mcCarPanel::DAMAGED][1])
			Panels[PANEL_HOOD].Models[mcCarPanel::DAMAGED][1]->RefCount++;
	}

	GetPivot(Panels[PANEL_TRUNK].Pivot, name, "pnl_tnk_udmg");
	formatf(buffer, sizeof(buffer), "%s_pnl_tnk_udmg_m", name);
	Panels[PANEL_TRUNK].Models[mcCarPanel::UNDAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
	LoadPaints(Panels[PANEL_TRUNK].Models[mcCarPanel::UNDAMAGED][1], PANEL_TRUNK);
	if (highLods || !Panels[PANEL_TRUNK].Models[mcCarPanel::UNDAMAGED][1]) {
		formatf(buffer, sizeof(buffer), "%s_pnl_tnk_udmg_h", name);
		Panels[PANEL_TRUNK].Models[mcCarPanel::UNDAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_TRUNK].Models[mcCarPanel::UNDAMAGED][0], PANEL_TRUNK);
	}
	if (damage) {
		formatf(buffer, sizeof(buffer), "%s_pnl_tnk_dmg_m", name);
		Panels[PANEL_TRUNK].Models[mcCarPanel::DAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_TRUNK].Models[mcCarPanel::DAMAGED][1], PANEL_TRUNK);
		if (highLods || !Panels[PANEL_TRUNK].Models[mcCarPanel::DAMAGED][1]) {
			formatf(buffer, sizeof(buffer), "%s_pnl_tnk_dmg_h", name);
			Panels[PANEL_TRUNK].Models[mcCarPanel::DAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(Panels[PANEL_TRUNK].Models[mcCarPanel::DAMAGED][0], PANEL_TRUNK);
		}
		formatf(buffer, sizeof(buffer), "%s_pnl_tnk_dmg", name);
		Panels[PANEL_TRUNK].SetArchetype(phArchetypeMgr::GetInstance()->GetArchetype(buffer, true, 0, phArchetype::ARCHETYPE_PHYS));
	} else {
		Panels[PANEL_TRUNK].Models[mcCarPanel::DAMAGED][0] = Panels[PANEL_TRUNK].Models[mcCarPanel::UNDAMAGED][0];
		if (Panels[PANEL_TRUNK].Models[mcCarPanel::DAMAGED][0])
			Panels[PANEL_TRUNK].Models[mcCarPanel::DAMAGED][0]->RefCount++;
		Panels[PANEL_TRUNK].Models[mcCarPanel::DAMAGED][1] = Panels[PANEL_TRUNK].Models[mcCarPanel::UNDAMAGED][1];
		if (Panels[PANEL_TRUNK].Models[mcCarPanel::DAMAGED][1])
			Panels[PANEL_TRUNK].Models[mcCarPanel::DAMAGED][1]->RefCount++;
	}
}

// 0x004E3F80
void mcCarModelType::LoadLeft(const char *folder, const char *name, bool highLods, bool damage)
{
	char buffer[256];
	GetPivot(Panels[PANEL_LEFT_FRONT].Pivot, name, "pnl_lft_frt_udmg");
	formatf(buffer, sizeof(buffer), "%s_pnl_lft_frt_udmg_m", name);
	Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::UNDAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
	LoadPaints(Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::UNDAMAGED][1], PANEL_LEFT_FRONT);
	if (highLods || !Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::UNDAMAGED][1]) {
		formatf(buffer, sizeof(buffer), "%s_pnl_lft_frt_udmg_h", name);
		Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::UNDAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::UNDAMAGED][0], PANEL_LEFT_FRONT);
	}
	if (damage) {
		formatf(buffer, sizeof(buffer), "%s_pnl_lft_frt_dmg_m", name);
		Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::DAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::DAMAGED][1], PANEL_LEFT_FRONT);
		if (highLods || !Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::DAMAGED][1]) {
			formatf(buffer, sizeof(buffer), "%s_pnl_lft_frt_dmg_h", name);
			Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::DAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::DAMAGED][0], PANEL_LEFT_FRONT);
		}
		formatf(buffer, sizeof(buffer), "%s_pnl_lft_frt_dmg", name);
		Panels[PANEL_LEFT_FRONT].SetArchetype(phArchetypeMgr::GetInstance()->GetArchetype(buffer, true, 0, phArchetype::ARCHETYPE_PHYS));
	} else {
		Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::DAMAGED][0] = Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::UNDAMAGED][0];
		if (Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::DAMAGED][0])
			Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::DAMAGED][0]->RefCount++;
		Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::DAMAGED][1] = Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::UNDAMAGED][1];
		if (Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::DAMAGED][1])
			Panels[PANEL_LEFT_FRONT].Models[mcCarPanel::DAMAGED][1]->RefCount++;
	}

	GetPivot(Panels[PANEL_LEFT_MIDDLE].Pivot, name, "pnl_lft_mid_udmg");
	formatf(buffer, sizeof(buffer), "%s_pnl_lft_mid_udmg_m", name);
	Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::UNDAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
	LoadPaints(Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::UNDAMAGED][1], PANEL_LEFT_MIDDLE);
	if (highLods || !Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::UNDAMAGED][1]) {
		formatf(buffer, sizeof(buffer), "%s_pnl_lft_mid_udmg_h", name);
		Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::UNDAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::UNDAMAGED][0], PANEL_LEFT_MIDDLE);
	}
	if (damage) {
		formatf(buffer, sizeof(buffer), "%s_pnl_lft_mid_dmg_m", name);
		Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::DAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::DAMAGED][1], PANEL_LEFT_MIDDLE);
		if (highLods || !Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::DAMAGED][1]) {
			formatf(buffer, sizeof(buffer), "%s_pnl_lft_mid_dmg_h", name);
			Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::DAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::DAMAGED][0], PANEL_LEFT_MIDDLE);
		}
		formatf(buffer, sizeof(buffer), "%s_pnl_lft_mid_dmg", name);
		Panels[PANEL_LEFT_MIDDLE].SetArchetype(phArchetypeMgr::GetInstance()->GetArchetype(buffer, true, 0, phArchetype::ARCHETYPE_PHYS));
	} else {
		Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::DAMAGED][0] = Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::UNDAMAGED][0];
		if (Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::DAMAGED][0])
			Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::DAMAGED][0]->RefCount++;
		Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::DAMAGED][1] = Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::UNDAMAGED][1];
		if (Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::DAMAGED][1])
			Panels[PANEL_LEFT_MIDDLE].Models[mcCarPanel::DAMAGED][1]->RefCount++;
	}

	GetPivot(Panels[PANEL_LEFT_BACK].Pivot, name, "pnl_lft_bck_udmg");
	formatf(buffer, sizeof(buffer), "%s_pnl_lft_bck_udmg_m", name);
	Panels[PANEL_LEFT_BACK].Models[mcCarPanel::UNDAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
	LoadPaints(Panels[PANEL_LEFT_BACK].Models[mcCarPanel::UNDAMAGED][1], PANEL_LEFT_BACK);
	if (highLods || !Panels[PANEL_LEFT_BACK].Models[mcCarPanel::UNDAMAGED][1]) {
		formatf(buffer, sizeof(buffer), "%s_pnl_lft_bck_udmg_h", name);
		Panels[PANEL_LEFT_BACK].Models[mcCarPanel::UNDAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_LEFT_BACK].Models[mcCarPanel::UNDAMAGED][0], PANEL_LEFT_BACK);
	}
	if (damage) {
		formatf(buffer, sizeof(buffer), "%s_pnl_lft_bck_dmg_m", name);
		Panels[PANEL_LEFT_BACK].Models[mcCarPanel::DAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_LEFT_BACK].Models[mcCarPanel::DAMAGED][1], PANEL_LEFT_BACK);
		if (highLods || !Panels[PANEL_LEFT_BACK].Models[mcCarPanel::DAMAGED][1]) {
			formatf(buffer, sizeof(buffer), "%s_pnl_lft_bck_dmg_h", name);
			Panels[PANEL_LEFT_BACK].Models[mcCarPanel::DAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(Panels[PANEL_LEFT_BACK].Models[mcCarPanel::DAMAGED][0], PANEL_LEFT_BACK);
		}
		formatf(buffer, sizeof(buffer), "%s_pnl_lft_bck_dmg", name);
		Panels[PANEL_LEFT_BACK].SetArchetype(phArchetypeMgr::GetInstance()->GetArchetype(buffer, true, 0, phArchetype::ARCHETYPE_PHYS));
	} else {
		Panels[PANEL_LEFT_BACK].Models[mcCarPanel::DAMAGED][0] = Panels[PANEL_LEFT_BACK].Models[mcCarPanel::UNDAMAGED][0];
		if (Panels[PANEL_LEFT_BACK].Models[mcCarPanel::DAMAGED][0])
			Panels[PANEL_LEFT_BACK].Models[mcCarPanel::DAMAGED][0]->RefCount++;
		Panels[PANEL_LEFT_BACK].Models[mcCarPanel::DAMAGED][1] = Panels[PANEL_LEFT_BACK].Models[mcCarPanel::UNDAMAGED][1];
		if (Panels[PANEL_LEFT_BACK].Models[mcCarPanel::DAMAGED][1])
			Panels[PANEL_LEFT_BACK].Models[mcCarPanel::DAMAGED][1]->RefCount++;
	}
}

// 0x004E4490
void mcCarModelType::LoadRight(const char *folder, const char *name, bool highLods, bool damage)
{
	char buffer[256];
	GetPivot(Panels[PANEL_RIGHT_FRONT].Pivot, name, "pnl_rgt_frt_udmg");
	formatf(buffer, sizeof(buffer), "%s_pnl_rgt_frt_udmg_m", name);
	Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::UNDAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
	LoadPaints(Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::UNDAMAGED][1], PANEL_RIGHT_FRONT);
	if (highLods || !Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::UNDAMAGED][1]) {
		formatf(buffer, sizeof(buffer), "%s_pnl_rgt_frt_udmg_h", name);
		Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::UNDAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::UNDAMAGED][0], PANEL_RIGHT_FRONT);
	}
	if (damage) {
		formatf(buffer, sizeof(buffer), "%s_pnl_rgt_frt_dmg_m", name);
		Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::DAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::DAMAGED][1], PANEL_RIGHT_FRONT);
		if (highLods || !Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::DAMAGED][1]) {
			formatf(buffer, sizeof(buffer), "%s_pnl_rgt_frt_dmg_h", name);
			Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::DAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::DAMAGED][0], PANEL_RIGHT_FRONT);
		}
		formatf(buffer, sizeof(buffer), "%s_pnl_rgt_frt_dmg", name);
		Panels[PANEL_RIGHT_FRONT].SetArchetype(phArchetypeMgr::GetInstance()->GetArchetype(buffer, true, 0, phArchetype::ARCHETYPE_PHYS));
	} else {
		Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::DAMAGED][0] = Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::UNDAMAGED][0];
		if (Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::DAMAGED][0])
			Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::DAMAGED][0]->RefCount++;
		Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::DAMAGED][1] = Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::UNDAMAGED][1];
		if (Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::DAMAGED][1])
			Panels[PANEL_RIGHT_FRONT].Models[mcCarPanel::DAMAGED][1]->RefCount++;
	}

	GetPivot(Panels[PANEL_RIGHT_MIDDLE].Pivot, name, "pnl_rgt_mid_udmg");
	formatf(buffer, sizeof(buffer), "%s_pnl_rgt_mid_udmg_m", name);
	Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::UNDAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
	LoadPaints(Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::UNDAMAGED][1], PANEL_RIGHT_MIDDLE);
	if (highLods || !Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::UNDAMAGED][1]) {
		formatf(buffer, sizeof(buffer), "%s_pnl_rgt_mid_udmg_h", name);
		Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::UNDAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::UNDAMAGED][0], PANEL_RIGHT_MIDDLE);
	}
	if (damage) {
		formatf(buffer, sizeof(buffer), "%s_pnl_rgt_mid_dmg_m", name);
		Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::DAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::DAMAGED][1], PANEL_RIGHT_MIDDLE);
		if (highLods || !Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::DAMAGED][1]) {
			formatf(buffer, sizeof(buffer), "%s_pnl_rgt_mid_dmg_h", name);
			Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::DAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::DAMAGED][0], PANEL_RIGHT_MIDDLE);
		}
		formatf(buffer, sizeof(buffer), "%s_pnl_rgt_mid_dmg", name);
		Panels[PANEL_RIGHT_MIDDLE].SetArchetype(phArchetypeMgr::GetInstance()->GetArchetype(buffer, true, 0, phArchetype::ARCHETYPE_PHYS));
	} else {
		Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::DAMAGED][0] = Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::UNDAMAGED][0];
		if (Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::DAMAGED][0])
			Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::DAMAGED][0]->RefCount++;
		Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::DAMAGED][1] = Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::UNDAMAGED][1];
		if (Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::DAMAGED][1])
			Panels[PANEL_RIGHT_MIDDLE].Models[mcCarPanel::DAMAGED][1]->RefCount++;
	}

	GetPivot(Panels[PANEL_RIGHT_BACK].Pivot, name, "pnl_rgt_bck_udmg");
	formatf(buffer, sizeof(buffer), "%s_pnl_rgt_bck_udmg_m", name);
	Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::UNDAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
	LoadPaints(Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::UNDAMAGED][1], PANEL_RIGHT_BACK);
	if (highLods || !Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::UNDAMAGED][1]) {
		formatf(buffer, sizeof(buffer), "%s_pnl_rgt_bck_udmg_h", name);
		Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::UNDAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::UNDAMAGED][0], PANEL_RIGHT_BACK);
	}
	if (damage) {
		formatf(buffer, sizeof(buffer), "%s_pnl_rgt_bck_dmg_m", name);
		Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::DAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::DAMAGED][1], PANEL_RIGHT_BACK);
		if (highLods || !Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::DAMAGED][1]) {
			formatf(buffer, sizeof(buffer), "%s_pnl_rgt_bck_dmg_h", name);
			Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::DAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::DAMAGED][0], PANEL_RIGHT_BACK);
		}
		formatf(buffer, sizeof(buffer), "%s_pnl_rgt_bck_udmg", name);
		Panels[PANEL_RIGHT_BACK].SetArchetype(phArchetypeMgr::GetInstance()->GetArchetype(buffer, true, 0, phArchetype::ARCHETYPE_PHYS));
	} else {
		Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::DAMAGED][0] = Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::UNDAMAGED][0];
		if (Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::DAMAGED][0])
			Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::DAMAGED][0]->RefCount++;
		Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::DAMAGED][1] = Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::UNDAMAGED][1];
		if (Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::DAMAGED][1])
			Panels[PANEL_RIGHT_BACK].Models[mcCarPanel::DAMAGED][1]->RefCount++;
	}
}

// 0x004E49A0
void mcCarModelType::LoadTop(const char *folder, const char *name, bool highLods, bool damage)
{
	char buffer[256];
	GetPivot(Panels[PANEL_TOP].Pivot, name, "pnl_top_udmg");
	formatf(buffer, sizeof(buffer), "%s_pnl_top_udmg_m", name);
	Panels[PANEL_TOP].Models[mcCarPanel::UNDAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
	LoadPaints(Panels[PANEL_TOP].Models[mcCarPanel::UNDAMAGED][1], PANEL_TOP);
	if (highLods || !Panels[PANEL_TOP].Models[mcCarPanel::UNDAMAGED][1]) {
		formatf(buffer, sizeof(buffer), "%s_pnl_top_udmg_h", name);
		Panels[PANEL_TOP].Models[mcCarPanel::UNDAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_TOP].Models[mcCarPanel::UNDAMAGED][0], PANEL_TOP);
	}
	if (damage) {
		formatf(buffer, sizeof(buffer), "%s_pnl_top_dmg_m", name);
		Panels[PANEL_TOP].Models[mcCarPanel::DAMAGED][1] = gfxGetModel(folder, buffer, 0, 0x112);
		LoadPaints(Panels[PANEL_TOP].Models[mcCarPanel::DAMAGED][1], PANEL_TOP);
		if (highLods || !Panels[PANEL_TOP].Models[mcCarPanel::DAMAGED][1]) {
			formatf(buffer, sizeof(buffer), "%s_pnl_top_dmg_h", name);
			Panels[PANEL_TOP].Models[mcCarPanel::DAMAGED][0] = gfxGetModel(folder, buffer, 0, 0x112);
			LoadPaints(Panels[PANEL_TOP].Models[mcCarPanel::DAMAGED][0], PANEL_TOP);
		}
	} else {
		Panels[PANEL_TOP].Models[mcCarPanel::DAMAGED][0] = Panels[PANEL_TOP].Models[mcCarPanel::UNDAMAGED][0];
		if (Panels[PANEL_TOP].Models[mcCarPanel::DAMAGED][0])
			Panels[PANEL_TOP].Models[mcCarPanel::DAMAGED][0]->RefCount++;
		Panels[PANEL_TOP].Models[mcCarPanel::DAMAGED][1] = Panels[PANEL_TOP].Models[mcCarPanel::UNDAMAGED][1];
		if (Panels[PANEL_TOP].Models[mcCarPanel::DAMAGED][1])
			Panels[PANEL_TOP].Models[mcCarPanel::DAMAGED][1]->RefCount++;
	}
}

// 0x004E4B30
void mcCarModelType::SetPaint(int paint)
{
	int i;
	for (i = 0; i < NumPaintTextures; i++)
		CurrentTextures[i] = PaintTextures[i][paint];
	if (!CurrentTextures[0])
		return;
	SetPaint(BodyOne, paint);
	for (i = 0; i < MaxLods; i++)
		SetPaint(Bodies[i], paint);
	for (i = 0; i < MaxPanels; i++) {
		for (int j = 0; j < 2; j++) {
			SetPaint(Panels[i].Models[mcCarPanel::UNDAMAGED][j], paint);
			SetPaint(Panels[i].Models[mcCarPanel::DAMAGED][j], paint);
		}
	}
}

// 0x004E4BE0
void mcCarModelType::RemovePaint()
{
	int i;
	for (i = 0; i < NumPaintTextures; i++)
		CurrentTextures[i] = OwnTextures[i];
	if (!CurrentTextures[0])
		return;
	RemovePaint(BodyOne);
	for (i = 0; i < MaxLods; i++)
		RemovePaint(Bodies[i]);
	for (i = 0; i < MaxPanels; i++) {
		for (int j = 0; j < 2; j++) {
			RemovePaint(Panels[i].Models[mcCarPanel::UNDAMAGED][j]);
			RemovePaint(Panels[i].Models[mcCarPanel::DAMAGED][j]);
		}
	}
}

// 0x004E4C70
mcCarModelType::~mcCarModelType()
{
	int i;
	RemovePaint();
	gfxReleaseTexture(RearLightGlow);
	gfxReleaseTexture(HeadlightGlow);
	gfxReleaseTexture(HeadlightStar);
	gfxReleaseTexture(HeadlightTexture);
	for (i = 0; i < MaxWheels; i++) {
		gfxReleaseModel(BrakeDiscs[i]);
		gfxReleaseModel(Wheels[i][0]);
		gfxReleaseModel(Wheels[i][1]);
		gfxReleaseModel(Wheels[i][2]);
		gfxReleaseModel(Wheels[i][3]);
		gfxReleaseModel(Shocks[i]);
		gfxReleaseModel(Arms[i]);
		gfxReleaseModel(Hubs[i]);
	}
	for (i = 0; i < 2; i++)
		gfxReleaseModel(Axles[i]);
	for (i = 0; i < MaxLods; i++)
		gfxReleaseModel(Bodies[i]);
	gfxReleaseModel(Drivers[0]);
	gfxReleaseModel(Drivers[1]);
	gfxReleaseModel(Engine);
	gfxReleaseModel(Flames[0]);
	gfxReleaseModel(Flames[1]);
	gfxReleaseModel(Shadow);
	gfxReleaseModel(Rocket);
	gfxReleaseModel(BodyOne);
	for (i = 0; i < 8; i++)
		gfxReleaseModel(HeadlightModels[i]);
	for (i = 0; i < 4; i++)
		gfxReleaseModel(TaillightModels[i]);
	for (i = 0; i < 4; i++)
		gfxReleaseModel(BrakelightModels[i]);
	for (i = 0; i < 4; i++)
		gfxReleaseModel(ReverseLightModels[i]);
	for (i = 0; i < 8; i++)
		gfxReleaseModel(CopLightRearModels[i]);
	for (i = 0; i < 4; i++)
		gfxReleaseModel(CopLightModels[i]);
	for (i = 0; i < 2; i++)
		gfxReleaseModel(CopLightShellModels[i]);
	for (i = 0; i < 2; i++)
		gfxReleaseModel(FeatherModels[i]);
	for (i = 0; i < 2; i++) {
		gfxReleaseModel(AirbrakeModels[i][0]);
		gfxReleaseModel(AirbrakeModels[i][1]);
		gfxReleaseModel(PistonModels[i]);
	}
	for (i = 0; i < MaxPaintTextures; i++)
		delete[] PaintNames[i];
	for (i = 0; i < NumPaintTextures; i++) {
		for (int j = 0; j < NumPaints; j++)
			gfxReleaseTexture(PaintTextures[i][j]);
	}
}

// 0x004E4F90
void mcCarModelType::Load(const char *folder, const char *name, bool damage, bool highLods, bool bike)
{
	char buffer[256];
	DAT_0085ae58 = "_dmg";
	int quality = Ps2PositionBits;
	Ps2PositionBits = 16;
	LoadBodies(folder, name, highLods, bike);
	LoadWheels(folder, name, highLods, highLods);
	LoadDrivers(folder, name, highLods);
	if (highLods) {
		LoadBumpers(folder, name, highLods, damage);
		LoadHoods(folder, name, highLods, damage);
		LoadLeft(folder, name, highLods, damage);
		LoadRight(folder, name, highLods, damage);
		LoadTop(folder, name, highLods, damage);
		for (int i = 0; i < mcCarPanel::NumModels; i++) {
			for (int j = 0; j < MaxPanels; j++) {
				if (!Panels[j].Models[i][1]) {
					Panels[j].Models[i][1] = Panels[j].Models[i][0];
					if (Panels[j].Models[i][1])
						Panels[j].Models[i][1]->RefCount++;
				}
				if (!Panels[j].Models[i][0]) {
					Panels[j].Models[i][0] = Panels[j].Models[i][1];
					if (Panels[j].Models[i][0])
						Panels[j].Models[i][0]->RefCount++;
				}
			}
		}
	}
	formatf(buffer, sizeof(buffer), "%s_engine_h", name);
	Engine = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
	formatf(buffer, sizeof(buffer), "%s_flame0_h", name);
	Flames[0] = gfxGetModel(folder, buffer, 0, 0x112);
	formatf(buffer, sizeof(buffer), "%s_flame1_h", name);
	Flames[1] = gfxGetModel(folder, buffer, 0, 0x112);
	formatf(buffer, sizeof(buffer), "%s_shadow_l", name);
	Shadow = gfxGetModel(folder, buffer, 0, 0x112);
	Rocket = gfxGetModel("model", "rocket", 0, 0x112);
	LoadLights(folder, name);
	Ps2PositionBits = quality;
	DAT_0085ae58 = 0;

	formatf(buffer, sizeof(buffer), "%s_xboxheadlight_h", name);
	if (strcmp("vp_s2000", name) == 0) {
		HeadlightTexture = gfxGetTexture("fx_headlight_xenon", true, false);
	} else {
		gfxModel *model = gfxGetModel(folder, buffer, 0, 0x142);
		if (model) {
			HeadlightTexture = model->Shaders[0]->Texture0;
			HeadlightTexture->AddRef();
			gfxReleaseModel(model);
		} else {
			HeadlightTexture = gfxGetTexture("fx_headlight_tex", true, false);
		}
	}
	if (HeadlightTexture)
		HeadlightTexture->SetTexEnv(HeadlightTexture->TexEnv | 0x10001);
}

// 0x004E5260
mcCarModelType *mcCarModelManager::Create(const char *folder, const char *name, bool damage, bool highLods, bool bike)
{
	char typeName[256];
	formatf(typeName, sizeof(typeName), "%s%s%s", name, highLods ? "_high" : "", damage ? "_dmg" : "_nodmg");
#line 1849 "carmodeltype.c"
	mcCarModelType *type = NEW mcCarModelType;
	type->SetName(typeName);
	AddType(type);
	type->Load(folder, name, damage, highLods, bike);
	return type;
}
