// The code is between envmap.cpp and pvs.cpp. See light.h for the names.
#include "mclevel/light.h"

#include <math.h>
#include "data/random.h"
#include "gfx/light.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "mclevel/glows.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"
#include "vector/sumorder.h"


static gfxTexture *StarTexture;                          // 0x006C2724
static gfxTexture *ConeTexture;                          // 0x006C2728
static gfxTexture *GlowTexture;                          // 0x006C272C
static gfxTexture *LightTexture;                         // 0x006C2730

// 0x00522BC0
void mcLight::InitTextures()
{
	if (!StarTexture)
		StarTexture = gfxGetTexture("fx_glowstar", 1, 0);
	if (!GlowTexture)
		GlowTexture = gfxGetTexture("fx_glowstar", 1, 0);
	if (!ConeTexture)
		ConeTexture = gfxGetTexture("fx_glowcone", 1, 0);
	if (!LightTexture)
		LightTexture = gfxGetTexture("fxltglow", 1, 0);
}

// 0x00522C40
void mcLight::FreeTextures()
{
	gfxReleaseTexture(LightTexture);
	LightTexture = 0;
	gfxReleaseTexture(ConeTexture);
	ConeTexture = 0;
	gfxReleaseTexture(GlowTexture);
	GlowTexture = 0;
	gfxReleaseTexture(StarTexture);
	StarTexture = 0;
}

// 0x00522C90
void mcLight::SetMatrix(const Matrix34 &matrix)
{
	Position.Dot(Type->Position, matrix);
	Transform3x3InOrder<132, 231, 231>(Direction, Type->Direction, matrix);
}


static inline float InvSqrt(float x) { return x != 0.0f ? 1.0f / sqrtf(x) : 0.0f; }

// 0x00522D40
void mcLight::Apply(int index, const Vector3 &position, float brightness)
{
	gfxLight light;
	light.Type = gfxLight::Directional;
	light.Direction.Subtract(position, Position);
	float distance2 = Dot231(light.Direction, light.Direction);
	light.Direction.Scale(InvSqrt(distance2));
	mcLightType *type = Type;
	float intensity = type->Intensity / distance2;
	float cosine = light.Direction.Dot(Direction);
	float angle = Mul(Acos(cosine), 57.295776f);
	float amount = 0.0f;
	if (angle < 45.0f) {
		float side = (1.0f - angle * (1.0f / 45.0f)) * 2.0f;
		side = Min(side, 1.0f);
		amount = Mul(pow(cosine, type->SpotDropoff), side) * intensity;
	}
	light.Diffuse.Scale(type->Color, amount);
	light.Diffuse.Scale(brightness);
	if (light.Diffuse.x > 1.0f)
		light.Diffuse.x = 1.0f;
	if (light.Diffuse.y > 1.0f)
		light.Diffuse.y = 1.0f;
	if (light.Diffuse.z > 1.0f)
		light.Diffuse.z = 1.0f;
	if (Flickers && !On)
		light.Diffuse.Zero();
	gfxRenderState::SetLight(index, &light);
	gfxRenderState::LightEnable(index, true);
}


// 0x00522F50
void mcLight::Draw(float brightness, bool isNear)
{
	Vector4 glowColor = Type->GlowColor;
	Vector4 flareColor = Type->FlareColor;
	Vector4 litGlowColor, litFlareColor;
	litGlowColor.Scale(glowColor, brightness);
	litFlareColor.Scale(flareColor, brightness);
	Type->GlowColor = litGlowColor;
	Type->FlareColor = litFlareColor;
	Matrix34 matrix;
	matrix.Identity();
	matrix.d = Position;
	GLOWS->AddCityLight(matrix, Type, isNear);
	Type->GlowColor = glowColor;
	Type->FlareColor = flareColor;
}

// 0x00523110
void mcLight::DrawReflection(float roadY, float brightness)
{
	Matrix34 car;
	car.Identity();
	Matrix34 light;
	light.Identity();
	light.d = Position;
	Vector4 color = Type->ReflectionColor;
	color.w *= brightness;
	GLOWS->AddRoadLights(0, car, 1, &light, 1.0f, 10.0f, roadY, color, false);
}

// 0x00523230
void mcLight::TurnOffAll()
{
	gfxLight light;
	light.Direction.Set(0.0f, 1.0f, 0.0f);
	light.Diffuse.Zero();
	light.Ambient.Zero();
	for (int i = 0; i < 4; i++) {
		gfxRenderState::SetLight(i, &light);
		gfxRenderState::LightEnable(i, true);
	}
}

// 0x005232C0
mcLight::mcLight(const Matrix34 &matrix, mcLightType *type, mcLight *next, short cell)
{
	Next = next;
	Type = type;
	Cell = cell;
	// The memory manager fills new memory, so what nobody sets was true in the original.
	On = true;
	SetMatrix(matrix);
	Flickers = LocalRandom.irand() % 50 == 0;
}

// LINK merged what follows with functions of other files.
// 0x005C3560
mcLight::~mcLight()
{
}
