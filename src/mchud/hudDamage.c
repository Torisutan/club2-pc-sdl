// The file name is ours.
#include "mchud/hudDamage.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/pipeline.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "mcgame/playermgr.h"
#include "data/timemgr.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "mcgame/cardamage.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"


// 0x004A1200
void hudDamage::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "damagemeter");
	char file[100];
	formatf(file, sizeof(file), "damagemeter_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Texture = gfxGetTexture("hud_damage_ring", false, false);
	if (Texture) {
		Viewport = gfxPipeline::CreateViewport();
		Viewport->SetScreenOrtho();
		SetReady(true);
	}
}


// 0x004A12B0
void hudDamage::DrawPiece(float angle, Vector4 color, bool damaged, const Matrix34 &center, const Matrix34 &position)
{
	const hudDamageShared *shared = Shared.operator->();
	const hudDamageSharedNumViewports *sharedNumViewports = SharedNumViewports.operator->();
	color.w *= damaged ? shared->DamageAlpha : shared->NoDamageAlpha;

	const hudDamageShared::TexData &tex = shared->SinglePlayer;
	float left = (float)tex.X / (float)Texture->Width;
	float right = ((float)tex.Width + (float)tex.X) / (float)Texture->Width;
	float top = (float)tex.Y / (float)Texture->Height;
	float bottom = ((float)tex.Height + (float)tex.Y) / (float)Texture->Height;

	Matrix34 world;
	world.Identity();
	world.MakeRotateZ(angle * (PI / 180.0f));
	Matrix34 rotation = world;
	world.Dot(center, rotation);
	world.Dot(position);
	gfxRenderState::SetWorld(world);
	vglBindTexture(Texture);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(color);
	vglTexCoord2f(right, bottom);
	vgl_VERTEX_VCT1((tex.Height + tex.X) * sharedNumViewports->Scaling, tex.Y * sharedNumViewports->Scaling, 0.0f);
	vglTexCoord2f(left, bottom);
	vgl_VERTEX_VCT1((tex.Height + tex.X) * sharedNumViewports->Scaling, (tex.Width + tex.Y) * sharedNumViewports->Scaling, 0.0f);
	vglTexCoord2f(right, top);
	vgl_VERTEX_VCT1(tex.X * sharedNumViewports->Scaling, tex.Y * sharedNumViewports->Scaling, 0.0f);
	vglTexCoord2f(left, top);
	vgl_VERTEX_VCT1(tex.X * sharedNumViewports->Scaling, (tex.Width + tex.Y) * sharedNumViewports->Scaling, 0.0f);
	vglEnd();
}

// 0x004A1650
void hudDamageShared::TexData::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.Segment_Witdth", name);
	parser.AddValue(value, &Width);
	formatf(value, sizeof(value), "%s.Segment_Height", name);
	parser.AddValue(value, &Height);
	formatf(value, sizeof(value), "%s.Segment_X", name);
	parser.AddValue(value, &X);
	formatf(value, sizeof(value), "%s.Segment_Y", name);
	parser.AddValue(value, &Y);
	formatf(value, sizeof(value), "%s.Center_X", name);
	parser.AddValue(value, &CenterX);
	formatf(value, sizeof(value), "%s.Center_Y", name);
	parser.AddValue(value, &CenterY);
}

// 0x004A17A0
hudDamage::~hudDamage()
{
	if (Texture)
		gfxReleaseTexture(Texture);
	if (Viewport)
		Viewport->Release();
}


// 0x004A1840
void hudDamage::Draw()
{
	if (!Visible)
		return;
	float damage = GetPlayer(Player)->GetCar()->GetDamage()->GetDamage() / GetPlayer(Player)->GetCar()->GetDamage()->GetMaxDamage();
	float rawDamage = damage;
	const hudDamageShared *shared = Shared.operator->();
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	Matrix44 camera;
	camera = gfxRenderState::GetCamera();
	const hudDamageSharedNumViewports *sharedNumViewports = SharedNumViewports.operator->();
	if (damage > 1.0f)
		damage = 1.0f;
	float alpha;
	if (damage < shared->BlinkThreshold)
		alpha = 1.0f;
	else
		alpha = Abs((float)sin((rawDamage * 10.0f) * 0.8f) * datTimeManager::GetElapsedTime()) + 0.2f;

	const hudDamageShared::TexData &tex = shared->SinglePlayer;
	Matrix34 center;
	center.Identity();
	center.d.Set(tex.CenterX * sharedNumViewports->Scaling * -1.0f, tex.CenterY * sharedNumViewports->Scaling * -1.0f, 0.0f);
	Matrix34 position;
	position.Identity();
	position.d.Set(X, Y, 0.0f);
	gfxRenderState::SetZTestEnable(false);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetColorWrite(true, true);
	gfxPipeline::SetViewport(Viewport);
	float angle = shared->FirstPieceStartAngle;
	for (int i = 0; i < hudDamageShared::NumPieces; i++) {
		Vector4 color;
		color = shared->Colors[i];
		DrawPiece(angle, Vector4(color.x, color.y, color.z, alpha), i * (1.0f / hudDamageShared::NumPieces) < damage, center, position);
		angle += shared->PieceAngle;
	}
	gfxPipeline::SetViewport(viewport);
	gfxRenderState::SetCamera(camera);
}

// 0x004A1B20
hudDamageShared::hudDamageShared()
	: BlinkThreshold(10.0f / 11.0f), FirstPieceStartAngle(0.0f), PieceAngle(15.0f), NoDamageAlpha(0.2f), DamageAlpha(1.0f)
{
	for (int i = 0; i < NumPieces; i++)
		Colors[i].Set(1.0f, 1.0f, 1.0f, 1.0f);
	LoadOnce("damagemeter");
}

// 0x004A1BB0
void hudDamageShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("BlinkThreshold", &BlinkThreshold);
	parser.AddValue("FirstPiePieceStartAngle", &FirstPieceStartAngle);
	parser.AddValue("PiePieceAngle", &PieceAngle);
	for (int i = 0; i < NumPieces; i++) {
		char name[100];
		formatf(name, sizeof(name), "Segment %d", i);
		parser.AddValue(name, &Colors[i]);
	}
	parser.AddValue("PiePieceNoDamageAlpha", &NoDamageAlpha);
	parser.AddValue("PiePieceDamageAlpha", &DamageAlpha);
	SinglePlayer.FileIO(parser, "SinglePlayer");
}

// 0x004A1CE0
hudDamage::hudDamage()
{
	Viewport = 0;
	Texture = 0;
}

// 0x004A7170
hudDamageShared::TexData::TexData()
{
	Width = 128;
	Height = 128;
	X = 0;
	Y = 0;
	CenterX = 0;
	CenterY = 0;
}

// 0x004A54A0
void hudDamage::FileIO(datParser &parser)
{
	hudElement::FileIO(parser);
}

// 0x0049F860
hudDamageSharedNumViewports::hudDamageSharedNumViewports()
{
	Scaling = 1.0f;
}

// 0x004A5660
void hudDamageSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("Scaling", &Scaling);
}
