#include "mcgame/checkpoint.h"

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "mceffects/mcshadow.h"
#include "mcgame/mcdata.h"
#include "mcgame/racemgr.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "gfx/viewport.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"


// What turns over a checkpoint or a goal.
enum { ICON_ARROW, ICON_ARROWS, ICON_CHECKER, ICON_FLAG, ICON_BOMB, NumIcons };

static const char *LookNames[mcCP::NumKinds] = { "cp", "activecp", "finalcp", "unorderedcp", "ctfpickupcp", "ctfdropoffcp" };

static gfxModel *IconModels[NumIcons];
static mcCP *Looks[mcCP::NumKinds];
static gfxModel *LightModel;
static gfxModel *SmokeModel;
static gfxTexture *NoiseTexture;
static int NumDiscVertices;
static bool AlwaysDraw;                                  // the hidden ones too, for -alwaysdrawcp
static mcShadowModel IconShadows[NumIcons];
static gfxMaterial LightMaterials[mcCP::NumKinds];
static gfxMaterial IconMaterials[mcCP::NumKinds];
static gfxMaterial SmokeMaterials[mcCP::NumKinds];
static Vector3 DiscVertices[32];

static float GoalSmoke;                                  // where the smoke of all goals is, goes up and down between 0 and 2
static bool ShowCheckpoints = true;
static bool GoalSmokeRises = true;

// 0x00492020
void FreeCheckpointModels()
{
	for (int i = 0; i < NumIcons; i++)
		gfxReleaseModel(IconModels[i]);
	IconShadows[ICON_ARROW].Free();
	IconShadows[ICON_ARROWS].Free();
	IconShadows[ICON_FLAG].Free();
	IconShadows[ICON_CHECKER].Free();
	IconShadows[ICON_BOMB].Free();
	if (LightModel)
		gfxReleaseModel(LightModel);
	if (SmokeModel)
		gfxReleaseModel(SmokeModel);
	gfxReleaseTexture(NoiseTexture);
	for (int j = 0; j < mcCP::NumKinds; j++) {
		if (Looks[j])
			delete Looks[j];
	}
}

