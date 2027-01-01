// The file name is ours.
#include "mchud/hudGear.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "mcgame/playermgr.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "vehicle/engine.h"
#include "vehicle/sim.h"
#include "vehicle/transmission.h"


// 0x004A1D70
void hudGear::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "gear");
	char file[100];
	formatf(file, sizeof(file), "gear_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Engine = GetPlayer(player)->GetCar()->Sim->Engine;
	Font = txtGetFontTex("criminal", false);
	if (Font) {
		Font->SetHalfPixel(true);
		Texture = gfxGetTexture("hud_tac_suplumental", false, false);
		if (Texture)
			SetReady(true);
	}
}

// 0x004A2020
hudGearShared::TexData::TexData()
{
	RedLineWidth = 32;
	RedLineHeight = 32;
	RedLineX = 0;
	RedLineY = 0;
}

// 0x004A2040
void hudGearShared::TexData::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.Segment_RedLineWidth", name);
	parser.AddValue(value, &RedLineWidth);
	formatf(value, sizeof(value), "%s.Segment_RedLineHeight", name);
	parser.AddValue(value, &RedLineHeight);
	formatf(value, sizeof(value), "%s.Segment_RedLine_X", name);
	parser.AddValue(value, &RedLineX);
	formatf(value, sizeof(value), "%s.Segment_RedLine_Y", name);
	parser.AddValue(value, &RedLineY);
}

// 0x004A2150
hudGear::~hudGear()
{
	if (Texture)
		gfxReleaseTexture(Texture);
	txtFreeFontTex(Font);
}

// 0x004A21E0
hudGearShared::hudGearShared()
	: TextOffsetX(6), TextOffsetY(0), RegularColor(1.0f, 1.0f, 1.0f, 1.0f), InvertedColor(1.0f, 1.0f, 1.0f, 1.0f)
{
	LoadOnce("gear");
}

// 0x004A2260
void hudGearShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("TextOffsetX", &TextOffsetX);
	parser.AddValue("TextOffsetY", &TextOffsetY);
	parser.AddValue("RegularColor", &RegularColor);
	parser.AddValue("InvertedColor", &InvertedColor);
	Tex.FileIO(parser, "TexData");
}

// 0x004A22E0
hudGear::hudGear()
{
	Font = 0;
	Texture = 0;
	Gear = 1;
}

// 0x004A2120
hudGearSharedNumViewports::hudGearSharedNumViewports()
{
	Scaling = 1.0f;
}

// 0x004A5660
void hudGearSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("Scaling", &Scaling);
}

// 0x004A1E40
void hudGear::Draw()
{
	USES_UNICODE;
	if (!Visible)
		return;
	const hudGearShared *shared = Shared.operator->();
	const hudGearSharedNumViewports *sharedNumViewports = SharedNumViewports.operator->();
	int gear = GetPlayer(Player)->GetCar()->Sim->Transmission->CurrentGear;
	txtFormat format;
	char text[10];
	Gear = gear;
	if (Gear == vehTransmission::GEAR_REVERSE)
		formatf(text, sizeof(text), "r");
	else if (Gear == vehTransmission::GEAR_NEUTRAL)
		formatf(text, sizeof(text), "n");
	else
		formatf(text, sizeof(text), "%i", Gear - 1);
	gfxRenderState::SetZTestEnable(false);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	if (Engine->CurrentRPM >= Engine->OptRPM && Engine->Transmission->CurrentGear >= vehTransmission::GEAR_FIRST) {
		gfxRenderState::SetTexture(Texture);
		gfxDrawRect(X, Y, (int)(shared->Tex.RedLineWidth * sharedNumViewports->Scaling + X),
			(int)(shared->Tex.RedLineHeight * sharedNumViewports->Scaling + Y),
			shared->Tex.RedLineX, shared->Tex.RedLineY + shared->Tex.RedLineHeight, shared->Tex.RedLineX + shared->Tex.RedLineWidth,
			shared->Tex.RedLineY, 0xFFFFFFFF, 0, 0, 0.0f);
		format.Color = PackColor(shared->InvertedColor);
	} else
		format.Color = PackColor(shared->RegularColor);
	format.SetFixedWidth(true);
	Font->Draw(shared->TextOffsetX * sharedNumViewports->Scaling + X, shared->TextOffsetY * sharedNumViewports->Scaling + Y,
		UNICODE_COPY(text), sharedNumViewports->Scaling, sharedNumViewports->Scaling, &format, false, 0);
}
