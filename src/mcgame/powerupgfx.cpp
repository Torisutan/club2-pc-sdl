// Draws the powerups on the streets. The file name is in the exe, the names are ours.
#include "mcgame/powerupgfx.h"

#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/draw.h"
#include "gfx/material.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "mceffects/mceffects.h"
#include "mcgame/pickupmgr.h"
#include "mcgame/powerup.h"


enum { NumCirclePoints = 32 };

// 0x00662E88
const char *PowerUpNames[] = {
	"Nitro", "Ice", "ReverseSteer", "SwapPosition", "StealthMode", "Disrupter", "Shield", "Quad", "Bouncy", "Go", "Stop", "Teleport", "Decoy",
	"Guns", "Missile", "(dontuse)", "InvalidPowerup"
};

// 0x00662ED0
static const char *PowerUpTextureNames[] = {
	"Nitro", "Ice", "left", "Swap", "StealthMode", "Disrupter", "Shield", "Quad", "Bouncy", "Go", "Stop", "impulse", "Decoy", "machineGun",
	"Missle", "(dontuse)", "InvalidPowerup"
};

static gfxTexture *PowerUpTextures[mcPowerUpMgr::NumPowerUps]; // 0x006C2950
static gfxTexture *PowerUpScreenTextures[mcPowerUpMgr::NumPowerUps];	// 0x006C298C
mcPowerUpGfx *PowerUpGfx[mcPowerUpMgr::NumPowerUps];     // 0x006C29C8
static bool Loaded;                                      // 0x006C2A04
static gfxTexture *PowerUpBubbleTexture;                 // 0x006C2A08
static gfxTexture *PowerUpGlowTexture;                   // 0x006C2A0C
static gfxModel *PowerUpModel;                           // 0x006C2A10
static Vector3 Circle[NumCirclePoints];                  // 0x006C2A18

// 0x005288E0
mcPowerUpGfx::mcPowerUpGfx()
{
	m_sphereScale = 1.0f;
	m_glowScale = 1.0f;
	m_iconScale = 1.0f;
	m_powerupScale = 0.75f;
	m_groundGlowScale = 1.0f;
	m_powerupWidth = 1.0f;
	m_rotRate = 1.0f;
	m_sphereHeight = 2.0f;
	m_glowHeight = 2.0f;
	m_iconHeight = 2.0f;
	m_powerupHeight = 2.0f;
	m_glowColor.Set(1.0f);
	m_sphereColor.Set(1.0f);
	m_iconColor.Set(1.0f);
	m_powerupColor.Set(1.0f);
	m_groundGlowColor1.Set(0.0f, 1.0f, 1.0f, 0.24f);
	m_groundGlowColor2.Set(0.0f, 1.0f, 1.0f, 0.0f);
}

// 0x00528990
mcPowerUpGfx::~mcPowerUpGfx()
{
}

// 0x005289A0
void mcPowerUpGfx::FileIO(datParser &parser)
{
	parser.AddValue("m_sphereScale", &m_sphereScale);
	parser.AddValue("m_glowScale", &m_glowScale);
	parser.AddValue("m_iconScale", &m_iconScale);
	parser.AddValue("m_powerupScale", &m_powerupScale);
	parser.AddValue("m_groundGlowScale", &m_groundGlowScale);
	parser.AddValue("m_powerupWidth", &m_powerupWidth);
	parser.AddValue("m_rotRate", &m_rotRate);
	parser.AddValue("m_sphereHeight", &m_sphereHeight);
	parser.AddValue("m_glowHeight", &m_glowHeight);
	parser.AddValue("m_iconHeight", &m_iconHeight);
	parser.AddValue("m_powerupHeight", &m_powerupHeight);
	parser.AddValue("m_glowColor", &m_glowColor);
	parser.AddValue("m_sphereColor", &m_sphereColor);
	parser.AddValue("m_iconColor", &m_iconColor);
	parser.AddValue("m_powerupColor", &m_powerupColor);
	parser.AddValue("m_groundGlowColor1", &m_groundGlowColor1);
	parser.AddValue("m_groundGlowColor2", &m_groundGlowColor2);
}