// 0x004922F0
void DrawGoal(const Vector3 &position, float height, float radius, bool flag, bool ctf)
{
	if (!ShowCheckpoints)
		return;
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 128);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetTexture(NoiseTexture);
	Matrix34 world;
	world.Identity3x3();
	world.d = position;
	gfxRenderState::SetWorld(world);
	mcCP *look = Looks[mcCP::CTF_PICKUP];
	if (!flag)
		look = Looks[mcCP::CTF_DROPOFF];

	if (GoalSmokeRises)
		GoalSmoke += datTimeManager::GetSeconds() * look->m_smokeRate;
	else
		GoalSmoke -= datTimeManager::GetSeconds() * look->m_smokeRate;
	if (GoalSmoke > 2.0f)
		GoalSmokeRises = !GoalSmokeRises;
	else if (GoalSmoke <= 0.0f)
		GoalSmokeRises = !GoalSmokeRises;

	gfxRenderState::SetCull(gfxCullNone);
	if (LightModel) {
		gfxRenderState::SetColor(PackColor(look->m_lightColor));
		gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
		Matrix34 matrix;
		Vector3 camera((const Vector3 &)gfxRenderState::GetCamera().d);
		matrix.d = world.d;
		matrix.c = camera - matrix.d;
		matrix.c.y = 0.0f;
		matrix.c.Normalize();
		matrix.b.Set(0.0f, 1.0f, 0.0f);
		matrix.a.Cross(matrix.c, matrix.b);
		matrix.Scale(radius, height * 0.5f, radius);
		gfxRenderState::SetWorld(matrix);
		LightModel->Draw(LightModel->Shaders, 1);
	}

	gfxRenderState::SetTexture(NoiseTexture);
	gfxRenderState::SetBlendSet((gfxBlendSet)11, 128);
	Matrix34 matrix;
	matrix.Identity3x3();
	matrix.d = position;
	matrix.d.y += height * 0.5f;
	matrix.d.y -= height * 0.5f;
	matrix.c = (const Vector3 &)gfxRenderState::GetCamera().d - world.d;
	matrix.c.y = 0.0f;
	matrix.c.Normalize();
	matrix.b.Set(0.0f, 1.0f, 0.0f);
	matrix.a.Cross(matrix.c, matrix.b);
	matrix.Scale(radius, height * 0.5f, radius);
	gfxRenderState::SetWorld(matrix);
	float smokeScale = height * 0.05f;
	gfxRenderState::SetTexTransform(0, 2, false, gfxTexCoord0);
	gfxRenderState::SetColor(PackColor(look->m_smoke1Color));
	Matrix44 smoke;
	smoke.Identity();
	smoke.b.Scale(smokeScale);
	smoke.c.x = GoalSmoke;
	gfxRenderState::SetTexMatrix(0, smoke);
	SmokeModel->Draw(SmokeModel->Shaders, 1);
	smoke.Identity();
	smoke.c.x = -GoalSmoke;
	smoke.b.Scale(smokeScale);
	gfxRenderState::SetTexMatrix(0, smoke);
	gfxRenderState::SetColor(PackColor(look->m_smoke2Color));
	SmokeModel->Draw(SmokeModel->Shaders, 1);
	gfxRenderState::SetTexTransform(0, 0, false, gfxTexCoord0);

	int icon;
	if (flag)
		icon = ctf ? ICON_FLAG : ICON_BOMB;
	else
		icon = ICON_CHECKER;
	Matrix34 iconMatrix;
	iconMatrix.Identity3x3();
	iconMatrix.d.Set(position);
	if (flag)
		iconMatrix.Rotate(iconMatrix.b, datTimeManager::GetElapsedTime() * -2.0f);
	else {
		iconMatrix.a.Set((const Vector3 &)gfxRenderState::GetCamera().a);
		iconMatrix.b.Set((const Vector3 &)gfxRenderState::GetCamera().b);
		iconMatrix.c.Set((const Vector3 &)gfxRenderState::GetCamera().c);
	}
	iconMatrix.Scale(look->m_iconScale);
	iconMatrix.d.y += look->m_iconHeight;
	IconShadows[icon].SetMatrix(iconMatrix);
	gfxRenderState::SetBlendSet((gfxBlendSet)11, 128);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
	gfxRenderState::SetColor(0xffffffff);
	IconShadows[icon].FindOutline((const Vector3 &)gfxRenderState::GetCamera().d);
	if (IconShadows[icon].NumOutlineEdges) {
		for (int i = 0; i < IconShadows[icon].NumEdges; i++) {
			if (IconShadows[icon].Edges[i].IsOutline) {
				vglBegin(gfxLines, 2);
				float t = (float)i / IconShadows[icon].NumEdges;
				Vector3 start, end;
				start = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[0]];
				end = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[1]];
				TransformInOrder<231, 132, 132>(start, start, IconShadows[icon].Matrix);
				TransformInOrder<231, 132, 132>(end, end, IconShadows[icon].Matrix);
				Vector3 point;
				point.Lerp(LocalRandom.frand(), start, end);
				vglColor(look->m_lineStartColor);
				vglTexCoord2f(0.0f, t);
				vgl_VERTEX_VCT1(world.d);
				vglColor(look->m_lineEndColor);
				vglTexCoord2f(1.0f, t);
				vgl_VERTEX_VCT1(point);
				vglEnd();
			}
		}
		for (int i = 0; i < IconShadows[icon].NumEdges; i++) {
			if (IconShadows[icon].Edges[i].IsOutline) {
				vglBegin(gfxTriangles, 3);
				Vector3 start, end;
				start = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[0]];
				end = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[1]];
				float light = LocalRandom.frand() * 0.25f + 0.25f;
				start.Dot(IconShadows[icon].Matrix);
				end.Dot(IconShadows[icon].Matrix);
				vglTexCoord2f(GoalSmoke, 0.0f);
				vglColor3f(light * look->m_lineStartColor.x, light * look->m_lineStartColor.y, light * look->m_lineStartColor.z);
				vgl_VERTEX_VCT1(world.d);
				vglTexCoord2f(GoalSmoke, 1.0f);
				vglColor3f(light * look->m_lineEndColor.x, light * look->m_lineEndColor.y, light * look->m_lineEndColor.z);
				vgl_VERTEX_VCT1(start);
				vglTexCoord2f(GoalSmoke + 1.0f, 1.0f);
				vgl_VERTEX_VCT1(end);
				vglEnd();
			}
		}
	}

	float light = LocalRandom.frand() * (look->m_iconColor.w * 0.2f) + 0.8f;
	Matrix44 noise;
	noise.Identity();
	noise.c.Set(0.0f, fmodf(datTimeManager::GetElapsedTime() * 0.2f, 1.0f), 0.0f, 0.0f);
	noise.a.Scale(0.25f);
	noise.b.Scale(0.25f);
	noise.d.Scale(0.25f);
	gfxRenderState::SetTexTransform(0, 2, false, gfxTexCoord0);
	gfxRenderState::SetTexMatrix(0, noise);
	gfxRenderState::SetWorld(IconShadows[icon].Matrix);
	gfxRenderState::SetColor(PackColor(light * look->m_iconColor.x, light * look->m_iconColor.y, light * look->m_iconColor.z));
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
	if (IconModels[icon])
		IconModels[icon]->Draw(IconModels[icon]->Shaders, 1);
	vglColor3f(light * look->m_iconColor.x, light * look->m_iconColor.y, light * look->m_iconColor.z);
	IconShadows[icon].DrawOutline();
	gfxRenderState::SetTexTransform(0, 0, false, gfxTexCoord0);
	gfxRenderState::SetCull(gfxCullClockwise);
}


