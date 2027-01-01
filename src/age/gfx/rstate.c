// The file name follows rstate.obj in the Midtown Madness 2 linker map, like the names of gfxLight::Reset, Default, SetBlendSet,
// LightEnable, SetLight, DisableAllLights, SetTexTransform, SetTexMatrix, SetCamera, Regenerate and the matrices. The others are ours.
#include "gfx/rstate.h"
#include "gfx/d3d9.h"
#include "gfx/dx9pipe.h"
#include "gfx/light.h"
#include "gfx/material.h"
#include "gfx/mipchain.h"
#include "gfx/pipeline.h"
#include "gfx/texpal.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "vector/convert.h"
#include "vector/matrix34.h"


bool gfxCallFrameCallbacks = true;
const Matrix44 gfxIdentity(	// 0x00674FD0
	1.0f, 0.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f, 0.0f,
	0.0f, 0.0f, 1.0f, 0.0f,
	0.0f, 0.0f, 0.0f, 1.0f);
bool gfxRenderState::Lighting = true;

float gfxRenderState::FogEnd;
unsigned int gfxRenderState::Color;
unsigned char gfxRenderState::AlphaRef;
float gfxRenderState::Unknown008583E4;
gfxCompare gfxRenderState::ZCompare;
bool gfxRenderState::SmoothShading;
float gfxRenderState::FogStart;
gfxTexture *gfxRenderState::Texture;
gfxBlendSet gfxRenderState::BlendSet;
const gfxMaterial *gfxRenderState::Material;
gfxFogMode gfxRenderState::FogMode;
bool gfxRenderState::ZWriteEnable;
int gfxRenderState::Unknown00858408;
unsigned int gfxRenderState::FogColor;
unsigned int gfxRenderState::Ambient;
bool gfxRenderState::m_Touched;
unsigned int gfxRenderState::EnabledLights;
gfxCullMode gfxRenderState::Cull;
unsigned char gfxRenderState::BlendAlphaRef;
gfxCompare gfxRenderState::AlphaCompare;
bool gfxRenderState::Clipping;
bool gfxRenderState::AlphaBlend;
bool gfxRenderState::Fog;
Matrix44 gfxRenderState::sm_View;
Matrix44 gfxRenderState::sm_Composite;
Matrix44 gfxRenderState::sm_World;
gfxMaterial gfxMaterial::FlatWhite;
Matrix44 gfxRenderState::sm_Camera;
Matrix44 gfxRenderState::sm_FullComposite;
Matrix44 gfxRenderState::sm_CompositeTranspose;
gfxLight gfxLight::Sun;
Matrix44 gfxRenderState::sm_Modelview;

// 0x005EDAA0
void gfxLight::Reset()
{
	Type = Directional;
	Diffuse.Set(1.0f, 1.0f, 1.0f, 1.0f);
	Specular.Set(0.0f, 0.0f, 0.0f, 0.0f);
	Ambient.Set(0.25f, 0.25f, 0.25f, 0.25f);
	Position.Set(0.0f, 0.0f, 0.0f);
	Direction.Set(0.0f, -1.0f, 0.0f);
	Range = 100.0f;
	Falloff = 1.0f;
	Attenuation0 = Attenuation1 = Attenuation2 = 0.0f;
	Theta = Phi = 0.0f;
}

// 0x005EDB10
void gfxRenderState::TouchWorld()
{
	m_Touched = true;
	lpD3DDevice->SetTransform(D3DTS_WORLD, (D3DMATRIX *)&sm_World);
}

// 0x005EDB30
void gfxRenderState::SetWorld(const Matrix44 &world)
{
	sm_World.Set(world);
	TouchWorld();
}

// 0x005EDB50
void gfxRenderState::SetWorld(const Matrix34 &world)
{
	Convert(sm_World, world);
	TouchWorld();
}

// 0x005EDB70
void gfxRenderState::TouchView()
{
	lpD3DDevice->SetTransform(D3DTS_VIEW, (D3DMATRIX *)&sm_View);
}


// 0x005EDB90
void gfxRenderState::Regenerate()
{
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	m_Touched = false;
	const Matrix44 &composite = gfxCallFrameCallbacks ? sm_Composite.Dot(viewport->m_Projection, sm_Modelview.Dot(sm_View, sm_World))
		: sm_Composite.Dot(viewport->m_Projection, sm_Modelview.Dot(sm_View, sm_World));
	sm_FullComposite.Dot(viewport->Screen, composite);
	sm_CompositeTranspose.Set(sm_Composite);
	sm_CompositeTranspose.Transpose();
}