// 0x00528B30
void LoadPickups()
{
	char name[64];
	PowerUpBubbleTexture = gfxGetTexture("hud_pu_bubble", true, false);
	PowerUpGlowTexture = gfxGetTexture("hud_pu_bkgrnd_glow", true, false);
	PowerUpModel = gfxGetModel("hud_powerup", 0, 0x112);
	for (int i = 0; i < mcPowerUpMgr::NumPowerUps; i++) {
#line 129 "powerupgfx.cpp"
		PowerUpGfx[i] = NEW mcPowerUpGfx;
		formatf(name, sizeof(name), "powerup_%s", PowerUpNames[i]);
		PowerUpGfx[i]->SetName(name);
		PowerUpGfx[i]->Load();
		formatf(name, sizeof(name), "hud_pu_%s", PowerUpTextureNames[i]);
		PowerUpTextures[i] = gfxGetTexture(name, true, false);
		PowerUpScreenTextures[i] = gfxGetTexture(name, true, false);
	}
	for (int j = 0; j < NumCirclePoints; j++) {
		float part = j * (1.0f / (NumCirclePoints - 1));
		Circle[j].Set(1.0f, 0.0f, 0.0f);
		Circle[j].RotateY(part * (2.0f * PI));
	}
	Loaded = true;
}

// 0x00528C80
void FreePickups()
{
	for (int i = 0; i < mcPowerUpMgr::NumPowerUps; i++) {
		if (PowerUpTextures[i])
			gfxReleaseTexture(PowerUpTextures[i]);
		if (PowerUpScreenTextures[i])
			gfxReleaseTexture(PowerUpScreenTextures[i]);
		if (PowerUpGfx[i])
			delete PowerUpGfx[i];
	}
	gfxReleaseTexture(PowerUpBubbleTexture);
	gfxReleaseTexture(PowerUpGlowTexture);
	gfxReleaseModel(PowerUpModel);
	Loaded = false;
}

// 0x00528CF0
void DrawPowerUpIcon(Matrix34 matrix, int powerup, float offset, float scale)
{
	Matrix34 facing = matrix;
	mcPowerUpGfx *gfx = PowerUpGfx[powerup];
	float height = gfx->m_iconHeight;
	facing.d.y = height + facing.d.y + offset;
	Vector3 camera = (const Vector3 &)gfxRenderState::GetCamera().d;
	facing.LookAt(camera);
	gfxRenderState::SetWorld(facing);

	Matrix34 world = facing;
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	{
		gfxMaterial material;
		Vector4 color = gfx->m_iconColor;
		material.Diffuse = color;
		gfxRenderState::SetColor(PackColor(color.x, color.y, color.z));
		gfxRenderState::SetZWriteEnable(true);
		float iconScale = gfx->m_iconScale;
		world.Scale(iconScale * scale);

		// The model lies on its side.
		Vector3 side = world.a;
		world.a = world.c;
		world.c = side;
		gfxRenderState::SetWorld(world);
		PowerUpModel->Draw(PowerUpModel->Shaders, 1);
		world.c = world.a;
		world.a = side;
		gfxRenderState::SetWorld(world);
	}

	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetColor(0xffffffff);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	world = facing;
	float powerupScale = gfx->m_powerupScale;
	world.Scale(powerupScale * scale);
	float width = gfx->m_powerupWidth;
	world.d += -facing.c * width;
	gfxRenderState::SetWorld(world);
	gfxRenderState::SetTexture(PowerUpTextures[powerup]);
	vglBegin(gfxTriangleStrip, 4);
	Vector4 color = gfx->m_powerupColor;
	vglColor(color);
	vglTexCoord2f(1.0f, 0.0f);
	vgl_VERTEX_VCT1(-1.0f, -1.0f, 0.0f);
	vglTexCoord2f(1.0f, 1.0f);
	vgl_VERTEX_VCT1(-1.0f, 1.0f, 0.0f);
	vglTexCoord2f(0.0f, 0.0f);
	vgl_VERTEX_VCT1(1.0f, -1.0f, 0.0f);
	vglTexCoord2f(0.0f, 1.0f);
	vgl_VERTEX_VCT1(1.0f, 1.0f, 0.0f);
	vglEnd();
}