static float MarkerSmoke;                                // the same for the checkpoints

static bool MarkerSmokeRises = true;

// 0x004932F0
void mcCheckpointMarker::Draw(int player)
{
	if (!ShowCheckpoints)
		return;
	gfxRenderState::SetColorWrite(true, true);
	int type = RACEMGR->Race->Type;
	bool unordered = type == mcRaceConfig::TYPE_UNORDERED || type == mcRaceConfig::TYPE_UNORDERED_TIME_LOCAL ||
		type == mcRaceConfig::TYPE_UNORDERED_TIME_GLOBAL;
	if (State[player] == STATE_HIDDEN) {
		if (type == mcRaceConfig::TYPE_LOSE_COPS)
			SetState(player, STATE_APPEARING);
		if (IsNext(player)) {
			if (RACEMGR->Race->Players[player].LapsLeft > 0)
				SetState(player, STATE_APPEARING);
		} else if (unordered && !Next && RACEMGR->Race->Players[player].Checkpoints == RACEMGR->Race->NumCheckpoints - 1 &&
			RACEMGR->Race->Players[player].LapsLeft <= 1)
			SetState(player, STATE_APPEARING);
	}
	if (!AlwaysDraw && State[player] == STATE_HIDDEN)
		return;

	if (LightModel) {
		float height, radius;
		if (Checkpoint) {
			height = Checkpoint->Height;
			radius = Checkpoint->Radius;
		} else {
			height = LightHeight;
			radius = LightRadius;
		}
		Vector4 bottom(Matrix.d.x, Matrix.d.y, Matrix.d.z, radius);
		Vector4 top(Matrix.d.x, GetVisibility(player) * height * 0.5f + Matrix.d.y, Matrix.d.z, radius);
		if (gfxPipeline::m_Viewport->IsCapsuleCulled(bottom, top))
			return;
	}

	const Vector3 &position = Matrix.d;
	const Vector4 &eye = gfxRenderState::GetCamera().d;
	float dx = position.x - eye.x;
	float dy = position.y - eye.y;
	float dz = position.z - eye.z;
	float dist2 = dz * dz + dy * dy + dx * dx;
	float fade;
	if (dist2 > 750.0f * 750.0f)
		fade = 0.0f;
	else if (dist2 > 700.0f * 700.0f)
		fade = 1.0f - (dist2 - 700.0f * 700.0f) * (1.0f / (750.0f * 750.0f - 700.0f * 700.0f));
	else
		fade = 1.0f;

	gfxRenderState::Default();
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 128);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetTexture(NoiseTexture);
	gfxRenderState::SetWorld(Matrix);
	ChooseLook(player);
	mcCP *look = Look;
	if (Checkpoint) {
		SetLightHeight(Checkpoint->Height);
		SetLightRadius(Checkpoint->Unknown100);
	}

	if (MarkerSmokeRises)
		MarkerSmoke += datTimeManager::GetSeconds() * look->m_smokeRate;
	else
		MarkerSmoke -= datTimeManager::GetSeconds() * look->m_smokeRate;
	if (MarkerSmoke > 2.0f)
		MarkerSmokeRises = !MarkerSmokeRises;
	else if (MarkerSmoke <= 0.0f)
		MarkerSmokeRises = !MarkerSmokeRises;

	if (LightModel) {
		LightMaterials[LookIndex].Diffuse = look->m_lightColor;
		gfxRenderState::SetMaterial(&LightMaterials[LookIndex]);
		gfxRenderState::SetColor(PackColor(look->m_lightColor));
		gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
		Matrix34 matrix;
		Vector3 camera((const Vector3 &)gfxRenderState::GetCamera().d);
		matrix.d = Matrix.d;
		matrix.c = camera - Matrix.d;
		matrix.c.y = 0.0f;
		matrix.c.Normalize();
		matrix.b.Set(0.0f, 1.0f, 0.0f);
		matrix.a.Cross(matrix.c, matrix.b);
		matrix.Scale(LightRadius, GetVisibility(player) * LightHeight * 0.5f, LightRadius);
		gfxRenderState::SetWorld(matrix);
		LightModel->Draw(LightModel->Shaders, 1);
		gfxRenderState::SetMaterial(&gfxMaterial::FlatWhite);

		matrix.Scale(1.0f, 0.5f, 1.0f);
		gfxRenderState::SetWorld(matrix);
		gfxRenderState::SetTexTransform(0, 2, false, gfxTexCoord0);
		float visibility = GetVisibility(player);
		if (visibility < 0.1f)
			visibility = 0.1f;
		Vector4 color = look->m_smoke1Color;
		SmokeMaterials[LookIndex].Diffuse = color;
		color.Scale(visibility);
		gfxRenderState::SetMaterial(&SmokeMaterials[LookIndex]);
		gfxRenderState::SetColor(PackColor(color));
		Matrix44 smoke;
		smoke.Identity();
		smoke.c.x = MarkerSmoke;
		smoke.b.Scale(GetVisibility(player) * LightHeight * 0.025f);
		gfxRenderState::SetTexMatrix(0, smoke);
		if (SmokeModel)
			SmokeModel->Draw(SmokeModel->Shaders, 1);
		smoke.c.x *= -1.0f;
		gfxRenderState::SetTexMatrix(0, smoke);
		gfxRenderState::SetMaterial(&SmokeMaterials[LookIndex]);
		color = look->m_smoke2Color;
		color.Scale(visibility);
		SmokeMaterials[LookIndex].Diffuse = look->m_smoke2Color;
		gfxRenderState::SetColor(PackColor(color));
		if (SmokeModel)
			SmokeModel->Draw(SmokeModel->Shaders, 1);
		gfxRenderState::SetMaterial(&gfxMaterial::FlatWhite);
		gfxRenderState::SetTexTransform(0, 0, false, gfxTexCoord0);
	}

	int icon = ICON_ARROW;
	mcRaceBase *race = RACEMGR->Race;
	if (race->Players[player].Checkpoints == race->NumCheckpoints - 1 && race->Players[player].LapsLeft <= 1 && !Next)
		icon = ICON_CHECKER;
	else if (unordered)
		icon = ICON_ARROW;
	Matrix34 matrix;
	matrix = Matrix;
	if (Checkpoint) {
		float arrowHeight = Checkpoint->ArrowHeight;
		matrix.d.y += arrowHeight;
	}
	if (icon == ICON_ARROW) {
		if (Next)
			matrix.LookAt(Next->Matrix.d);
		else
			matrix.LookAt(RACEMGR->Race->Checkpoints[0].Marker.Matrix.d);
		if (unordered) {
			matrix.Rotate(matrix.b, datTimeManager::GetElapsedTime() * -6.0f);
			matrix.Rotate(matrix.c, datTimeManager::GetElapsedTime() * -4.0f);
		} else
			matrix.Rotate(matrix.c, datTimeManager::GetElapsedTime() * -1.0f);
	} else {
		Vector3 camera((const Vector3 &)gfxRenderState::GetCamera().d);
		matrix.c = camera - matrix.d;
		matrix.c.y = 0.0f;
		matrix.c.Normalize();
		matrix.b.Set(0.0f, 1.0f, 0.0f);
		matrix.a.Cross(matrix.c, matrix.b);
	}
	if (Checkpoint && Checkpoint->ArrowScale)
		matrix.Scale(look->m_iconScale * 0.5f);
	else
		matrix.Scale(look->m_iconScale);
	IconShadows[icon].SetMatrix(matrix);

	gfxRenderState::SetTexture(NoiseTexture);
	gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
	gfxRenderState::SetWorld(M34_IDENTITY);
	IconShadows[icon].FindOutline((const Vector3 &)gfxRenderState::GetCamera().d);
	if (fade > 0.0f && IconShadows[icon].NumOutlineEdges) {
		vglBegin(gfxLines, IconShadows[icon].NumOutlineEdges * 2);
		unsigned int startColor = PackColor(look->m_lineStartColor.x, look->m_lineStartColor.y, look->m_lineStartColor.z, look->m_lineStartColor.w * fade);
		unsigned int endColor = PackColor(look->m_lineEndColor.x, look->m_lineEndColor.y, look->m_lineEndColor.z, look->m_lineEndColor.w * fade);
		for (int i = 0; i < IconShadows[icon].NumEdges; i++) {
			if (IconShadows[icon].Edges[i].IsOutline) {
				float t = (float)i / IconShadows[icon].NumEdges;
				Vector3 start, end;
				start = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[0]];
				end = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[1]];
				TransformInOrder<231, 132, 132>(start, start, IconShadows[icon].Matrix);
				TransformInOrder<231, 132, 132>(end, end, IconShadows[icon].Matrix);
				Vector3 point;
				point.Lerp(LocalRandom.frand(), start, end);
				vglColor(startColor);
				vglTexCoord2f(0.0f, t);
				vgl_VERTEX_VCT1(Matrix.d);
				vglColor(endColor);
				vglTexCoord2f(1.0f, t);
				vgl_VERTEX_VCT1(point);
			}
		}
		vglEnd();
		vglBegin(gfxTriangles, IconShadows[icon].NumOutlineEdges * 3);
		for (int i = 0; i < IconShadows[icon].NumEdges; i++) {
			if (IconShadows[icon].Edges[i].IsOutline) {
				Vector3 start, end;
				start = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[0]];
				end = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[1]];
				float light = (LocalRandom.frand() * 0.25f + 0.25f) * fade;
				TransformInOrder<231, 123, 123>(start, start, IconShadows[icon].Matrix);
				TransformInOrder<231, 123, 123>(end, end, IconShadows[icon].Matrix);
				vglTexCoord2f(MarkerSmoke, 0.0f);
				vglColor3f(light * look->m_lineStartColor.x, light * look->m_lineStartColor.y, light * look->m_lineStartColor.z);
				vgl_VERTEX_VCT1(Matrix.d);
				vglTexCoord2f(MarkerSmoke, 1.0f);
				vglColor3f(light * look->m_lineEndColor.x, light * look->m_lineEndColor.y, light * look->m_lineEndColor.z);
				vgl_VERTEX_VCT1(start);
				vglTexCoord2f(MarkerSmoke + 1.0f, 1.0f);
				vgl_VERTEX_VCT1(end);
			}
		}
		vglEnd();
	}

	if (icon == ICON_CHECKER)
		gfxRenderState::SetBlendSet((gfxBlendSet)11, 128);
	else
		gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
	float alpha = Clamp(look->m_iconColor.w, 0.0f, 1.0f);
	if (!Next)
		alpha = 1.0f;
	alpha *= fade;
	if (alpha > 0.0f) {
		IconMaterials[LookIndex].Diffuse.Set(alpha * look->m_iconColor.x, alpha * look->m_iconColor.y, alpha * look->m_iconColor.z, 1.0f);
		Matrix44 noise;
		noise.Identity();
		noise.c.Set(0.0f, fmodf(datTimeManager::GetElapsedTime() * 0.2f, 1.0f), 0.0f, 0.0f);
		noise.a.Scale(0.25f);
		noise.b.Scale(0.25f);
		noise.d.Scale(0.25f);
		gfxRenderState::SetTexTransform(0, 2, false, gfxTexCoord0);
		gfxRenderState::SetTexMatrix(0, noise);
		gfxRenderState::SetWorld(IconShadows[icon].Matrix);
		gfxRenderState::SetMaterial(&IconMaterials[LookIndex]);
		gfxRenderState::SetColor(PackColor(alpha * look->m_iconColor.x, alpha * look->m_iconColor.y, alpha * look->m_iconColor.z,
			alpha * look->m_iconColor.w));
		if (IconModels[icon])
			IconModels[icon]->Draw(IconModels[icon]->Shaders, 1);
		gfxRenderState::SetMaterial(&gfxMaterial::FlatWhite);
		vglColor3f(alpha * look->m_iconColor.x, alpha * look->m_iconColor.y, alpha * look->m_iconColor.z);
		IconShadows[icon].DrawOutline();
	}
	gfxRenderState::SetTexTransform(0, 0, false, gfxTexCoord0);

	// The disc on the street.
	gfxRenderState::Default();
	gfxRenderState::SetCull(gfxCullClockwise);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 128);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetTexture(0);
	gfxRenderState::SetWorld(Ground);
	gfxRenderState::SetTexture(0);
	vglBegin(gfxTriangleFan, NumDiscVertices + 1);
	vglColor(PackColor(look->m_innerDiscColor1));
	vgl_VERTEX_VCT1(0.0f, 0.1f, 0.0f);
	vglColor(PackColor(look->m_innerDiscColor2));
	for (int k = 0; k < NumDiscVertices; k++)
		vgl_VERTEX_VCT1(DiscVertices[k].x * LightRadius, DiscVertices[k].y + 0.1f, DiscVertices[k].z * LightRadius);
	vglEnd();

	float outerRadius = 10.0f;
	if (Checkpoint)
		outerRadius = Checkpoint->Radius;
	vglBegin(gfxTriangleStrip, NumDiscVertices * 2);
	vglColor(PackColor(look->m_outerDiscColor2));
	for (int l = 0; l < NumDiscVertices; l++) {
		vglColor(look->m_outerDiscColor1);
		vgl_VERTEX_VCT1(LightRadius * DiscVertices[l].x, DiscVertices[l].y + 0.1f, LightRadius * DiscVertices[l].z);
		vglColor(look->m_outerDiscColor2);
		vgl_VERTEX_VCT1(DiscVertices[l].x * outerRadius, DiscVertices[l].y + 0.1f, DiscVertices[l].z * outerRadius);
	}
	vglEnd();
}

