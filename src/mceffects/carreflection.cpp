// The light of the headlights on the world, and what the cars reflect. The file name and the names are ours.
#include "mceffects/carreflection.h"
#include "mceffects/mceffects.h"

#include "core/output.h"
#include "gfx/cubemap.h"
#include "gfx/rstate.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "vector/matrix44.h"

#include <math.h>
#include "mcgame/car.h"
#include "mcgame/carmodel.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mceffects/mcspotlight.h"
#include "vector/matrix34.h"


gfxTexture *HeadlightMask;                               // 0x006C238C
gfxTexture *DetailMap;                                   // 0x006C2390
Matrix44 HeadlightTexMatrix;                             // 0x006C2398
Matrix44 ViewTexMatrix;                                  // 0x006C23D8
bool HeadlightProjectionD3D;                             // 0x006C2418, z goes from 0 to 1
bool UseDetailMap = true;                                // 0x00662E39
float HeadlightFov = 0.695f;                             // 0x00662E3C, in radians
float HeadlightAspect = 2.2f;                            // 0x00662E40
float HeadlightFar = 200.0f;                             // 0x00662E44
float HeadlightNear;                                     // 0x006C2394
bool UseMakeProjection = true;                           // 0x00662E5C
float DetailScale = 0.9f;                                // 0x00662E4C
float ProjectionSign = -1.0f;                            // 0x00662E58

int mcCarReflection::Mode;
gfxTexture *mcCarReflection::CarTextures[mcRaceConfig::MaxPlayers];

// 0x00511BC0
void LoadHeadlights()
{
	HeadlightMask = gfxGetTexture("fx_headlight_mask", true, 0);
	if (HeadlightMask)
		HeadlightMask->SetTexEnv(HeadlightMask->TexEnv | gfxTexEnvClamp);
	DetailMap = gfxGetTexture("fx_detail_map", true, 0);
}

// 0x00511CE0
void FreeHeadlights()
{
	gfxReleaseTexture(HeadlightMask);
	gfxReleaseTexture(DetailMap);
}


// 0x00511D80
void MakeProjection(float fov, float aspect, float nearClip, float farClip, Matrix44 &matrix)
{
	float scale = (float)(1.0f / tan(fov * (3.14159265f / 180.0f) * 0.5f));
	matrix.Zero();
	matrix.a.x = scale / aspect;
	matrix.b.y = scale;
	float range = farClip - nearClip;
	if (HeadlightProjectionD3D) {
		float depth = farClip / range;
		matrix.c.z = ProjectionSign * depth;
		matrix.c.w = ProjectionSign;
		matrix.d.z = -(depth * nearClip);
	} else {
		float depth = 1.0f / range;
		matrix.c.z = (nearClip + farClip) * ProjectionSign * depth;
		matrix.c.w = ProjectionSign;
		matrix.d.z = depth * nearClip * farClip * -2.0f;
	}
}


// 0x00511E20
void mcCarReflection::FUN_00511e20()
{
	Matrix44 camera;
	memcpy(&camera, &gfxRenderState::GetCamera(), sizeof(camera));
	Matrix34 car;
	car.Identity();
	car.Set(GetPlayer(PLAYERMGR->GetCurrent())->Car->Matrix);
	Matrix34 aim;
	GetPlayer(PLAYERMGR->GetCurrent())->Car->GetModel()->GetHeadlight(0)->GetAim(aim);
	Matrix34 light;
	light.Dot(aim, car);
	Matrix44 inverse;
	inverse.FromMatrix34(light);
	inverse.Inverse();

	Matrix44 bias;
	bias.a.Set(0.5f, 0.0f, 0.0f, 0.0f);
	bias.b.Set(0.0f, 0.5f, 0.0f, 0.0f);
	bias.c.Set(0.0f, 0.0f, 0.5f, 0.0f);
	bias.d.Set(0.5f, 0.5f, 0.5f, 1.0f);
	Matrix44 half;
	half.Identity();
	half.a.x = 0.5f;
	half.b.y = 0.5f;

	Matrix44 projection;
	if (UseMakeProjection) {
		MakeProjection(HeadlightFov * 57.295776f, HeadlightAspect, HeadlightNear, HeadlightFar, projection);
	} else {
		float nearClip = HeadlightNear;
		float farClip = HeadlightFar;
		float angle = HeadlightFov * 0.5f;
		float height = (float)(cos(angle) / sin(angle));
		float width = height / HeadlightAspect;
		projection.a.Set(nearClip / width * 2.0f, 0.0f, 0.0f, 0.0f);
		projection.b.Set(0.0f, nearClip / height * 2.0f, 0.0f, 0.0f);
		float depth = nearClip - farClip;
		projection.c.Set(0.0f, 0.0f, farClip / depth, -1.0f);
		projection.d.Set(0.0f, 0.0f, farClip * nearClip / depth, 0.0f);
	}

	Matrix44 matrix;
	matrix.Identity();
	matrix.Dot(camera);
	matrix.Dot(inverse);
	matrix.Dot(projection);
	matrix.Dot(bias);
	memcpy(&ViewTexMatrix, &matrix, sizeof(matrix));

	Matrix34 mask;
	mask.Set(light);
	mask.Rotate(mask.b, -1.57079633f);
	float size = 50.0f;
	if (GetPlayer(PLAYERMGR->GetCurrent())->Car->GetModel()->GetHeadlight(0)->HighBeam)
		size = 100.0f;
	mask.Scale(size, size, size);
	Vector3 offset;
	offset.Scale(mask.a, -0.03f);
	mask.d.Add(offset);
	inverse.FromMatrix34(mask);
	inverse.Inverse();
	bias.a.Set(0.5f, 0.0f, 0.0f, 0.0f);
	bias.b.Set(0.0f, 0.5f, 0.0f, 0.0f);
	bias.c.Set(0.0f, 0.0f, 0.5f, 0.0f);
	bias.d.Set(0.5f, 0.5f, 0.5f, 1.0f);
	MakeProjection(HeadlightFov * 57.295776f, HeadlightAspect, HeadlightNear, HeadlightFar, projection);
	matrix.Identity();
	matrix.Dot(camera);
	matrix.Dot(inverse);
	matrix.Dot(bias);
	memcpy(&HeadlightTexMatrix, &matrix, sizeof(matrix));
}

