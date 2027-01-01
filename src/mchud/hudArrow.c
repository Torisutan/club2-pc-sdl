// The file name is ours.
#include "mchud/hudArrow.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/color.h"
#include "gfx/light.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcgame/mcdata.h"
#include "mcgame/racemgr.h"
#include "mchud/hud.h"
#include "vector/matrix34.h"


// 0x004A23A0
hudArrow::hudArrow()
	: Visible(false), Player(0), Model(0), OffsetScalingX(1.0f), OffsetScalingY(1.0f), Scale(1.0f), Viewport(0), Glow(0), AmbientLight(0.5f, 0.5f, 0.5f),
	Light1Diffuse(1.0f, 1.0f, 1.0f, 1.0f), Light1Dir(1.0f, 1.0f, 1.0f), GlowZoom(1.0f), GlowColor(1.0f, 1.0f, 1.0f, 1.0f), GlowPos(0.0f, 0.0f)
{
}

// 0x004A2410
const char *hudArrow::GetClassName()
{
	return "hudArrow";
}

// 0x004A2420
void hudArrow::Init(int player)
{
	char file[100];
	formatf(file, sizeof(file), "arrow_%d_player_%d", CurrentRace.NumViews, CurrentRace.Players[player].View);
	SetName(file);
	Player = player;
	Model = gfxGetModel("hud_arrow_04x_h", 0, 0x112);
	if (!Model)
		Warningf("Could not open hud waypoint arrow model: %s", "hud_arrow_04x_h");
	Viewport = gfxPipeline::CreateViewport();
	Viewport->Perspective(40.0f, 0.0f, 0.5f, 10.0f);
	Glow = gfxGetTexture("hud_glow", 0, false);
	Load();
}

// LINK merged this with the same function of the classes of the HUD.
// 0x004A24E0
const char *hudArrow::GetDirName()
{
	return hudHud::GetTuneDirName();
}

// 0x004A24F0
void hudArrow::FileIO(datParser &parser)
{
	parFileIO::FileIO(parser);
	parser.AddValue("Offset Scaling X", &OffsetScalingX);
	parser.AddValue("Offset Scaling Y", &OffsetScalingY);
	parser.AddValue("Scale", &Scale);
	parser.AddValue("AmbientLight", &AmbientLight);
	parser.AddValue("Light1Diffuse", &Light1Diffuse);
	parser.AddValue("Light1Dir", &Light1Dir);
	parser.AddValue("GlowZoom", &GlowZoom);
	parser.AddValue("GlowPos", &GlowPos);
	parser.AddValue("GlowColor", &GlowColor);
}

// 0x004A25D0
hudArrow::~hudArrow()
{
	if (Viewport)
		Viewport->Release();
	if (Model)
		gfxReleaseModel(Model);
	gfxReleaseTexture(Glow);
}

// 0x004A2620
void hudArrow::Draw()
{
	if (!Visible || !Model)
		return;
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	Vector3 target;
	if (!RACEMGR->Race->GetArrowTarget(Player, target))
		return;
	bool lighting = gfxRenderState::GetLighting();
	bool light1 = gfxRenderState::IsLightEnabled(1);
	Matrix44 camera;
	camera = gfxRenderState::GetCamera();

	gfxPipeline::SetViewport(Viewport);
	Viewport->SetWindow(viewport->CurrentWindow.X, viewport->CurrentWindow.Y, viewport->CurrentWindow.Width, viewport->CurrentWindow.Height,
		viewport->CurrentWindow.Near, viewport->CurrentWindow.Far);
	gfxRenderState::SetColorWrite(false, true);
	gfxPipeline::Clear(2, 0xFF000000, 1.0f, 0);
	gfxRenderState::SetColorWrite(true, true);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetZTestEnable(false);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetCamera(M44_IDENTITY);
	if (Glow) {
		vglBindTexture(Glow);
		vglBegin(gfxTriangleStrip, 4);
		vglColor(GlowColor);
		vglTexCoord2f(1.0f, 1.0f);
		vgl_VERTEX_VCT1(GlowPos.x + GlowZoom, GlowPos.y - GlowZoom, -10.0f);
		vglTexCoord2f(1.0f, 0.0f);
		vgl_VERTEX_VCT1(GlowPos.x + GlowZoom, GlowPos.y + GlowZoom, -10.0f);
		vglTexCoord2f(0.0f, 1.0f);
		vgl_VERTEX_VCT1(GlowPos.x - GlowZoom, GlowPos.y - GlowZoom, -10.0f);
		vglTexCoord2f(0.0f, 0.0f);
		vgl_VERTEX_VCT1(GlowPos.x - GlowZoom, GlowPos.y + GlowZoom, -10.0f);
		vglEnd();
	}

	gfxRenderState::SetCamera(camera);
	gfxRenderState::SetLighting(true);
	gfxRenderState::SetZTestEnable(true);
	gfxRenderState::SetZWriteEnable(true);
	gfxLight light;
	light.Type = gfxLight::Directional;
	light.Diffuse = Light1Diffuse;
	light.Ambient.Set(0.0f, 0.0f, 0.0f, 0.0f);
	light.Specular.Set(0.0f, 0.0f, 0.0f, 0.0f);
	light.Direction = Light1Dir;
	light.Direction.Normalize();
	light.Range = 0.0f;
	light.Attenuation0 = 1.0f;
	light.Attenuation1 = 0.0f;
	light.Attenuation2 = 0.0f;
	light.Theta = 0.0f;
	light.Phi = 0.0f;
	gfxRenderState::SetLight(1, &light);
	gfxRenderState::LightEnable(1, true);
	gfxRenderState::SetAmbient(PackColor(AmbientLight));

	Matrix34 left;
	left.a.Set(camera.a.x, camera.a.y, camera.a.z);
	left.b.Set(camera.b.x, camera.b.y, camera.b.z);
	left.c.Set(camera.c.x, camera.c.y, camera.c.z);
	left.d.Set(camera.d.x, camera.d.y, camera.d.z);
	left.d.SubtractScaled(left.c, 2.4f);
	left.d += left.b * OffsetScalingY;
	Matrix34 right;
	right = left;
	left.d += left.a * OffsetScalingX;
	left.LookAt(left.d, target);
	left.Scale(Scale);
	right.d += right.a * -1.0f * OffsetScalingX;
	right.LookAt(right.d, target);
	right.Scale(Scale);

	gfxRenderState::SetAlphaBlend(false);
	gfxRenderState::SetWorld(right);
	Model->Draw(Model->Shaders, 0);
	gfxRenderState::SetWorld(gfxIdentity);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetLighting(lighting);
	gfxRenderState::LightEnable(1, light1);
	gfxPipeline::SetViewport(viewport);
}
