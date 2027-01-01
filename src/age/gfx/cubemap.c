// The file name and all names are ours.
#include "gfx/cubemap.h"
#include "gfx/dx9pipe.h"
#include "gfx/image.h"
#include "gfx/material.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "gfx/vshaders.h"
#include "core/output.h"
#include <string.h>


static gfxTexture *LastTexture;
static bool UseShaders;
static IDirect3DVertexShader9 *VertexShader;
static float LastPower;
bool Reflecting;
gfxTexture *WhiteTexture;
static IDirect3DPixelShader9 *PixelShader;
static float ConstantY = 1.25f;
static float ConstantZ = 1.0f;
static float ConstantW = 0.2f;
static Vector4 Constant(1.0f, 1.25f, 1.0f, 0.2f);

// 0x005E95D0
gfxCubeMap::gfxCubeMap()
{
	Texture = 0;
	SavedTarget = 0;
	SavedDepth = 0;
	Viewport = 0;
	SavedViewport = 0;
	for (int i = 0; i < SideCount; i++) {
		Sides[i] = 0;
		DepthSurfaces[i] = 0;
	}
}

// 0x005E9600
void gfxCubeMap::Begin()
{
	SavedViewport = gfxPipeline::m_Viewport;
	memcpy(&SavedCamera, &gfxRenderState::GetCamera(), sizeof(SavedCamera));
	for (int i = 0; i < SideCount; i++)
		Texture->GetCubeMapSurface((D3DCUBEMAP_FACES)i, 0, &Sides[i]);
	lpD3DDevice->GetRenderTarget(0, &SavedTarget);
	lpD3DDevice->GetDepthStencilSurface(&SavedDepth);
}

// 0x005E9670
void gfxCubeMap::End()
{
	lpD3DDevice->SetRenderTarget(0, SavedTarget);
	lpD3DDevice->SetDepthStencilSurface(SavedDepth);
	for (int i = 0; i < SideCount; i++) {
		Sides[i]->Release();
		Sides[i] = 0;
	}
	lpD3DDevice->SetViewport((const D3DVIEWPORT9 *)&SavedViewport->CurrentWindow);
	gfxPipeline::SetViewport(SavedViewport);
	gfxRenderState::SetCamera(SavedCamera);
	if (SavedTarget) {
		SavedTarget->Release();
		SavedTarget = 0;
	}
	if (SavedDepth) {
		SavedDepth->Release();
		SavedDepth = 0;
	}
	if (SavedViewport)
		SavedViewport = 0;
}


// 0x005E9730
static void MakeSideMatrix(int side, Matrix44 &m)
{
	Vector3 direction(1.0f, 0.0f, 0.0f);
	Vector3 up(0.0f, 1.0f, 0.0f);
	switch (side) {
	case D3DCUBEMAP_FACE_POSITIVE_X:
		direction.Set(1.0f, 0.0f, 0.0f);
		up.Set(0.0f, 1.0f, 0.0f);
		break;
	case D3DCUBEMAP_FACE_NEGATIVE_X:
		direction.Set(-1.0f, 0.0f, 0.0f);
		up.Set(0.0f, 1.0f, 0.0f);
		break;
	case D3DCUBEMAP_FACE_POSITIVE_Y:
		direction.Set(0.0f, 1.0f, 0.0f);
		up.Set(0.0f, 0.0f, -1.0f);
		break;
	case D3DCUBEMAP_FACE_NEGATIVE_Y:
		direction.Set(0.0f, -1.0f, 0.0f);
		up.Set(0.0f, 0.0f, 1.0f);
		break;
	case D3DCUBEMAP_FACE_POSITIVE_Z:
		direction.Set(0.0f, 0.0f, 1.0f);
		up.Set(0.0f, 1.0f, 0.0f);
		break;
	case D3DCUBEMAP_FACE_NEGATIVE_Z:
		direction.Set(0.0f, 0.0f, -1.0f);
		up.Set(0.0f, 1.0f, 0.0f);
		break;
	}
	Vector3 position(0.0f, 0.0f, 0.0f);
	Vector3 z, x, y;
	z.Negate(direction);
	x.Cross(z, up);
	x.Normalize();
	y.Cross(x, z);
	y.Normalize();
	m.a.Set(x.x, x.y, x.z, -x.Dot(position));
	m.b.Set(y.x, y.y, y.z, -y.Dot(position));
	m.c.Set(z.x, z.y, z.z, -z.Dot(position));
	m.d.Set(0.0f, 0.0f, 0.0f, 1.0f);
}


// 0x005E9990
void gfxCubeMap::BeginSide(Matrix44 camera, int side)
{
	lpD3DDevice->SetRenderTarget(0, Sides[side]);
	lpD3DDevice->SetDepthStencilSurface(DepthSurfaces[side]);
	gfxPipeline::SetViewport(Viewport);
	Matrix44 sideMatrix;
	MakeSideMatrix(side, sideMatrix);
	Matrix44 view;
	view.Dot(camera, sideMatrix);
	gfxRenderState::SetCamera(view);
}

// 0x005E9A10
void gfxCubeMap::SetTexture(int stage)
{
	lpD3DDevice->SetTexture(stage, Texture);
}

// 0x005E9A30
void gfxCubeMap::SetVertexShader(IDirect3DVertexShader9 *shader)
{
	VertexShader = shader ? shader : gfxCubeMapFresnelShader;
}

// 0x005E9A50
void gfxCubeMap::SetPixelShader(IDirect3DPixelShader9 *shader)
{
	PixelShader = shader ? shader : gfxFresnelShader;
}

