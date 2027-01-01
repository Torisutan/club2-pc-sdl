// The file name is ours.
#include "mchud/hudRearViewMirror.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcai/brain.h"
#include "mcai/manager.h"
#include "mcgame/carmodel.h"
#include "mcgame/mcdata.h"
#include "mcgame/playermgr.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"


// 0x004A51E0
void hudRearViewMirror::ResetLights()
{
	Lights = LIGHTS_NONE;
	Culling = false;
}

// 0x004A51F0
void hudRearViewMirror::DrawLights(const Matrix34 &player, const Matrix34 &car, int kind)
{
	const hudRearViewMirrorShared *shared = Shared.operator->();
	if (kind == LIGHTS_CAR) {
		float x = player.d.x - car.d.x;
		float z = player.d.z - car.d.z;
		float nearest = shared->HeadlightsNearClippingDist;
		if (x * x + z * z < nearest * nearest)
			return;
	}
	gfxCullMode cull = gfxRenderState::GetCull();
	const Vector4 *color;
	switch (kind) {
	case LIGHTS_CAR:
	case LIGHTS_BIKE:
		if (!Culling) {
			gfxRenderState::SetCull(gfxCullClockwise);
			Culling = true;
		}
		color = &Shared->RegularHeadlightColor;
		break;
	case LIGHTS_COP1:
		color = &shared->CopColor1;
		break;
	case LIGHTS_COP2:
		color = &shared->CopColor2;
		break;
	default:
		return;
	}
	if ((kind == LIGHTS_COP1 || kind == LIGHTS_COP2) && Culling) {
		gfxRenderState::SetCull(gfxCullNone);
		Culling = false;
	}
	gfxRenderState::SetWorld(car);
	if (kind == LIGHTS_BIKE)
		vglBindTexture(BikeLight);
	else
		vglBindTexture(CarLights);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(*color);
	vglTexCoord2f(0.0f, 0.0f);
	vgl_VERTEX_VCT1(1.0f, -0.5f, 0.0f);
	vglTexCoord2f(0.0f, 1.0f);
	vgl_VERTEX_VCT1(1.0f, 0.5f, 0.0f);
	vglTexCoord2f(1.0f, 0.0f);
	vgl_VERTEX_VCT1(-1.0f, -0.5f, 0.0f);
	vglTexCoord2f(1.0f, 1.0f);
	vgl_VERTEX_VCT1(-1.0f, 0.5f, 0.0f);
	vglEnd();
	gfxRenderState::SetCull(cull);
}

// 0x004A5420
void hudRearViewMirror::UpdateViewport()
{
	if (FrameTexture && Viewport) {
		const hudRearViewMirrorSharedNumViewports *sharedNumViewports = SharedNumViewports.operator->();
		Viewport->Perspective(Shared->FieldOfView, (float)Tex->Width / Tex->Height, 0.1f, Shared->FarClippingPlane);
		Viewport->SetWindow(X, Y, (int)(Tex->Width * sharedNumViewports->Scaling), (int)(Tex->Height * sharedNumViewports->Scaling), 0.0f, 1.0f);
	}
}

// 0x004A54B0
void hudRearViewMirrorShared::Changed()
{
	Version++;
}

// 0x004A54C0
void hudRearViewMirrorShared::AfterLoad()
{
	hudShared::AfterLoad();
	Changed();
}

// 0x004A54D0
void hudRearViewMirrorShared::TexData::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.Segment_Witdth", name);
	parser.AddValue(value, &Width);
	formatf(value, sizeof(value), "%s.Segment_Height", name);
	parser.AddValue(value, &Height);
	formatf(value, sizeof(value), "%s.Segment_Frame_X", name);
	parser.AddValue(value, &FrameX);
	formatf(value, sizeof(value), "%s.Segment_Frame_Y", name);
	parser.AddValue(value, &FrameY);
	formatf(value, sizeof(value), "%s.Segment_Mask_X", name);
	parser.AddValue(value, &MaskX);
	formatf(value, sizeof(value), "%s.Segment_Mask_Y", name);
	parser.AddValue(value, &MaskY);
}

// 0x004A5610
hudRearViewMirrorSharedNumViewports::hudRearViewMirrorSharedNumViewports()
	: Scaling(1.0f), Version(0)
{
}