// 0x005EDC00
void gfxRenderState::SetSrcBlend(gfxBlend blend)
{
	gfxSetRenderState(D3DRS_SRCBLEND, blend);
}

// 0x005EDC40
void gfxRenderState::SetDestBlend(gfxBlend blend)
{
	gfxSetRenderState(D3DRS_DESTBLEND, blend);
}

// 0x005EDC80
void gfxRenderState::SetBlendOp(gfxBlendOp op)
{
	gfxSetRenderState(D3DRS_BLENDOP, op);
}

// 0x005EDCC0
void gfxRenderState::FUN_005edcc0(int value)
{
	Unknown00858408 = value;
}

// 0x005EDCD0
void gfxRenderState::SetTexture(int stage, gfxTexture *texture)
{
	if (texture) {
		lpD3DDevice->SetTexture(stage, texture->MipChain->Texture);
		gfxSetTextureStageState(stage, D3DTSS_COLOROP, D3DTOP_MODULATE);
		gfxSetTextureStageState(stage, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
		if (texture->Palette)
			lpD3DDevice->SetCurrentTexturePalette(texture->Palette->Slot);
		unsigned int texEnv = texture->TexEnv;
		gfxSetSamplerState(stage, D3DSAMP_ADDRESSU, (texEnv & 1) << 1 | 1);
		gfxSetSamplerState(stage, D3DSAMP_ADDRESSV, (texEnv & 0x10000) >> 15 | 1);
		gfxSetSamplerState(stage, D3DSAMP_MIPFILTER, texEnv & 0x80000 ? D3DTEXF_LINEAR : D3DTEXF_POINT);
		gfxSetSamplerState(stage, D3DSAMP_MINFILTER, texEnv & 0x40000 ? D3DTEXF_LINEAR : D3DTEXF_POINT);
		gfxSetSamplerState(stage, D3DSAMP_MAGFILTER, texEnv & 0x40000 ? D3DTEXF_LINEAR : D3DTEXF_POINT);
	} else {
		lpD3DDevice->SetTexture(stage, 0);
		gfxSetTextureStageState(stage, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		gfxSetTextureStageState(stage, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
	}
}

// 0x005EDEB0
void gfxRenderState::SetTexTransform(int stage, int size, bool projected, int index, int generate)
{
	int flags = projected ? D3DTTFF_PROJECTED : 0;
	gfxSetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, index | generate);
	gfxSetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, flags | size);
}

// 0x005EDF30
void gfxRenderState::SetTexMatrix(int stage, const Matrix44 &matrix)
{
	lpD3DDevice->SetTransform((D3DTRANSFORMSTATETYPE)(D3DTS_TEXTURE0 + stage), (D3DMATRIX *)&matrix);
}

// 0x005EDF50
void gfxRenderState::SetTexOp(int stage, int op)
{
	gfxSetTextureStageState(stage, D3DTSS_COLOROP, op);
	gfxSetTextureStageState(stage, D3DTSS_ALPHAOP, op);
}

// 0x005EDFB0
void gfxRenderState::SetLighting(bool enable)
{
	Lighting = enable;
	gfxSetRenderState(D3DRS_LIGHTING, enable);
}

// 0x005EE000
void gfxRenderState::SetClipping(bool enable)
{
	Clipping = enable;
	gfxSetRenderState(D3DRS_CLIPPING, enable);
}

// 0x005EE050
void gfxRenderState::LightEnable(int index, bool enable)
{
	if (enable)
		EnabledLights |= 1 << index;
	else
		EnabledLights &= ~(1 << index);
	lpD3DDevice->LightEnable(index, enable);
}

// 0x005EE140
void gfxRenderState::DisableAllLights()
{
	for (int i = 0; i < MaxLights; i++)
		LightEnable(i, false);
}

// 0x005EE160
void gfxRenderState::SetAlphaBlend(bool enable)
{
	AlphaBlend = enable;
	gfxSetRenderState(D3DRS_ALPHABLENDENABLE, enable);
	gfxSetRenderState(D3DRS_ALPHATESTENABLE, enable);
}

// 0x005EE1D0
void gfxRenderState::SetCull(gfxCullMode mode)
{
	Cull = mode;
	gfxSetRenderState(D3DRS_CULLMODE, mode);
}

// 0x005EE210
void gfxRenderState::SetZCompare(gfxCompare compare)
{
	ZCompare = compare;
	gfxSetRenderState(D3DRS_ZFUNC, compare);
}

// 0x005EE250
void gfxRenderState::SetBlendSet(gfxBlendSet set, unsigned char alphaRef)
{
	BlendSet = set;
	BlendAlphaRef = alphaRef;
	switch (set) {
	case 0:
		SetSrcBlend(gfxBlendSrcAlpha);
		SetDestBlend(gfxBlendInvSrcAlpha);
		break;
	case 1:
		SetSrcBlend(gfxBlendInvSrcAlpha);
		SetDestBlend(gfxBlendSrcAlpha);
		break;
	case 2:
		SetSrcBlend(gfxBlendSrcAlpha);
		SetDestBlend(gfxBlendOne);
		break;
	case 3:
		SetSrcBlend(gfxBlendSrcAlpha);
		SetDestBlend(gfxBlendZero);
		break;
	case 4:
		SetSrcBlend(gfxBlendInvSrcAlpha);
		SetDestBlend(gfxBlendZero);
		break;
	case 5:
		SetSrcBlend(gfxBlendZero);
		SetDestBlend(gfxBlendSrcAlpha);
		break;
	case 6:
		SetSrcBlend(gfxBlendZero);
		SetDestBlend(gfxBlendZero);
		break;
	case 7:
		SetSrcBlend(gfxBlendOne);
		SetDestBlend(gfxBlendOne);
		break;
	case 9:
		SetSrcBlend(gfxBlendDestAlpha);
		SetDestBlend(gfxBlendInvDestAlpha);
		break;
	case 10:
		SetSrcBlend(gfxBlendInvDestAlpha);
		SetDestBlend(gfxBlendDestAlpha);
		break;
	case 11:
		SetSrcBlend(gfxBlendDestAlpha);
		SetDestBlend(gfxBlendOne);
		break;
	case 12:
		SetSrcBlend(gfxBlendOne);
		SetDestBlend(gfxBlendSrcAlpha);
		break;
	case 13:
		SetSrcBlend(gfxBlendInvSrcColor);
		SetDestBlend(gfxBlendInvSrcColor);
		break;
	case 14:
	case 17:
	case 18:
		SetSrcBlend(gfxBlendOne);
		SetDestBlend(gfxBlendZero);
		break;
	}
}

// 0x005EE3C0
void gfxRenderState::SetSmoothShading(bool enable)
{
	SmoothShading = enable;
	gfxSetRenderState(D3DRS_SHADEMODE, enable ? D3DSHADE_GOURAUD : D3DSHADE_FLAT);
}

// 0x005EE410
void gfxRenderState::SetFog(bool enable)
{
	Fog = enable;
	gfxSetRenderState(D3DRS_FOGENABLE, enable);
}

// 0x005EE450
void gfxRenderState::SetFogMode(gfxFogMode mode)
{
	FogMode = mode;
	gfxSetRenderState(D3DRS_FOGVERTEXMODE, mode);
}

// 0x005EE490
void gfxRenderState::SetFogColor(unsigned int color)
{
	FogColor = color;
	gfxSetRenderState(D3DRS_FOGCOLOR, color);
}

// 0x005EE4D0
void gfxRenderState::SetZWriteEnable(bool enable)
{
	ZWriteEnable = enable;
	gfxSetRenderState(D3DRS_ZWRITEENABLE, enable);
}

// 0x005EE510
void gfxRenderState::SetAlphaCompare(gfxCompare compare)
{
	AlphaCompare = compare;
	gfxSetRenderState(D3DRS_ALPHAFUNC, compare);
}

// 0x005EE550
void gfxRenderState::SetAlphaRef(unsigned char alphaRef)
{
	AlphaRef = alphaRef;
	gfxSetRenderState(D3DRS_ALPHAREF, alphaRef);
}

// 0x005EE590
void gfxRenderState::SetScissorRect(int x, int y, int width, int height)
{
	RECT rect;
	rect.left = x;
	rect.right = x + width;
	rect.top = y;
	rect.bottom = y + height;
	lpD3DDevice->SetScissorRect(&rect);
}

// 0x005EE5D0
void gfxRenderState::SetColorWrite(bool color, bool alpha)
{
	gfxSetRenderState(D3DRS_COLORWRITEENABLE,
		(color ? D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE : 0) | (alpha ? D3DCOLORWRITEENABLE_ALPHA : 0));
}

// 0x005EE620
void gfxRenderState::UpdateFogRegister()
{
	Vector4 fog;
	float scale = 1.0f / (FogEnd - FogStart);
	fog.x = FogEnd * scale;
	fog.y = scale;
	lpD3DDevice->SetVertexShaderConstantF(gfxRegisterFog, &fog.x, 1);
}

// 0x005EE660
void gfxRenderState::SetColor(unsigned int color)
{
	gfxSetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
	gfxSetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
	if (color && color != 0xFFFFFFFF) {
		gfxSetTextureStageState(0, D3DTSS_COLORARG1, (color & 0x00FFFFFF) == 0x00FFFFFF ? D3DTA_CURRENT : D3DTA_TFACTOR);
		gfxSetTextureStageState(0, D3DTSS_ALPHAARG1, (color & 0xFF000000) == 0xFF000000 ? D3DTA_CURRENT : D3DTA_TFACTOR);
		gfxSetRenderState(D3DRS_TEXTUREFACTOR, color);
		Color = color;
	} else {
		gfxSetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_CURRENT);
		gfxSetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
		Color = 0;
	}
}