// 0x00529230
void DrawPowerUpSphere(Matrix34 matrix, int powerup, float offset, float scale)
{
	mcPowerUpGfx *gfx = PowerUpGfx[powerup];
	const Matrix44 &camera = gfxRenderState::GetCamera();
	Vector3 right = (const Vector3 &)camera.a * gfx->m_sphereScale * scale;
	Vector3 up = (const Vector3 &)camera.b * gfx->m_sphereScale * scale;
	float height = gfx->m_sphereHeight;
	matrix.d.y = height + matrix.d.y + offset;
	gfxRenderState::SetWorld(matrix);
	gfxRenderState::SetTexture(PowerUpBubbleTexture);
	vglBegin(gfxTriangleStrip, 4);
	Vector4 color = gfx->m_sphereColor;
	vglColor(color);
	vglTexCoord2f(0.0f, 0.0f);
	vgl_VERTEX_VCT1(-right - up);
	vglTexCoord2f(0.0f, 1.0f);
	vgl_VERTEX_VCT1(-right + up);
	vglTexCoord2f(1.0f, 0.0f);
	vgl_VERTEX_VCT1(right - up);
	vglTexCoord2f(1.0f, 1.0f);
	vgl_VERTEX_VCT1(right + up);
	vglEnd();
}

// 0x005294F0
void DrawPowerUpGlow(Matrix34 matrix, int powerup, float offset, float scale)
{
	gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
	mcPowerUpGfx *gfx = PowerUpGfx[powerup];
	const Matrix44 &camera = gfxRenderState::GetCamera();
	Vector3 right = (const Vector3 &)camera.a * gfx->m_glowScale * scale;
	Vector3 up = (const Vector3 &)camera.b * gfx->m_glowScale * scale;
	float height = gfx->m_glowHeight;
	matrix.d.y = height + matrix.d.y + offset;
	gfxRenderState::SetWorld(matrix);
	gfxRenderState::SetTexture(PowerUpGlowTexture);
	vglBegin(gfxTriangleStrip, 4);
	Vector4 color = gfx->m_glowColor;
	vglColor(color);
	vglTexCoord2f(0.0f, 0.0f);
	vgl_VERTEX_VCT1(-right - up);
	vglTexCoord2f(0.0f, 1.0f);
	vgl_VERTEX_VCT1(-right + up);
	vglTexCoord2f(1.0f, 0.0f);
	vgl_VERTEX_VCT1(right - up);
	vglTexCoord2f(1.0f, 1.0f);
	vgl_VERTEX_VCT1(right + up);
	vglEnd();
}

// 0x005297B0
void DrawPowerUpGroundGlow(Matrix34 matrix, int powerup, float offset, float scale)
{
	mcPowerUpGfx *gfx = PowerUpGfx[powerup];
	gfxRenderState::SetWorld(matrix);
	gfxRenderState::SetTexture(0);
	vglBegin(gfxTriangleFan, NumCirclePoints + 1);
	Vector4 color = gfx->m_groundGlowColor1;
	vglColor(color);
	vgl_VERTEX_VCT1(0.0f, 0.1f, 0.0f);
	color.Set(gfx->m_groundGlowColor2);
	vglColor(color);
	for (int i = 0; i < NumCirclePoints; i++)
		vgl_VERTEX_VCT1(Circle[i].x * gfx->m_groundGlowScale, Circle[i].y + 0.1f, Circle[i].z * gfx->m_groundGlowScale);
	vglEnd();
}

// 0x00529AE0
void FUN_00529ae0(int x, int y, int size, int powerup, const Vector4 &color)
{
	int width = PowerUpScreenTextures[powerup]->Width;
	int height = PowerUpScreenTextures[powerup]->Height;
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetColorWrite(true, true);
	gfxRenderState::SetTexture(PowerUpScreenTextures[powerup]);
	gfxDrawRect(x, y, x + size, y + size, 0, height, width, 0, PackColor(color), 0, 0, 0);
}

// 0x00529B90
void DrawPowerUp(Matrix34 matrix, int powerup, float offset, float scale, bool groundGlow)
{
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
	DrawPowerUpGlow(matrix, powerup, offset, scale);
	DrawPowerUpIcon(matrix, powerup, offset, scale);
	DrawPowerUpSphere(matrix, powerup, offset, scale);
	if (groundGlow)
		DrawPowerUpGroundGlow(matrix, powerup, offset, scale);
}