// 0x005E9A70
void gfxCubeMap::SetConstants(float y, float w, float z)
{
	ConstantY = y;
	ConstantW = w;
	ConstantZ = z;
	LastPower = -1.0f;
}

// 0x005E9AA0
void gfxCubeMap::GetConstants(float &y, float &w, float &z)
{
	y = ConstantY;
	w = ConstantW;
	z = ConstantZ;
}

// 0x005E9AD0
void gfxCubeMap::EndReflection()
{
	Reflecting = false;
	gfxModelBindHook = 0;
	gfxBeginShader = 0;
	lpD3DDevice->SetFVF(D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1);
	gfxSetPixelShader(0);
	gfxSetRenderState(D3DRS_SPECULARENABLE, FALSE);
	gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	gfxSetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
	gfxSetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	lpD3DDevice->SetTexture(1, 0);
	gfxDisableNextStage = true;
}

// 0x005E9BD0
static void BindModel(int fvf)
{
	LastTexture = (gfxTexture *)-1;
	if (UseShaders) {
		lpD3DDevice->SetVertexDeclaration(gfxCubeMapFresnelDeclaration);
		lpD3DDevice->SetVertexShaderConstantF(4, &gfxRenderState::GetCompositeTranspose().a.x, 4);
		Matrix44 modelview;
		modelview = gfxRenderState::GetModelview();
		modelview.Transpose();
		Matrix44 inverse;
		inverse.FastInverse(gfxRenderState::GetModelview());
		lpD3DDevice->SetVertexShaderConstantF(17, &modelview.a.x, 3);
		lpD3DDevice->SetVertexShaderConstantF(20, &inverse.a.x, 3);
	}
	else {
		gfxSetVertexShader(0);
		lpD3DDevice->SetFVF(fvf);
	}
}

// 0x005E9CD0
static void BeginShader(gfxMaterial *material, gfxTexture *texture0, gfxTexture *)
{
	float power = 1.0f;
	if (UseShaders) {
		if (material)
			power = material->Power;
		if (power != LastPower) {
			LastPower = power;
			Constant.y = ConstantY;
			Constant.w = ConstantW * power;
			Constant.z = ConstantZ * power;
			lpD3DDevice->SetVertexShaderConstantF(16, &Constant.x, 1);
		}
		if (!texture0)
			texture0 = WhiteTexture;
	}
	else {
		if (material)
			power = material->Power;
		if (power != LastPower) {
			LastPower = power;
			gfxSetRenderState(D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB((unsigned char)(power * 64.0f), 255, 255, 255));
		}
	}
	if (texture0 != LastTexture) {
		LastTexture = texture0;
		gfxRenderState::SetTexture(0, texture0);
	}
}

// 0x005E9DB0
gfxCubeMap::~gfxCubeMap()
{
	if (SavedTarget)
		SavedTarget->Release();
	if (SavedDepth)
		SavedDepth->Release();
	if (Viewport)
		Viewport->Release();
	if (SavedViewport)
		SavedViewport->Release();
	if (WhiteTexture && WhiteTexture->Release() == 0)
		WhiteTexture = 0;
	for (int i = 0; i < SideCount; i++) {
		if (Sides[i])
			Sides[i]->Release();
		gfxReleaseResource(DepthSurfaces[i]);
	}
	gfxReleaseResource(Texture);
	Texture = 0;
}

// 0x005E9E80
void gfxCubeMap::Init(int size, float nearClip, float farClip)
{
	if (Texture) {
		Warningf("CubeMap already initialized, returning");
		return;
	}
	if (FAILED(gfxCreateCubeTexture(size, 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &Texture)))
		Errorf("Could not create cubemap texture");
	for (int i = 0; i < SideCount; i++) {
		if (FAILED(gfxCreateDepthStencilSurface(size, size, D3DFMT_D24S8, D3DMULTISAMPLE_NONE, &DepthSurfaces[i])))
			Errorf("Could not create depth/stencil surface for face %i", i);
	}
	Viewport = gfxPipeline::CreateViewport();
	Viewport->SetWindow(0, 0, size, size, 0.0f, 1.0f);
	Viewport->Perspective(90.0f, 1.0f, nearClip, farClip);
	VertexShader = gfxCubeMapFresnelShader;
	PixelShader = gfxFresnelShader;
	if (WhiteTexture)
		WhiteTexture->AddRef();
	else {
		gfxImage *image = gfxImage::Create(8, 8, gfxImage::RGBA8888, 0);
		memset(image->ImageData, 0xFF, 8 * 8 * 4);
		WhiteTexture = gfxTexture::Create(image, false);
		image->Release();
	}
}

// 0x005E9FB0
bool gfxCubeMap::BeginReflection(bool useShaders)
{
	if (Reflecting)
		return true;
	Reflecting = true;
	UseShaders = useShaders;
	if (UseShaders && !gfxHasPixelShaders)
		UseShaders = false;
	gfxModelBindHook = BindModel;
	gfxBeginShader = BeginShader;
	if (UseShaders) {
		gfxSetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
		gfxSetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
		gfxSetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
		gfxSetVertexShader(VertexShader);
		gfxSetPixelShader(PixelShader);
		gfxSetRenderState(D3DRS_SPECULARENABLE, TRUE);
	}
	else {
		gfxSetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
		gfxSetTextureStageState(1, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR);
		gfxSetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT3);
		gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_BLENDFACTORALPHA);
		gfxSetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		gfxSetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_CURRENT);
		gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
		gfxSetTextureStageState(1, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
		gfxSetTextureStageState(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
		gfxSetTextureStageState(2, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	}
	LastPower = -1.0f;
	gfxDisableNextStage = false;
	return false;
}