// 0x005C3560
mcCheckpointMarker::~mcCheckpointMarker()
{
}

// 0x004920C0
void mcCheckpointMarker::Reset()
{
	for (int i = 0; i < 8; i++) {
		int type = RACEMGR->Race->Type;
		if (type == mcRaceConfig::TYPE_UNORDERED || type == mcRaceConfig::TYPE_UNORDERED_TIME_LOCAL ||
			type == mcRaceConfig::TYPE_UNORDERED_TIME_GLOBAL || type == mcRaceConfig::TYPE_LOSE_COPS) {
			if (Next)
				SetState(i, STATE_APPEARING);
			else
				SetState(i, STATE_HIT);
		} else
			SetState(i, STATE_HIT);
	}
	Look = Looks[mcCP::NORMAL];
}

// 0x00492120
void mcCheckpointMarker::UpdateStates()
{
	for (int i = 0; i < 8; i++) {
		switch (State[i]) {
		case STATE_HIT:
			SetState(i, STATE_HIDDEN);
			break;
		case STATE_APPEARING:
			StateTime[i] += datTimeManager::GetSeconds() * 0.5f;
			if (StateTime[i] >= 1.0f)
				SetState(i, STATE_SHOWN);
			break;
		}
	}
}

// 0x00492180
void mcCheckpointMarker::Update()
{
	UpdateStates();
}

