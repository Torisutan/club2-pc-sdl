// The light of the headlights on the world, and what the cars reflect. The file name and the names are ours, the shaders are named after
// the messages.
#include "mceffects/carreflection.h"
#include "mceffects/mceffects.h"

#include "core/output.h"
#include "gfx/cubemap.h"
#include "gfx/dx9pipe.h"
#include "gfx/rstate.h"
#include "gfx/shader.h"
#include "gfx/mipchain.h"
#include "gfx/texpal.h"
#include "gfx/texture.h"
#include "vector/matrix44.h"

#include <math.h>
#include "mcgame/car.h"
#include "mcgame/carmodel.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mceffects/mcspotlight.h"
#include "vector/matrix34.h"


// The byte code of the shaders.
extern const DWORD FresnelHeadlightsCode[];              // 0x00648658
extern const DWORD ProjectedMaskCode[];                  // 0x00648970
extern const DWORD ProjectedMaskWindowsCode[];           // 0x00648A00
extern const DWORD ProjectedMaskCarCode[];               // 0x00648A98
extern const DWORD ProjectedMaskDetailMapCode[];         // 0x00648B18

bool HasHeadlightShaders;                                // 0x006C2350
IDirect3DVertexShader9 *FresnelHeadlightsShader;         // 0x006C2354
IDirect3DPixelShader9 *ProjectedMaskShader;              // 0x006C2358
IDirect3DPixelShader9 *ProjectedMaskWindowsShader;       // 0x006C235C
IDirect3DPixelShader9 *ProjectedMaskCarShader;           // 0x006C2360
IDirect3DPixelShader9 *ProjectedMaskDetailMapShader;     // 0x006C2364
gfxTexture *HeadlightMask;                               // 0x006C238C
gfxTexture *DetailMap;                                   // 0x006C2390
Matrix44 HeadlightTexMatrix;                             // 0x006C2398
Matrix44 ViewTexMatrix;                                  // 0x006C23D8
bool HeadlightProjectionD3D;                             // 0x006C2418, z goes from 0 to 1
bool UseHeadlightShaders = true;                         // 0x00662E38
bool UseDetailMap = true;                                // 0x00662E39
float HeadlightFov = 0.695f;                             // 0x00662E3C, in radians
float HeadlightAspect = 2.2f;                            // 0x00662E40
float HeadlightFar = 200.0f;                             // 0x00662E44
float HeadlightNear;                                     // 0x006C2394
bool UseMakeProjection = true;                           // 0x00662E5C
DWORD DetailLodBias = 0xc0000000;                         // 0x00662E48, -2 as a float
float DetailScale = 0.9f;                                // 0x00662E4C
float ProjectionSign = -1.0f;                            // 0x00662E58

int mcCarReflection::Mode;
gfxTexture *mcCarReflection::Textures[4];
unsigned int mcCarReflection::TexEnvs[4];
gfxTexture *mcCarReflection::CarTextures[mcRaceConfig::MaxPlayers];