// 0x004A5640
void hudRearViewMirrorSharedNumViewports::Changed()
{
	Version++;
}

// 0x004A5650
void hudRearViewMirrorSharedNumViewports::AfterLoad()
{
	hudShared::AfterLoad();
	Changed();
}

// 0x004A5660
void hudRearViewMirrorSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("Scaling", &Scaling);
}

// 0x004A5690
hudRearViewMirror::~hudRearViewMirror()
{
	if (Viewport)
		Viewport->Release();
	if (MaskTexture)
		gfxReleaseTexture(MaskTexture);
	if (FrameTexture)
		gfxReleaseTexture(FrameTexture);
	if (CarLights)
		gfxReleaseTexture(CarLights);
	if (BikeLight)
		gfxReleaseTexture(BikeLight);
}

// 0x004A5760
void hudRearViewMirror::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "mirror");
	char file[100];
	formatf(file, sizeof(file), "mirror_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	MaskTexture = gfxGetTexture("hud_rvmirrors", false, false);
	if (!MaskTexture)
		return;
	FrameTexture = gfxGetTexture("hud_rvmirrors", false, false);
	if (!FrameTexture)
		return;
	CarLights = gfxGetTexture("hud_rvmirror_lights", false, false);
	if (!CarLights)
		return;
	BikeLight = gfxGetTexture("hud_rvmirror_light", false, false);
	if (!BikeLight)
		return;
	Viewport = gfxPipeline::CreateViewport();
	UpdateViewport();
	SetReady(true);
}

// 0x004A5850
void hudRearViewMirror::DrawOpponents(const Matrix44 &camera, const Matrix34 &player)
{
	gfxRenderState::SetCamera(camera);
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
		Matrix34 matrix;
		matrix = opponent->Car->Matrix;
		int kind;
		if (opponent->Kind == aiOpponent::KIND_COP) {
			if (opponent->Brain->GetTarget())
				kind = opponent->Car->GetModel()->IsLightOn(10) ? LIGHTS_COP1 : LIGHTS_COP2;
			else
				kind = LIGHTS_CAR;
		} else
			kind = opponent->Car->GetSim()->IsBike() ? LIGHTS_BIKE : LIGHTS_CAR;
		matrix.d.y *= Shared->YAxisScaleFactor;
		matrix.Scale(Shared->HeadlightsScaleFactor);
		DrawLights(player, matrix, kind);
	}
}

// 0x004A5980
void hudRearViewMirror::DrawPlayers(const Matrix44 &camera, const Matrix34 &player)
{
	int numPlayers = CurrentRace.NumPlayers;
	gfxRenderState::SetCamera(camera);
	for (int i = 0; i < numPlayers; i++) {
		if (i != Player && PLAYERMGR->IsValid(i)) {
			Matrix34 matrix;
			matrix = GetPlayer(i)->GetCar()->Matrix;
			matrix.d.y *= Shared->YAxisScaleFactor;
			matrix.Scale(Shared->HeadlightsScaleFactor);
			if (GetPlayer(i)->GetCar()->GetSim()->IsBike())
				DrawLights(player, matrix, LIGHTS_BIKE);
			else
				DrawLights(player, matrix, LIGHTS_CAR);
		}
	}
}

// 0x004A5AA0
void hudRearViewMirror::PositionChanged()
{
	UpdateViewport();
}

// 0x004A5AB0
hudRearViewMirrorShared::hudRearViewMirrorShared()
	: FieldOfView(60.0f), HeadlightsNearClippingDist(1.0f), FarClippingPlane(1000.0f), HeadlightsScaleFactor(1.0f), YAxisScaleFactor(1.0f), Version(0),
	RegularHeadlightColor(1.0f, 1.0f, 1.0f, 1.0f), CopColor1(1.0f, 0.2f, 0.2f, 1.0f), CopColor2(0.2f, 0.2f, 1.0f, 1.0f)
{
	LoadOnce("mirror");
}

