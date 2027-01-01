#include "mchud/hudSSTurbo.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/carsim.h"
#include "mcgame/playermgr.h"
#include "snd_control/control.h"
#include "vector/mathutil.h"


// 0x004A0790
void hudSSTurbo::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "slipstreamturbo");
	char file[100];
	formatf(file, sizeof(file), "slipstreamturbo_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Texture = gfxGetTexture("hud_turbo_nitrobars", false, false);
	if (Texture) {
		MeterSound = NEW sndControl("HUD:sst_meter");
		MeterSound->SetGroup(AUDIOMGR->HudGroup);
		FullSound = NEW sndControl("HUD:sst_full");
		FullSound->SetGroup(AUDIOMGR->HudGroup);
		LastTurbo = 0.0f;
		SetReady(true);
	}
}

// 0x004A0D10
hudSSTurboShared::TexData::TexData()
{
	Width = 128;
	Height = 128;
	BackgroundX = 0;
	BackgroundY = 0;
	BarX = 0;
	BarY = 0;
	BarBottom = 0;
	BarHeight = 128;
}

// 0x004A0D40
void hudSSTurboShared::TexData::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.Segment_Witdth", name);
	parser.AddValue(value, &Width);
	formatf(value, sizeof(value), "%s.Segment_Height", name);
	parser.AddValue(value, &Height);
	formatf(value, sizeof(value), "%s.Segment_Background_X", name);
	parser.AddValue(value, &BackgroundX);
	formatf(value, sizeof(value), "%s.Segment_Background_Y", name);
	parser.AddValue(value, &BackgroundY);
	formatf(value, sizeof(value), "%s.Segment_TurboBar_X", name);
	parser.AddValue(value, &BarX);
	formatf(value, sizeof(value), "%s.Segment_TurboBar_Y", name);
	parser.AddValue(value, &BarY);
	formatf(value, sizeof(value), "%s.BarActualHeightInPixels", name);
	parser.AddValue(value, &BarHeight);
	formatf(value, sizeof(value), "%s.BarOffsetFromBottom", name);
	parser.AddValue(value, &BarBottom);
}

// 0x004A0F10
hudSSTurbo::~hudSSTurbo()
{
	if (Texture)
		gfxReleaseTexture(Texture);
	delete MeterSound;
	delete FullSound;
}

// 0x004A0FA0
hudSSTurboShared::hudSSTurboShared()
	: RegularTurboColor(1.0f, 1.0f, 1.0f, 0.2f), HighlightTurboColor(1.0f, 1.0f, 1.0f, 1.0f),
	RegularBurnoutColor(1.0f, 0.0f, 0.0f, 0.2f), HighlightBurnoutColor(1.0f, 0.0f, 0.0f, 1.0f),
	LowerHighlightThreshold(0.0f), UpperHighlightThreshold(1.0f)
{
	LoadOnce("slipstreamturbo");
}

// 0x004A1040
void hudSSTurboShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("LowerHighlightThreshold", &LowerHighlightThreshold);
	parser.AddValue("UpperHighlightThreshold", &UpperHighlightThreshold);
	parser.AddValue("RegularTurboColor", &RegularTurboColor);
	parser.AddValue("HighlightTurboColor", &HighlightTurboColor);
	parser.AddValue("RegularBurnoutColor", &RegularBurnoutColor);
	parser.AddValue("HighlightBurnoutColor", &HighlightBurnoutColor);
	SinglePlayer.FileIO(parser, "SinglePlayer");
	MultiPlayer.FileIO(parser, "MultiPlayer");
}

// 0x004A1150
hudSSTurbo::hudSSTurbo()
{
	Texture = 0;
	MeterSound = 0;
	FullSound = 0;
	BlinkAngle = 0.0f;
	if (NumViews == 1)
		Tex = &Shared->SinglePlayer;
	else
		Tex = &Shared->MultiPlayer;
}

// 0x004A54A0
void hudSSTurbo::FileIO(datParser &parser)
{
	hudElement::FileIO(parser);
}