// 0x00511BC0
void LoadHeadlights()
{
	HasHeadlightShaders = gfxHasPixelShaders && gfxMaxTextures >= 4;
	if (HasHeadlightShaders) {
		if (FAILED(gfxCreateVertexShader(FresnelHeadlightsCode, &FresnelHeadlightsShader)))
			Displayf("Failed to create fresnel headlights Vertex Shader");
		if (FAILED(gfxCreatePixelShader(ProjectedMaskCode, &ProjectedMaskShader)))
			Displayf("Failed to create projectedmask Pixel Shader");
		if (FAILED(gfxCreatePixelShader(ProjectedMaskWindowsCode, &ProjectedMaskWindowsShader)))
			Displayf("Failed to create projectedmaskwindows Pixel Shader");
		if (FAILED(gfxCreatePixelShader(ProjectedMaskCarCode, &ProjectedMaskCarShader)))
			Displayf("Failed to create projectedmaskcar Pixel Shader");
		if (FAILED(gfxCreatePixelShader(ProjectedMaskDetailMapCode, &ProjectedMaskDetailMapShader)))
			Displayf("Failed to create projectedmaskdetailmap Pixel Shader");
	}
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
	if (!HasHeadlightShaders)
		return;
	if (FresnelHeadlightsShader) {
		gfxReleaseShader(FresnelHeadlightsShader);
		FresnelHeadlightsShader = 0;
	}
	if (ProjectedMaskShader) {
		gfxReleaseShader(ProjectedMaskShader);
		ProjectedMaskShader = 0;
	}
	if (ProjectedMaskWindowsShader) {
		gfxReleaseShader(ProjectedMaskWindowsShader);
		ProjectedMaskWindowsShader = 0;
	}
	if (ProjectedMaskDetailMapShader) {
		gfxReleaseShader(ProjectedMaskDetailMapShader);
		ProjectedMaskDetailMapShader = 0;
	}
	if (ProjectedMaskCarShader) {
		gfxReleaseShader(ProjectedMaskCarShader);
		ProjectedMaskCarShader = 0;
	}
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
	if (Mode == MODE_CAR)
		return;
	switch (Mode) {
	case MODE_OFF:
		return;
	case MODE_WINDOWS:
		gfxRenderState::SetTexture(1, 0);
		gfxRenderState::SetTexMatrix(1, M44_IDENTITY);
		gfxSetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
		gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		gfxBeginShader = 0;
		break;
	case MODE_CAR:
		gfxCubeMap::SetVertexShader(0);
		gfxCubeMap::SetPixelShader(0);
		break;
	case MODE_DETAIL:
		gfxRenderState::SetTexture(1, 0);
		gfxRenderState::SetTexMatrix(1, M44_IDENTITY);
		gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		gfxSetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
		gfxSetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
		break;
	}
	if (HasHeadlightShaders && UseHeadlightShaders) {
		gfxSetPixelShader(0);
		gfxRenderState::SetTexture(2, 0);
		gfxRenderState::SetTexMatrix(2, M44_IDENTITY);
		gfxSetTextureStageState(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
		gfxSetTextureStageState(2, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		gfxSetTextureStageState(2, D3DTSS_TEXCOORDINDEX, 1);
		gfxSetTextureStageState(2, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
		gfxRenderState::SetTexture(3, 0);
		gfxRenderState::SetTexMatrix(3, M44_IDENTITY);
		gfxSetTextureStageState(3, D3DTSS_COLOROP, D3DTOP_DISABLE);
		gfxSetTextureStageState(3, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		gfxSetTextureStageState(3, D3DTSS_TEXCOORDINDEX, 1);
		gfxSetTextureStageState(3, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	}
	gfxDisableNextStage = true;
	Mode = MODE_OFF;
}

// 0x005125D0
void mcCarReflection::SetDetailMap()
{
	if (!UseDetailMap)
		return;
	gfxSetSamplerState(1, D3DSAMP_MIPMAPLODBIAS, DetailLodBias);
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
	if (!HasHeadlightShaders) {
		gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_MODULATE);
		gfxSetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		gfxSetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_CURRENT);
		gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		gfxSetTextureStageState(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
		gfxSetTextureStageState(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
	}
	gfxSetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
	gfxSetTextureStageState(1, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEPOSITION);
}

// 0x00512850
void mcCarReflection::SetTexture(int stage, gfxTexture *texture)
{
	if (Textures[stage] == texture)
		return;
	if (!texture) {
		lpD3DDevice->SetTexture(stage, 0);
	} else {
		lpD3DDevice->SetTexture(stage, texture->MipChain->Texture);
		if (texture->Palette)
			lpD3DDevice->SetCurrentTexturePalette(texture->Palette->Slot);
		unsigned int env = texture->TexEnv;
		if (env != TexEnvs[stage]) {
			gfxSetSamplerState(stage, D3DSAMP_ADDRESSU, (env & 1) << 1 | 1);
			gfxSetSamplerState(stage, D3DSAMP_ADDRESSV, (env & 0x10000) >> 15 | 1);
			gfxSetSamplerState(stage, D3DSAMP_MIPFILTER, env & gfxTexEnvMipmaps ? D3DTEXF_LINEAR : D3DTEXF_POINT);
			D3DTEXTUREFILTERTYPE filter = env & gfxTexEnvSmooth ? D3DTEXF_LINEAR : D3DTEXF_POINT;
			gfxSetSamplerState(stage, D3DSAMP_MINFILTER, filter);
			gfxSetSamplerState(stage, D3DSAMP_MAGFILTER, filter);
			TexEnvs[stage] = env;
		}
	}
	Textures[stage] = texture;
}

// 0x00512960
void mcCarReflection::BeginShader(gfxMaterial *material, gfxTexture *texture0, gfxTexture *texture1)
{
	SetTexture(0, texture0);
	if (texture1) {
		if (Textures[1] == texture1)
			return;
		if (!Textures[1]) {
			if (HasHeadlightShaders && UseHeadlightShaders) {
				gfxSetPixelShader(ProjectedMaskWindowsShader);
			} else {
				gfxSetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
				gfxSetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
				gfxSetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
				gfxSetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
				gfxSetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
				gfxSetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
				gfxSetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
				gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_BLENDCURRENTALPHA);
				gfxSetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_CURRENT);
				gfxSetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_TEXTURE);
				gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_ADDSMOOTH);
				gfxSetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
				gfxSetTextureStageState(1, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
				gfxSetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
				gfxSetTextureStageState(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
				gfxSetTextureStageState(2, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
			}
		}
		SetTexture(1, texture1);
	} else {
		if (HasHeadlightShaders && UseHeadlightShaders) {
			gfxSetPixelShader(ProjectedMaskShader);
		} else {
			gfxSetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
			gfxSetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
			gfxSetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
			gfxSetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
			gfxSetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
			gfxSetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
			gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
			gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		}
		SetTexture(1, 0);
	}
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
		Textures[1] = 0;
		Textures[0] = 0;
		TexEnvs[1] = 0;
		TexEnvs[0] = 0;
		gfxRenderState::SetTexture(0, 0);
		gfxSetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
		gfxRenderState::SetTexture(1, 0);
		gfxSetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
		gfxRenderState::SetTexMatrix(1, M44_IDENTITY);
		gfxSetSamplerState(1, D3DSAMP_MIPMAPLODBIAS, 0);
		gfxBeginShader = BeginShader;
		if (HasHeadlightShaders && UseHeadlightShaders)
			gfxSetPixelShader(ProjectedMaskShader);
		break;
	case MODE_CAR:
		if (HasHeadlightShaders && UseHeadlightShaders) {
			gfxCubeMap::SetVertexShader(FresnelHeadlightsShader);
			gfxCubeMap::SetPixelShader(ProjectedMaskCarShader);
			Matrix44 headlight;
			headlight = HeadlightTexMatrix;
			headlight.Transpose();
			Matrix44 view;
			view = ViewTexMatrix;
			view.Transpose();
			lpD3DDevice->SetVertexShaderConstantF(23, &headlight.a.x, 4);
			lpD3DDevice->SetVertexShaderConstantF(27, &view.a.x, 4);
			gfxRenderState::SetTexture(2, HeadlightMask);
			gfxRenderState::SetTexMatrix(2, HeadlightTexMatrix);
			gfxSetTextureStageState(2, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
			gfxSetTextureStageState(2, D3DTSS_TEXCOORDINDEX, 2);
			gfxRenderState::SetTexture(3, CarTextures[0]);
			gfxRenderState::SetTexMatrix(3, ViewTexMatrix);
			gfxSetTextureStageState(3, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
			gfxSetTextureStageState(3, D3DTSS_TEXCOORDINDEX, 3);
		}
		return;
	case MODE_DETAIL:
		SetDetailMap();
		if (HasHeadlightShaders && UseHeadlightShaders)
			gfxSetPixelShader(ProjectedMaskDetailMapShader);
		break;
	}
	if (HasHeadlightShaders && UseHeadlightShaders) {
		gfxRenderState::SetTexture(2, HeadlightMask);
		gfxRenderState::SetTexMatrix(2, HeadlightTexMatrix);
		gfxSetTextureStageState(2, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT3);
		gfxSetTextureStageState(2, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEPOSITION);
		gfxRenderState::SetTexture(3, CarTextures[0]);
		gfxRenderState::SetTexMatrix(3, ViewTexMatrix);
		gfxSetTextureStageState(3, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_PROJECTED | D3DTTFF_COUNT3);
		gfxSetTextureStageState(3, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEPOSITION);
	}
}