// 0x005EE790
void gfxRenderState::SetAmbient(unsigned int color)
{
	Ambient = color;
	Vector4 ambient((unsigned char)(color >> 16) * (1.0f / 255.0f), (unsigned char)(color >> 8) * (1.0f / 255.0f),
		(unsigned char)color * (1.0f / 255.0f), 1.0f);
	gfxSetRenderState(D3DRS_AMBIENT, color);
	lpD3DDevice->SetVertexShaderConstantF(gfxRegisterAmbient, &ambient.x, 1);
}

// 0x005EE840
void gfxRenderState::SetMaterial(const gfxMaterial *material)
{
	Material = material;
	lpD3DDevice->SetMaterial((D3DMATERIAL9 *)material);
	lpD3DDevice->SetVertexShaderConstantF(gfxRegisterMaterial, &material->Diffuse.x, 1);
}

// 0x005EE870
void gfxRenderState::SetFogStart(float start)
{
	FogStart = start;
	gfxSetRenderState(D3DRS_FOGSTART, *(DWORD *)&start);
	UpdateFogRegister();
}

// 0x005EE8B0
void gfxRenderState::SetFogEnd(float end)
{
	FogEnd = end;
	gfxSetRenderState(D3DRS_FOGEND, *(DWORD *)&end);
	UpdateFogRegister();
}

