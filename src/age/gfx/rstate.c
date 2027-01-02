// The file name follows rstate.obj in the Midtown Madness 2 linker map, like the names of gfxLight::Reset, Default, SetBlendSet,
// LightEnable, SetLight, DisableAllLights, SetTexTransform, SetTexMatrix, SetCamera, Regenerate and the matrices. The others are ours.
#include "gfx/rstate.h"
#include "gfx/glpipe.h"
#include "gfx/light.h"
#include "gfx/material.h"
#include "gfx/mipchain.h"
#include "gfx/pipeline.h"
#include "gfx/texture.h"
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
float gfxRenderState::FogStart;
gfxTexture *gfxRenderState::Texture;
gfxBlendSet gfxRenderState::BlendSet;
const gfxMaterial *gfxRenderState::Material;
bool gfxRenderState::ZWriteEnable;
int gfxRenderState::Unknown00858408;
unsigned int gfxRenderState::FogColor;
unsigned int gfxRenderState::Ambient;
bool gfxRenderState::m_Touched;
unsigned int gfxRenderState::EnabledLights;
gfxCullMode gfxRenderState::Cull;
unsigned char gfxRenderState::BlendAlphaRef;
gfxCompare gfxRenderState::AlphaCompare;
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
gfxProgramState gfxRenderState::State;
bool gfxRenderState::StateTouched = true;
bool gfxRenderState::MatricesTouched = true;
Matrix44 gfxRenderState::Projection(M44_IDENTITY);
bool gfxRenderState::ColorWrite = true;
bool gfxRenderState::AlphaWrite = true;
gfxVertexProgram gfxRenderState::VertexProgram;
gfxPixelProgram gfxRenderState::PixelProgram;

// How a texture is read, one sampler for each combination.
enum {
	SamplerClampU = 1,
	SamplerClampV = 2,
	SamplerSmoothMin = 4,
	SamplerSmoothMag = 8,
	SamplerSmoothMip = 16,
	SamplerSharp = 32,
	SamplerCount = 64
};
static GLuint Samplers[SamplerCount];
static int StageSamplers[gfxStageCount];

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

static void Unpack(Vector4 &out, unsigned int color)
{
	out.Set((color >> 16 & 255) * (1.0f / 255.0f), (color >> 8 & 255) * (1.0f / 255.0f), (color & 255) * (1.0f / 255.0f),
		(color >> 24) * (1.0f / 255.0f));
}