// 0x00492190
float mcCheckpointMarker::GetVisibility(int player)
{
	switch (State[player]) {
	case STATE_HIT:
		return 1.0f - StateTime[player];
	case STATE_APPEARING:
		return StateTime[player];
	default:
		return 1.0f;
	}
}

// 0x004921D0
bool mcCheckpointMarker::IsNext(int player)
{
	int checkpoint = RACEMGR->Race->Players[player].Checkpoint;
	if (checkpoint != -1 && &RACEMGR->Race->Checkpoints[checkpoint].Marker == this)
		return true;
	return false;
}

// 0x00492210
mcCP *mcCheckpointMarker::ChooseLook(int player)
{
	mcRaceBase *race = RACEMGR->Race;
	int type = race->Type;
	if (State[player] == STATE_HIT)
		return Look;
	if (Checkpoint == &race->Checkpoints[race->NumCheckpoints - 1] && race->Players[player].LapsLeft <= 1) {
		Look = Looks[mcCP::FINAL];
		LookIndex = mcCP::FINAL;
	} else if (type == mcRaceConfig::TYPE_UNORDERED || type == mcRaceConfig::TYPE_UNORDERED_TIME_LOCAL || type == mcRaceConfig::TYPE_UNORDERED_TIME_GLOBAL) {
		Look = Looks[mcCP::UNORDERED];
		LookIndex = mcCP::UNORDERED;
	} else {
		Look = Looks[mcCP::NORMAL];
		LookIndex = mcCP::NORMAL;
		int next = RACEMGR->Race->Players[player].Checkpoint;
		if (next != -1 && &RACEMGR->Race->Checkpoints[next].Marker == this) {
			Look = Looks[mcCP::ACTIVE];
			LookIndex = mcCP::ACTIVE;
		}
	}
	return Look;
}