// 0x005EE8F0
void gfxRenderState::FUN_005ee8f0(float value)
{
	Unknown008583E4 = value;
}

// 0x005EE900
void gfxRenderState::SetCamera(const Matrix44 &camera)
{
	sm_Camera.Set(camera);
	sm_View.FastInverse(camera);
	Regenerate();
	TouchView();
}

// 0x005EE930
void gfxRenderState::SetCamera(const Matrix34 &camera)
{
	Matrix44 m;
	SetCamera(Convert(m, camera));
}

// 0x005EE950
void gfxRenderState::SetTexture(gfxTexture *texture)
{
	Texture = texture;
	SetTexture(0, texture);
}

// 0x005EE970
void gfxRenderState::SetLight(int index, const gfxLight *light)
{
	gfxLight copy(*light);
	copy.Ambient.Zero();
	lpD3DDevice->SetLight(index, (D3DLIGHT9 *)&copy);
	lpD3DDevice->SetVertexShaderConstantF(gfxRegisterLightColor + index, &light->Diffuse.x, 1);

	Vector4 direction(-light->Direction.x, -light->Direction.y, -light->Direction.z, 1.0f);
	if (index != 3)
		lpD3DDevice->SetVertexShaderConstantF(gfxRegisterLightDirection + index, &direction.x, 1);
}

// 0x005EEA20
void gfxRenderState::Default()
{
	SetLighting(false);
	SetZCompare(gfxCompareLessEqual);
	SetZWriteEnable(true);
	SetAlphaBlend(true);
	SetBlendSet(gfxBlendNormal, 0x80);
	SetAlphaRef(0);
	SetAlphaCompare(gfxCompareNotEqual);
	SetCull(gfxCullNone);
	SetSmoothShading(true);
	SetColor(0);
	SetFogStart(1.0f);
	SetFogEnd(200.0f);
	SetFogMode(gfxFogLinear);
	SetMaterial(&gfxMaterial::FlatWhite);
	SetAmbient(0xFF3F3F3F);

	gfxLight::Sun.Direction.y = -0.7071f;
	gfxLight::Sun.Direction.z = gfxLight::Sun.Direction.x = 0.7071f * 0.7071f;
	gfxLight none;
	none.Ambient.Zero();
	none.Diffuse.Zero();
	SetLight(0, &gfxLight::Sun);
	SetLight(1, &none);
	SetLight(2, &none);
	LightEnable(0, true);
	LightEnable(1, true);
	LightEnable(2, true);

	SetTexTransform(0, 0, false, 0, 0);
	SetTexMatrix(0, M44_IDENTITY);
	SetWorld(gfxIdentity);
	m_Touched = true;
	gfxSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
	gfxSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
	gfxSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
	gfxSetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
	gfxSetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
	SetColorWrite(true, true);
	FUN_005edcc0(1);
}