// 0x00512440
void mcCarReflection::End()
{
	if (Mode == MODE_CAR || Mode == MODE_OFF)
		return;
	if (Mode == MODE_WINDOWS)
		gfxBeginShader = 0;
	gfxRenderState::SetPixelProgram(gfxPixelTexture);
	for (int stage = 1; stage < 4; stage++) {
		gfxRenderState::SetTexture(stage, 0);
		gfxRenderState::SetTexTransform(stage, 0, false, gfxTexCoord1);
	}
	gfxDisableNextStage = true;
	Mode = MODE_OFF;
}

// 0x005125D0
void mcCarReflection::SetDetailMap()
{
	if (!UseDetailMap)
		return;
	gfxRenderState::SetTexSharp(1, true);
	gfxRenderState::SetTexture(1, DetailMap);
	Matrix44 unused;
	unused.Identity();
	Matrix44 rotation;
	rotation.Identity();
	rotation.MakeRotX(1.57079633f);
	rotation.a.Scale(DetailScale);
	rotation.b.Scale(DetailScale);
	rotation.c.Scale(DetailScale);
	Matrix44 camera;
	camera.Identity();
	memcpy(&camera, &gfxRenderState::GetCamera(), sizeof(camera));
	Matrix44 matrix;
	matrix.Dot(rotation, camera);
	gfxRenderState::SetTexMatrix(1, matrix);
	gfxRenderState::SetTexTransform(1, 2, false, gfxTexEyePosition);
}

// 0x00512960
void mcCarReflection::BeginShader(gfxMaterial *material, gfxTexture *texture0, gfxTexture *texture1)
{
	gfxRenderState::SetTexture(0, texture0);
	gfxRenderState::SetTexture(1, texture1);
	gfxRenderState::SetPixelProgram(texture1 ? gfxPixelHeadlightsWindows : gfxPixelHeadlights);
}

// 0x00512BE0
void mcCarReflection::Begin(int mode)
{
	if (Mode != MODE_OFF)
		End();
	Mode = mode;
	gfxDisableNextStage = false;
	switch (mode) {
	case MODE_WINDOWS:
		gfxRenderState::SetTexture(0, 0);
		gfxRenderState::SetTexture(1, 0);
		gfxRenderState::SetTexTransform(1, 0, false, gfxTexCoord1);
		gfxRenderState::SetTexSharp(1, false);
		gfxBeginShader = BeginShader;
		gfxRenderState::SetPixelProgram(gfxPixelHeadlights);
		break;
	case MODE_CAR:
		gfxCubeMap::SetPrograms(gfxVertexFresnelHeadlights, gfxPixelHeadlightsCar);
		break;
	case MODE_DETAIL:
		SetDetailMap();
		gfxRenderState::SetPixelProgram(gfxPixelHeadlightsDetail);
		break;
	}
	gfxRenderState::SetTexture(2, HeadlightMask);
	gfxRenderState::SetTexMatrix(2, HeadlightTexMatrix);
	gfxRenderState::SetTexTransform(2, 3, false, gfxTexEyePosition);
	gfxRenderState::SetTexture(3, CarTextures[0]);
	gfxRenderState::SetTexMatrix(3, ViewTexMatrix);
	gfxRenderState::SetTexTransform(3, 3, true, gfxTexEyePosition);
}