// 0x00493290
void FUN_00493290()
{
	gfxRenderState::SetTexture(0);
	gfxCompare compare = gfxRenderState::GetAlphaCompare();
	gfxRenderState::SetAlphaCompare(gfxCompareAlways);
	gfxRenderState::SetColorWrite(false, true);
	gfxDrawRect(0, 0, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0, 0, 0, 0, 0, 0, 0, 0.0f);
	gfxRenderState::SetColorWrite(true, true);
	gfxRenderState::SetAlphaCompare(compare);
}

// 0x00494910
mcCP::mcCP()
{
	m_lineStartColor.Set(0.15f, 0.95f, 0.9f, 1.0f);
	m_lineEndColor.Set(0.0f, 0.0f, 0.0f, 0.0f);
	m_lightColor.Set(0.15f, 0.95f, 0.9f, 0.15f);
	m_smoke1Color.Set(0.15f, 0.95f, 0.9f, 0.15f);
	m_smoke2Color.Set(0.15f, 0.95f, 0.9f, 0.15f);
	m_lightColor.Scale(0.125f);
	m_lightColor.w = 1.0f;
	m_smoke1Color.Scale(0.125f);
	m_smoke2Color.Scale(0.125f);
	m_innerDiscColor1.Set(0.15f, 0.95f, 0.9f, 0.25f);
	m_innerDiscColor2.Set(0.15f, 0.95f, 0.9f, 0.25f);
	m_outerDiscColor1.Set(m_innerDiscColor1);
	m_outerDiscColor2.Set(m_innerDiscColor1);
	m_outerDiscColor2.w = 0.0f;
	m_smokeRate = 0.02f;
	m_iconScale = 7.0f;
	m_iconHeight = 10.0f;
	m_iconColor.Set(0.15f, 0.95f, 0.9f, 1.0f);
	Unknown0C = 0;
}