// 0x004A0EE0
hudSSTurboSharedNumViewports::hudSSTurboSharedNumViewports()
{
	Scaling = 1.0f;
}

// 0x004A5660
void hudSSTurboSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("Scaling", &Scaling);
}

// 0x004A08B0
void hudSSTurbo::Draw()
{
	vehCarSim *sim = GetPlayer(Player)->GetCar()->GetSim();
	carSSTurbo *turbo = sim->SSTurbo;
	const hudSSTurboSharedNumViewports *shared = SharedNumViewports.operator->();
	float amount, blink;
	int height;
	const Vector4 *regular, *highlight;
	if (sim->Burnout == 0.0f) {
		amount = turbo->Charge;
		height = (int)(Tex->BarHeight * amount);
		if (turbo->CanActivate()) {
			float speed = 1.0f - (turbo->FullTime > 0.0f ? turbo->FullTime / turbo->StayFullTime : 0.0f);
			if (speed < 0.1f)
				speed = 0.1f;
			float lastBlink = (float)cos(BlinkAngle);
			BlinkAngle += speed;
			blink = (float)cos(BlinkAngle);
			if ((lastBlink < 0.0f && blink > 0.0f) || (lastBlink > 0.0f && blink < 0.0f)) {
				FullSound->Stop();
				FullSound->Play();
			}
			if (blink < 0.0f)
				blink = -blink;
		} else {
			if (FullSound->IsPlaying())
				FullSound->Stop();
			BlinkAngle = 0.0f;
			blink = 1.0f;
		}
		if (amount > 0.1f && amount < 1.0f) {
			if (!MeterSound->IsPlaying())
				MeterSound->Play();
			if (LastTurbo > amount)
				MeterSound->SetVolume(amount * 0.5f);
			else
				MeterSound->SetVolume(amount);
			MeterSound->SetFrequency(amount * 2.0f + 1.0f);
		} else if (MeterSound->IsPlaying())
			MeterSound->Stop();
		LastTurbo = amount;
		regular = &Shared->RegularTurboColor;
		highlight = &Shared->HighlightTurboColor;
	} else {
		amount = sim->Burnout;
		height = (int)(Tex->BarHeight * amount);
		blink = 1.0f;
		regular = &Shared->RegularBurnoutColor;
		highlight = &Shared->HighlightBurnoutColor;
		MeterSound->Stop();
	}
	if (!Visible)
		return;

	float highlightAmount;
	if (amount < Shared->LowerHighlightThreshold)
		highlightAmount = 0.0f;
	else {
		float range = Shared->UpperHighlightThreshold - Shared->LowerHighlightThreshold;
		if (range <= 0.0f)
			highlightAmount = 1.0f;
		else
			highlightAmount = Min(1.0f, (amount - Shared->LowerHighlightThreshold) / range);
	}
	Vector4 color, highlightColor;
	color.Scale(*regular, 1.0f - highlightAmount);
	highlightColor.Scale(*highlight, highlightAmount);
	color.Add(highlightColor);
	color.w *= blink;

	gfxRenderState::SetZTestEnable(false);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetColorWrite(true, true);
	gfxRenderState::SetTexture(Texture);
	gfxDrawRect(X, Y, (int)(Tex->Width * shared->Scaling + X), (int)(Tex->Height * shared->Scaling + Y),
		Tex->BackgroundX, Tex->BackgroundY + Tex->Height, Tex->BackgroundX + Tex->Width, Tex->BackgroundY,
		PackColor(1.0f, 1.0f, 1.0f, color.w), 0, 0, 0.0f);
	float y = Y;
	gfxDrawRect(X, (int)((Tex->BarHeight + Tex->BarBottom - height) * shared->Scaling + y),
		(int)(Tex->Width * shared->Scaling + X), (int)((Tex->BarHeight + Tex->BarBottom) * shared->Scaling + y),
		Tex->BarX, Tex->BarY + Tex->BarBottom + height, Tex->BarX + Tex->Width, Tex->BarY + Tex->BarBottom,
		PackColor(color), 0, 0, 0.0f);
}
