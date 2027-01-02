// The file name is ours.
#include "mchud/hudNitro.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "mcgame/carsim.h"
#include "mcgame/playermgr.h"
#include "snd_control/control.h"


// 0x0049FFD0
void hudNitro::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "nitro");
	char file[100];
	formatf(file, sizeof(file), "nitro_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Texture = gfxGetTexture("hud_turbo_nitrobars", false, false);
	if (Texture)
		SetReady(true);
}

// 0x004A0390
hudNitroShared::TexData::TexData()
{
	Width = 12;
	Height = 40;
	BackgroundX = 0;
	BackgroundY = 0;
	BarX = 0;
	BarY = 0;
	BarBottom = 0;
	BarHeight = 128;
}

// 0x004A03C0
void hudNitroShared::TexData::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.Segment_Width", name);
	parser.AddValue(value, &Width);
	formatf(value, sizeof(value), "%s.Segment_Height", name);
	parser.AddValue(value, &Height);
	formatf(value, sizeof(value), "%s.Segment_Background_X", name);
	parser.AddValue(value, &BackgroundX);
	formatf(value, sizeof(value), "%s.Segment_Background_Y", name);
	parser.AddValue(value, &BackgroundY);
	formatf(value, sizeof(value), "%s.Segment_NitrBar_X", name);
	parser.AddValue(value, &BarX);
	formatf(value, sizeof(value), "%s.Segment_NitroBar_Y", name);
	parser.AddValue(value, &BarY);
	formatf(value, sizeof(value), "%s.BarActualHeightInPixels", name);
	parser.AddValue(value, &BarHeight);
	formatf(value, sizeof(value), "%s.BarOffsetFromBottom", name);
	parser.AddValue(value, &BarBottom);
}

// 0x004A0590
hudNitro::~hudNitro()
{
	if (Texture)
		gfxReleaseTexture(Texture);
	delete Sound;
}

// 0x004A0620
hudNitroShared::hudNitroShared()
{
	LoadOnce("nitro");
}

// 0x004A0670
void hudNitroShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	SinglePlayer.FileIO(parser, "SinglePlayer");
	MultiPlayer.FileIO(parser, "MultiPlayer");
}

// 0x004A06A0
hudNitro::hudNitro()
{
	Texture = 0;
	Sound = 0;
	Unknown40 = 0;
	if (NumViews == 1)
		Tex = &Shared->SinglePlayer;
	else
		Tex = &Shared->MultiPlayer;
	UsedHeight = -1;
	LastCount = -1;
}

// 0x004A54A0
void hudNitro::FileIO(datParser &parser)
{
	hudElement::FileIO(parser);
}

// 0x004A0560
hudNitroSharedNumViewports::hudNitroSharedNumViewports()
{
	Scaling = 1.0f;
}

// 0x004A5660
void hudNitroSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("Scaling", &Scaling);
}

// 0x004A0070
void hudNitro::Draw()
{
	if (!Visible)
		return;
	vehCarSim *sim = GetPlayer(Player)->GetCar()->GetSim();
	int height = Tex->Height;
	const hudNitroSharedNumViewports *shared = SharedNumViewports.operator->();
	if (sim->Locked & vehCarSim::LOCKED_BOOST)
		return;
	int max = sim->Nitro->MaxCharges;
	if (max < 1)
		return;
	if (max > 5)
		max = 5;
	int count = sim->Nitro->Charges;
	if (count > 5)
		count = 5;
	if (UsedHeight < 0 || count == max || LastCount == -1) {
		UsedHeight = (signed char)height;
		LastCount = (signed char)count;
	}
	if (count < LastCount)
		UsedHeight--;

	gfxRenderState::SetZTestEnable(false);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetColorWrite(true, true);
	gfxRenderState::SetTexture(Texture);
	float y = Y;
	for (int i = 0; i < max; i++) {
		gfxDrawRect(X, (int)y, (int)((Tex->Width + 2) * shared->Scaling + X), (int)(Tex->Height * shared->Scaling + y),
			Tex->BackgroundX, Tex->BackgroundY + Tex->Height, Tex->BackgroundX + Tex->Width, Tex->BackgroundY,
			PackColor(1.0f, 1.0f, 1.0f, 1.0f), 0, 0, 0.0f);
		y -= Tex->Height * shared->Scaling;
	}
	y = Y;
	for (int j = 0; j < count; j++) {
		gfxDrawRect(X, (int)((Tex->BarHeight + Tex->BarBottom - height) * shared->Scaling + y),
			(int)((Tex->Width + 2) * shared->Scaling + X), (int)((Tex->BarHeight + Tex->BarBottom) * shared->Scaling + y),
			Tex->BarX, Tex->BarY + Tex->BarBottom + height, Tex->BarX + Tex->Width, Tex->BarY + Tex->BarBottom,
			0xFFFFFFFF, 0, 0, 0.0f);
		y -= Tex->Height * shared->Scaling;
	}
	if (count < LastCount) {
		gfxDrawRect(X, (int)((Tex->BarHeight + Tex->BarBottom - UsedHeight) * shared->Scaling + y),
			(int)((Tex->Width + 2) * shared->Scaling + X), (int)((Tex->BarHeight + Tex->BarBottom) * shared->Scaling + y),
			Tex->BarX, Tex->BarY + Tex->BarBottom + UsedHeight, Tex->BarX + Tex->Width, Tex->BarY + Tex->BarBottom,
			0xFFFFFFFF, 0, 0, 0.0f);
	}
}