// 0x00494AD0
const char *mcCP::GetDirName()
{
	return "tune/checkpoint";
}

// 0x00494AE0
const char *mcCP::GetClassName()
{
	return "mcCP";
}

// 0x00494B20
void mcCP::FileIO(datParser &parser)
{
	parser.AddValue("m_lineStartColor", &m_lineStartColor);
	parser.AddValue("m_lineEndColor", &m_lineEndColor);
	parser.AddValue("m_lightColor", &m_lightColor);
	parser.AddValue("m_iconColor", &m_iconColor);
	parser.AddValue("m_innerDiscColor1", &m_innerDiscColor1);
	parser.AddValue("m_innerDiscColor2", &m_innerDiscColor2);
	parser.AddValue("m_outerDiscColor1", &m_outerDiscColor1);
	parser.AddValue("m_outerDiscColor2", &m_outerDiscColor2);
	parser.AddValue("m_smoke1Color", &m_smoke1Color);
	parser.AddValue("m_smoke2Color", &m_smoke2Color);
	parser.AddValue("m_smokeRate", &m_smokeRate);
	parser.AddValue("m_iconScale", &m_iconScale);
	parser.AddValue("m_iconHeight", &m_iconHeight);
}

// 0x00494C60
mcCheckpointMarker::mcCheckpointMarker()
{
	Matrix.Identity();
	Next = 0;
	Reset();
	Look = Looks[mcCP::NORMAL];
	for (int i = 0; i < 8; i++)
		SetState(i, STATE_HIDDEN);
	Checkpoint = 0;
	Next = 0;
	LookIndex = mcCP::NORMAL;
	LightRadius = 5.0f;
	LightHeight = 300.0f;
}

