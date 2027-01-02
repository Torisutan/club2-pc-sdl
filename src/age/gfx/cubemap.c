// The file name and all names are ours.
#include "gfx/cubemap.h"
#include "gfx/glpipe.h"
#include "gfx/image.h"
#include "gfx/material.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "core/output.h"
#include <string.h>


static gfxTexture *LastTexture;
static gfxVertexProgram VertexProgram = gfxVertexFresnel;
static float LastPower;
bool Reflecting;
gfxTexture *WhiteTexture;
static gfxPixelProgram PixelProgram = gfxPixelFresnel;
static float ConstantY = 1.25f;
static float ConstantZ = 1.0f;
static float ConstantW = 0.2f;
static Vector4 Constant(1.0f, 1.25f, 1.0f, 0.2f);

// 0x005E95D0
gfxCubeMap::gfxCubeMap()
{
	Texture = 0;
	for (int i = 0; i < SideCount; i++)
		Depths[i] = 0;
	Viewport = 0;
	SavedViewport = 0;
}

// 0x005E9600
void gfxCubeMap::Begin()
{
	SavedViewport = gfxPipeline::m_Viewport;
	memcpy(&SavedCamera, &gfxRenderState::GetCamera(), sizeof(SavedCamera));
}

// 0x005E9670
void gfxCubeMap::End()
{
	gfxRestoreTarget();
	gfxRenderState::SetWindow(SavedViewport->CurrentWindow);
	gfxPipeline::SetViewport(SavedViewport);
	gfxRenderState::SetCamera(SavedCamera);
	SavedViewport = 0;
}


// 0x005E9730
static void MakeSideMatrix(int side, Matrix44 &m)
{
	Vector3 direction(1.0f, 0.0f, 0.0f);
	Vector3 up(0.0f, 1.0f, 0.0f);
	switch (side) {
	case 0:
		direction.Set(1.0f, 0.0f, 0.0f);
		up.Set(0.0f, 1.0f, 0.0f);
		break;
	case 1:
		direction.Set(-1.0f, 0.0f, 0.0f);
		up.Set(0.0f, 1.0f, 0.0f);
		break;
	case 2:
		direction.Set(0.0f, 1.0f, 0.0f);
		up.Set(0.0f, 0.0f, -1.0f);
		break;
	case 3:
		direction.Set(0.0f, -1.0f, 0.0f);
		up.Set(0.0f, 0.0f, 1.0f);
		break;
	case 4:
		direction.Set(0.0f, 0.0f, 1.0f);
		up.Set(0.0f, 1.0f, 0.0f);
		break;
	case 5:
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
	gfxSetTarget(GL_TEXTURE_CUBE_MAP_POSITIVE_X + side, Texture, Depths[side]);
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
	gfxBindTexture(stage, GL_TEXTURE_CUBE_MAP, Texture);
}

// 0x005E9A30, 0x005E9A50
void gfxCubeMap::SetPrograms(gfxVertexProgram vertex, gfxPixelProgram pixel)
{
	VertexProgram = vertex;
	PixelProgram = pixel;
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
	gfxRenderState::SetVertexProgram(gfxVertexModel);
	gfxRenderState::SetPixelProgram(gfxPixelTexture);
	gfxRenderState::SetTexTransform(1, 0, false, gfxTexCoord1);
	gfxRenderState::SetTexture(1, 0);
	gfxDisableNextStage = true;
}

// 0x005E9BD0
static void BindModel()
{
	LastTexture = (gfxTexture *)-1;
	gfxRenderState::Update();
}

// 0x005E9CD0
static void BeginShader(gfxMaterial *material, gfxTexture *texture0, gfxTexture *)
{
	float power = 1.0f;
	if (material)
		power = material->Power;
	if (power != LastPower) {
		LastPower = power;
		Constant.y = ConstantY;
		Constant.w = ConstantW * power;
		Constant.z = ConstantZ * power;
		gfxRenderState::SetFresnel(Constant);
	}
	if (!texture0)
		texture0 = WhiteTexture;
	if (texture0 != LastTexture) {
		LastTexture = texture0;
		gfxRenderState::SetTexture(0, texture0);
	}
}

// 0x005E9DB0
gfxCubeMap::~gfxCubeMap()
{
	if (Viewport)
		Viewport->Release();
	if (SavedViewport)
		SavedViewport->Release();
	if (WhiteTexture && WhiteTexture->Release() == 0)
		WhiteTexture = 0;
	gfxDeleteTexture(Texture);
	for (int i = 0; i < SideCount; i++)
		gfxDeleteTexture(Depths[i]);
}

// 0x005E9E80
void gfxCubeMap::Init(int size, float nearClip, float farClip)
{
	if (Texture) {
		Warningf("CubeMap already initialized, returning");
		return;
	}
	glGenTextures(1, &Texture);
	gfxBindTexture(0, GL_TEXTURE_CUBE_MAP, Texture);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, 0);
	for (int i = 0; i < SideCount; i++)
		glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB8, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, 0);
	glGenTextures(SideCount, Depths);
	for (int i = 0; i < SideCount; i++) {
		gfxBindTexture(0, GL_TEXTURE_2D, Depths[i]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH24_STENCIL8, size, size, 0, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, 0);
	}
	Viewport = gfxPipeline::CreateViewport();
	Viewport->SetWindow(0, 0, size, size, 0.0f, 1.0f);
	Viewport->Perspective(90.0f, 1.0f, nearClip, farClip);
	SetPrograms(gfxVertexFresnel, gfxPixelFresnel);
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
bool gfxCubeMap::BeginReflection()
{
	if (Reflecting)
		return true;
	Reflecting = true;
	gfxModelBindHook = BindModel;
	gfxBeginShader = BeginShader;
	gfxRenderState::SetVertexProgram(VertexProgram);
	gfxRenderState::SetPixelProgram(PixelProgram);
	LastPower = -1.0f;
	gfxDisableNextStage = false;
	return false;
}