// 0x004A5B60
void hudRearViewMirrorShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("FieldOfView", &FieldOfView);
	parser.AddValue("HeadlightsScaleFactor", &HeadlightsScaleFactor);
	parser.AddValue("HeadlightsNearClippingDist", &HeadlightsNearClippingDist);
	parser.AddValue("FarClippingPlane", &FarClippingPlane);
	parser.AddValue("YAxisScaleFactor", &YAxisScaleFactor);
	parser.AddValue("RegularHeadlightColor", &RegularHeadlightColor);
	parser.AddValue("CopColor1", &CopColor1);
	parser.AddValue("CopColor2", &CopColor2);
	SinglePlayer.FileIO(parser, "SinglePlayer");
	MultiPlayer.FileIO(parser, "MultiPlayer");
}

// 0x004A5C90
hudRearViewMirror::hudRearViewMirror()
	: Viewport(0), MaskTexture(0), FrameTexture(0), CarLights(0), BikeLight(0), Lights(LIGHTS_NONE), Culling(false), SharedVersion(0),
	SharedNumViewportsVersion(0)
{
	if (NumViews == 1)
		Tex = &Shared->SinglePlayer;
	else
		Tex = &Shared->MultiPlayer;
}

// 0x004A5D50
void hudRearViewMirror::Draw()
{
	if (!Visible || !Ready)
		return;
	int type = CurrentRace.Players[Player].GetMirrorType();
	if (type == 1 || (type == 2 && CurrentRace.NumPlayers == 1 && !OPPONENTMGR->GetNumOpponents()))
		return;
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	Matrix44 camera;
	camera = gfxRenderState::GetCamera();
	const Matrix34 &matrix = GetPlayer(Player)->GetCar()->Matrix;
	Vector3 direction(-matrix.c.x, 0.0f, -matrix.c.z);
	gfxCullMode cull = gfxRenderState::GetCull();
	const hudRearViewMirrorSharedNumViewports *sharedNumViewports = SharedNumViewports.operator->();
	if (Shared->Version != SharedVersion || sharedNumViewports->Version != SharedNumViewportsVersion) {
		UpdateViewport();
		SharedVersion = Shared->Version;
		SharedNumViewportsVersion = sharedNumViewports->Version;
	}
	ResetLights();

	Matrix44 mirror;
	mirror.Identity();
	direction.Normalize();
	Matrix44 part;
	part.Identity();
	part.a.x = -direction.z;
	part.a.z = direction.x;
	part.c.x = direction.x;
	part.c.z = direction.z;
	mirror.Dot(part);
	part.Identity();
	part.d.x = matrix.d.x;
	part.d.y = matrix.d.y * Shared->YAxisScaleFactor;
	part.d.z = matrix.d.z;
	mirror.Dot(part);

	gfxRenderState::SetZTestEnable(false);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(false);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetAlphaCompare(gfxCompareAlways);
	gfxRenderState::SetWorld(gfxIdentity);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetColorWrite(true, true);
	gfxRenderState::SetTexture(FrameTexture);
	gfxDrawRect(X, Y, (int)(Tex->Width * sharedNumViewports->Scaling + X), (int)(Tex->Height * sharedNumViewports->Scaling + Y),
		Tex->FrameX, Tex->FrameY + Tex->Height, Tex->FrameX + Tex->Width, Tex->FrameY, 0xFFFFFFFF, 0, 0, 0.0f);
	// The alpha of the mask keeps the lights inside the glass.
	gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);
	gfxRenderState::SetColorWrite(false, true);
	gfxRenderState::SetTexture(MaskTexture);
	gfxDrawRect(X, Y, (int)(Tex->Width * sharedNumViewports->Scaling + X), (int)(Tex->Height * sharedNumViewports->Scaling + Y),
		Tex->MaskX, Tex->MaskY + Tex->Height, Tex->MaskX + Tex->Width, Tex->MaskY, 0xFFFFFFFF, 0, 0, 0.0f);
	gfxPipeline::SetViewport(Viewport);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet((gfxBlendSet)11, 0x80);
	gfxRenderState::SetColorWrite(true, false);
	DrawOpponents(mirror, matrix);
	DrawPlayers(mirror, matrix);
	gfxPipeline::SetViewport(viewport);
	gfxRenderState::SetCull(cull);
	gfxRenderState::SetCamera(camera);
}

// 0x004A7170
hudRearViewMirrorShared::TexData::TexData()
{
	Width = 128;
	Height = 128;
	FrameX = 0;
	FrameY = 0;
	MaskX = 0;
	MaskY = 0;
}