// 0x00494CE0
void LoadCheckpointModels()
{
	IconModels[ICON_ARROW] = gfxGetModel("model", "hud_arrow_01x_h", 0, 0x112);
	IconModels[ICON_ARROWS] = gfxGetModel("model", "arrow4", 0, 0x112);
	IconModels[ICON_FLAG] = gfxGetModel("model", "checkpoint_flag", 0, 0x112);
	IconModels[ICON_CHECKER] = gfxGetModel("model", "checker", 0, 0x112);
	IconModels[ICON_BOMB] = gfxGetModel("model", "bomb_icon", 0, 0x112);
	IconShadows[ICON_ARROW].Load("hud_arrow_01x_h", false);
	IconShadows[ICON_ARROWS].Load("arrow4_em", false);
	IconShadows[ICON_FLAG].Load("checkpoint_flag_em", false);
	IconShadows[ICON_CHECKER].Load("checker_em", false);
	IconShadows[ICON_BOMB].Load("bomb_icon_em", false);
	LightModel = gfxGetModel("model", "hud_checkpoint_01x_h", 0, 0x112);
	SmokeModel = gfxGetModel("model", "hud_checkpoint_02x_h", 0, 0x112);
	if (LightModel) {
		gfxTexture *texture = LightModel->Shaders[0]->Texture0;
		texture->SetTexEnv(texture->TexEnv | 0x10001);
	}
	NoiseTexture = gfxGetTexture("fx_noise", false, false);
	for (int i = 0; i < mcCP::NumKinds; i++) {
		LightMaterials[i] = gfxMaterial::FlatWhite;
		IconMaterials[i] = gfxMaterial::FlatWhite;
		SmokeMaterials[i] = gfxMaterial::FlatWhite;
	}
	NumDiscVertices = 32;
	for (int j = 0; j < NumDiscVertices; j++) {
		DiscVertices[j].Set(1.0f, 0.0f, 0.0f);
		DiscVertices[j].RotateY((float)j / (NumDiscVertices - 1) * (2.0f * PI));
	}
	for (int k = 0; k < mcCP::NumKinds; k++) {
		char name[64];
		formatf(name, sizeof(name), "%s_%s", LookNames[k], "losangeles");
		Looks[k] = NEW mcCP;
		Looks[k]->SetName(name);
		Looks[k]->SetUnknown08();
		Looks[k]->Load();
	}
	if (datArgParser::Get("alwaysdrawcp"))
		AlwaysDraw = true;
}

// 0x00495040
void mcCheckpointMarker::FindGround()
{
	phSegment segment;
	phIntersection intersection;
	Vector3 start(Matrix.d.x, Matrix.d.y + 1.0f, Matrix.d.z);
	Vector3 end(Matrix.d.x, Matrix.d.y - 1.0f, Matrix.d.z);
	segment.Set(start, end);
	if (PHLEVEL->TestSegment(&segment, &intersection, 0, phLevel::AllTypes)) {
		Ground.b = intersection.Normal;
		Vector3 forward(1.0f, 0.0f, 0.0f);
		Ground.a.Cross(Ground.b, forward);
		Ground.c.Cross(Ground.a, Ground.b);
	} else
		Ground.Identity();
	Ground.d = Matrix.d;
}