// 0x005EDB10
void gfxRenderState::TouchWorld()
{
	m_Touched = true;
	MatricesTouched = true;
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

static const GLenum Blends[] = { 0, GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
	GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA };
static gfxBlend SrcBlend = gfxBlendOne;
static gfxBlend DestBlend = gfxBlendZero;

// 0x005EDC00
void gfxRenderState::SetSrcBlend(gfxBlend blend)
{
	SrcBlend = blend;
	glBlendFunc(Blends[SrcBlend], Blends[DestBlend]);
}

// 0x005EDC40
void gfxRenderState::SetDestBlend(gfxBlend blend)
{
	DestBlend = blend;
	glBlendFunc(Blends[SrcBlend], Blends[DestBlend]);
}

// 0x005EDC80
void gfxRenderState::SetBlendOp(gfxBlendOp op)
{
	glBlendEquation(op == gfxBlendOpReverseSubtract ? GL_FUNC_REVERSE_SUBTRACT : GL_FUNC_ADD);
}

// 0x005EDCC0
void gfxRenderState::FUN_005edcc0(int value)
{
	Unknown00858408 = value;
}

// 0x005EDCD0
void gfxRenderState::SetTexture(int stage, gfxTexture *texture)
{
	if (texture || stage == 0)                           // the programs do not read the other stages when they are off
		gfxBindTexture(stage, GL_TEXTURE_2D, texture ? texture->MipChain->Texture : 0);
	if (State.TexEnabled[stage] != (texture != 0)) {
		State.TexEnabled[stage] = texture != 0;
		StateTouched = true;
	}
	if (texture) {
		unsigned int texEnv = texture->TexEnv;
		SetTexClamp(stage, (texEnv & 1) != 0, (texEnv & 0x10000) != 0);
		SetTexFilter(stage, (texEnv & 0x40000) != 0, (texEnv & 0x40000) != 0, (texEnv & 0x80000) != 0);
	}
}

static void SetSampler(int stage, int sampler)
{
	if (StageSamplers[stage] != sampler) {
		StageSamplers[stage] = sampler;
		glBindSampler(stage, Samplers[sampler]);
	}
}

void gfxRenderState::SetTexClamp(int stage, bool u, bool v)
{
	SetSampler(stage, (StageSamplers[stage] & ~(SamplerClampU | SamplerClampV)) | (u ? SamplerClampU : 0) | (v ? SamplerClampV : 0));
}

void gfxRenderState::SetTexFilter(int stage, bool smoothMin, bool smoothMag, bool smoothMip)
{
	SetSampler(stage, (StageSamplers[stage] & ~(SamplerSmoothMin | SamplerSmoothMag | SamplerSmoothMip)) | (smoothMin ? SamplerSmoothMin : 0) |
		(smoothMag ? SamplerSmoothMag : 0) | (smoothMip ? SamplerSmoothMip : 0));
}

void gfxRenderState::SetTexSharp(int stage, bool sharp)
{
	SetSampler(stage, (StageSamplers[stage] & ~SamplerSharp) | (sharp ? SamplerSharp : 0));
}

void gfxRenderState::CreateSamplers()
{
	glGenSamplers(SamplerCount, Samplers);
	for (int i = 0; i < SamplerCount; i++) {
		glSamplerParameteri(Samplers[i], GL_TEXTURE_WRAP_S, i & SamplerClampU ? GL_CLAMP_TO_EDGE : GL_REPEAT);
		glSamplerParameteri(Samplers[i], GL_TEXTURE_WRAP_T, i & SamplerClampV ? GL_CLAMP_TO_EDGE : GL_REPEAT);
		glSamplerParameteri(Samplers[i], GL_TEXTURE_MIN_FILTER, i & SamplerSmoothMin ?
			i & SamplerSmoothMip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_NEAREST :
			i & SamplerSmoothMip ? GL_NEAREST_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST);
		glSamplerParameteri(Samplers[i], GL_TEXTURE_MAG_FILTER, i & SamplerSmoothMag ? GL_LINEAR : GL_NEAREST);
		glSamplerParameterf(Samplers[i], GL_TEXTURE_LOD_BIAS, i & SamplerSharp ? -2.0f : 0.0f);
	}
	for (int i = 0; i < gfxStageCount; i++) {
		StageSamplers[i] = -1;
		SetSampler(i, SamplerSmoothMin | SamplerSmoothMag | SamplerSmoothMip);
	}
}

// 0x005EDEB0
void gfxRenderState::SetTexTransform(int stage, int size, bool projected, gfxTexSource source)
{
	State.TexMatrixSize[stage] = size;
	State.TexProjected[stage] = projected;
	State.TexSource[stage] = source;
	StateTouched = true;
}

// 0x005EDF30
void gfxRenderState::SetTexMatrix(int stage, const Matrix44 &matrix)
{
	State.TexMatrix[stage].Set(matrix);
	StateTouched = true;
}

// 0x005EDFB0
void gfxRenderState::SetLighting(bool enable)
{
	Lighting = enable;
}

// 0x005EE050
void gfxRenderState::LightEnable(int index, bool enable)
{
	if (enable)
		EnabledLights |= 1 << index;
	else
		EnabledLights &= ~(1 << index);
	State.LightEnabled[index] = enable;
	StateTouched = true;
}

// 0x005EE140
void gfxRenderState::DisableAllLights()
{
	for (int i = 0; i < MaxLights; i++)
		LightEnable(i, false);
}

void gfxRenderState::UpdateAlphaTest()
{
	State.AlphaTest = AlphaBlend ? AlphaCompare - 1 : gfxCompareAlways - 1;
	State.AlphaRef = AlphaRef;
	StateTouched = true;
}

// 0x005EE160
void gfxRenderState::SetAlphaBlend(bool enable)
{
	AlphaBlend = enable;
	if (enable)
		glEnable(GL_BLEND);
	else
		glDisable(GL_BLEND);
	UpdateAlphaTest();
}

// 0x005EE1D0
void gfxRenderState::SetCull(gfxCullMode mode)
{
	Cull = mode;
	// The pictures are stored from top to bottom, so what is clockwise on the screen is counterclockwise for OpenGL.
	if (mode == gfxCullNone)
		glDisable(GL_CULL_FACE);
	else {
		glEnable(GL_CULL_FACE);
		glCullFace(mode == gfxCullClockwise ? GL_FRONT : GL_BACK);
	}
}

// 0x005EE210
void gfxRenderState::SetZCompare(gfxCompare compare)
{
	ZCompare = compare;
	glDepthFunc(GL_NEVER + compare - 1);
}

// 0x005EE250
void gfxRenderState::SetBlendSet(gfxBlendSet set, unsigned char alphaRef)
{
	BlendSet = set;
	BlendAlphaRef = alphaRef;
	switch ((int)set) {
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

// 0x005EE410
void gfxRenderState::SetFog(bool enable)
{
	Fog = enable;
	State.Fog = enable;
	StateTouched = true;
}

// 0x005EE490
void gfxRenderState::SetFogColor(unsigned int color)
{
	FogColor = color;
	Unpack(State.FogColor, color);
	StateTouched = true;
}

// 0x005EE4D0
void gfxRenderState::SetZWriteEnable(bool enable)
{
	ZWriteEnable = enable;
	glDepthMask(enable);
}

// 0x005EE510
void gfxRenderState::SetAlphaCompare(gfxCompare compare)
{
	AlphaCompare = compare;
	UpdateAlphaTest();
}

// 0x005EE550
void gfxRenderState::SetAlphaRef(unsigned char alphaRef)
{
	AlphaRef = alphaRef;
	UpdateAlphaTest();
}

// 0x005EE5D0
void gfxRenderState::SetColorWrite(bool color, bool alpha)
{
	ColorWrite = color;
	AlphaWrite = alpha;
	glColorMask(color, color, color, alpha);
}

void gfxRenderState::RestoreWriteMasks()
{
	glColorMask(ColorWrite, ColorWrite, ColorWrite, AlphaWrite);
	glDepthMask(ZWriteEnable);
}

// 0x005EE620
void gfxRenderState::UpdateFogScale()
{
	float scale = 1.0f / (FogEnd - FogStart);
	State.FogScale[0] = FogEnd * scale;
	State.FogScale[1] = scale;
	StateTouched = true;
}

// 0x005EE660
void gfxRenderState::SetColor(unsigned int color)
{
	if (color == 0xFFFFFFFF)
		color = 0;
	Color = color;
	State.UseConstant[0] = color && (color & 0x00FFFFFF) != 0x00FFFFFF;
	State.UseConstant[1] = color && (color & 0xFF000000) != 0xFF000000;
	Unpack(State.ConstantColor, color);
	StateTouched = true;
}

// 0x005EE790
void gfxRenderState::SetAmbient(unsigned int color)
{
	Ambient = color;
	Unpack(State.Ambient, color);
	StateTouched = true;
}

// 0x005EE840
void gfxRenderState::SetMaterial(const gfxMaterial *material)
{
	Material = material;
	State.MaterialDiffuse = material->Diffuse;
	State.MaterialAmbient = material->Ambient;
	State.MaterialEmissive = material->Emissive;
	StateTouched = true;
}

// 0x005EE870
void gfxRenderState::SetFogStart(float start)
{
	FogStart = start;
	UpdateFogScale();
}

// 0x005EE8B0
void gfxRenderState::SetFogEnd(float end)
{
	FogEnd = end;
	UpdateFogScale();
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
	MatricesTouched = true;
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
	State.LightColor[index] = light->Diffuse;
	float length = light->Direction.Mag();
	State.LightDirection[index].Set(-light->Direction.x, -light->Direction.y, -light->Direction.z, length != 0.0f ? 1.0f / length : 0.0f);
	StateTouched = true;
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
	SetColor(0);
	SetFogStart(1.0f);
	SetFogEnd(200.0f);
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

	SetTexTransform(0, 0, false, gfxTexCoord0);
	SetTexMatrix(0, M44_IDENTITY);
	SetWorld(gfxIdentity);
	m_Touched = true;
	SetTexFilter(0, true, true, true);
	State.TexSource[1] = gfxTexCoord1;
	SetColorWrite(true, true);
	FUN_005edcc0(1);
}

void gfxRenderState::SetFresnel(const Vector4 &fresnel)
{
	State.Fresnel[0] = fresnel.x;
	State.Fresnel[1] = fresnel.y;
	State.Fresnel[2] = fresnel.z;
	State.Fresnel[3] = fresnel.w;
	StateTouched = true;
}

void gfxRenderState::SetWindow(const gfxViewport::Window &window)
{
	glViewport(window.X, window.Y, window.Width, window.Height);
	State.Window[0] = window.X;
	State.Window[1] = window.Y;
	State.Window[2] = window.Width;
	State.Window[3] = window.Height;
	State.DepthRange[0] = Clamp(window.Near, 0.0f, 1.0f);
	State.DepthRange[1] = Clamp(window.Far, 0.0f, 1.0f);
	glDepthRange(State.DepthRange[0], State.DepthRange[1]);
	StateTouched = true;
}

void gfxRenderState::SetProjection(const Matrix44 &projection)
{
	Projection.Set(projection);
	MatricesTouched = true;
}

void gfxRenderState::Flush()
{
	if (MatricesTouched) {
		State.Composite.Dot(Projection, State.Modelview.Dot(sm_View, sm_World));
		State.View.Set(sm_View);

		// The normals need the transpose of the inverse, in case the world matrix scales.
		Vector3 a(sm_World.a.x, sm_World.a.y, sm_World.a.z);
		Vector3 b(sm_World.b.x, sm_World.b.y, sm_World.b.z);
		Vector3 c(sm_World.c.x, sm_World.c.y, sm_World.c.z);
		Vector3 normalA, normalB, normalC;
		normalA.Cross(b, c);
		normalB.Cross(c, a);
		normalC.Cross(a, b);
		float determinant = a.Dot(normalA);
		float scale = determinant != 0.0f ? 1.0f / determinant : 0.0f;
		State.NormalMatrix.a.Set(normalA.x * scale, normalA.y * scale, normalA.z * scale, 0.0f);
		State.NormalMatrix.b.Set(normalB.x * scale, normalB.y * scale, normalB.z * scale, 0.0f);
		State.NormalMatrix.c.Set(normalC.x * scale, normalC.y * scale, normalC.z * scale, 0.0f);
		State.NormalMatrix.d.Set(0.0f, 0.0f, 0.0f, 1.0f);
		MatricesTouched = false;
		StateTouched = true;
	}
	int lighting = !Lighting ? gfxProgramState::NotLit : gfxCurrentVertices.HasColors ? gfxProgramState::LitWithColors : gfxProgramState::Lit;
	if (lighting != State.Lighting) {
		State.Lighting = lighting;
		StateTouched = true;
	}
	if (StateTouched) {
		gfxUploadState(State);
		StateTouched = false;
	}
	gfxUseProgram(VertexProgram == gfxVertexModel && gfxCurrentVertices.OnScreen ? gfxVertexScreen : VertexProgram, PixelProgram);
}
