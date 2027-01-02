// The file name is ours.
#include "mchud/hudTimer.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "mcgame/mcdata.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "text/fonttex.h"
#include "text/stringtable.h"
#include "vector/mathutil.h"


// 0x004A45B0
void mcHudTimer::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "timer");
	char file[100];
	formatf(file, sizeof(file), "timer_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Font = txtGetFontTex("crystalclear", false);
	Font->SetHalfPixel(true);
	SetReady(true);
}

// 0x004A4650
void mcHudTimer::Reset()
{
	if (!Visible)
		SetVisible(true);
	ExtraTime = false;
}

// 0x004A4670
void mcHudTimer::SetFormat()
{
	Format.SetBox(0, 50, 0, 140);
	Format.SetPosition(0, 0);
	Format.SetAlign(txtFormat::RIGHT);
	Format.SetFixedWidth(false);
}

// 0x004A46B0
void mcHudTimer::PositionChanged()
{
	SetFormat();
}

// 0x004A46C0
mcHudTimerShared::mcHudTimerShared()
	: RegularColor(0.5f, 0.5f, 0.5f, 0.2f), RunningOutOfTimeColor(0.8f, 0.3f, 0.3f, 1.0f), ExtraTimeColor(0.3f, 0.3f, 0.8f, 1.0f)
{
	LowerHighlightThreshold = 0.0f;
	UpperHighlightThreshold = 0.0f;
	ExtraTimeFadeOutStart = 0.0f;
	ExtraTimeFadeOutDone = 3.0f;
	LoadOnce("timer");
}

// 0x004A4750
void mcHudTimerShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("LowerHighlightThreshold", &LowerHighlightThreshold);
	parser.AddValue("UpperHighlightThreshold", &UpperHighlightThreshold);
	parser.AddValue("ExtraTimeFadeOutStart", &ExtraTimeFadeOutStart);
	parser.AddValue("ExtraTimeFadeOutDone", &ExtraTimeFadeOutDone);
	parser.AddValue("RegularColor", &RegularColor);
	parser.AddValue("RunningOutOfTimeColor", &RunningOutOfTimeColor);
	parser.AddValue("ExtraTimeColor", &ExtraTimeColor);
}

// 0x004A4800
mcHudTimerSharedNumViewports::mcHudTimerSharedNumViewports()
{
	MainScale = 1.0f;
}

// 0x004A4830
void mcHudTimerSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("MainScale", &MainScale);
}

// 0x004A4860
mcHudTimer::mcHudTimer()
{
	Race = 0;
	Font = 0;
	ExtraTime = false;
	ExtraTimeAge = 0.0f;
	Race = RACEMGR->Race;
	SetFormat();
}

// 0x004A4930
mcHudTimer::~mcHudTimer()
{
	txtFreeFontTex(Font);
}

// 0x004A49A0
void mcHudTimer::Draw()
{
	USES_UNICODE;
	if (!Visible)
		return;
	if (Race && Race->Timed) {
		mcPlayerProgress *progress = &Race->Players[Player];
		const mcHudTimerSharedNumViewports *shared = SharedNumViewports.operator->();
		float time = progress->TimeLeft;
		int minutes = (int)(time * (1.0f / 60.0f));
		int seconds = (int)time % 60;
		int hundredths = (int)(time * 100.0f) % 100;
		if (time < 0.01f) {
			minutes = 0;
			seconds = 0;
			hundredths = 0;
		} else if (minutes > 99) {
			minutes = 99;
			seconds = 59;
			hundredths = 99;
		}
		char text[30];
		formatf(text, sizeof(text), "%i:%02i:%02i", minutes, seconds, hundredths);
		const wchar_t *wide = UNICODE_COPY(text);
		float amount;
		if (time <= Shared->LowerHighlightThreshold)
			amount = 0.0f;
		else
			amount = Min(1.0f, (time - Shared->LowerHighlightThreshold) / (Shared->UpperHighlightThreshold - Shared->LowerHighlightThreshold));
		Vector4 color, other;
		color.Scale(Shared->RegularColor, amount);
		other.Scale(Shared->RunningOutOfTimeColor, 1.0f - amount);
		color.Add(other);
		if (progress->ExtraTime == true) {
			ExtraTimeAge = 0.0f;
			ExtraTime = true;
		}
		if (ExtraTime == true) {
			if (!GAMESTATE->SimulationPaused)
				ExtraTimeAge += RACESTATE->Seconds;
			if (ExtraTimeAge >= Shared->ExtraTimeFadeOutDone)
				ExtraTime = false;
			else {
				float regular;
				if (ExtraTimeAge <= Shared->ExtraTimeFadeOutStart)
					regular = 0.0f;
				else
					regular = Min(1.0f, (ExtraTimeAge - Shared->ExtraTimeFadeOutStart) / (Shared->ExtraTimeFadeOutDone - Shared->ExtraTimeFadeOutStart));
				color.Scale(regular);
				other.Scale(Shared->ExtraTimeColor, 1.0f - regular);
				color.Add(other);
			}
		}
		Format.Color = PackColor(color);
		SetFormat();
		Format.SetScale(shared->MainScale, shared->MainScale);
		Font->Draw(X, Y, wide, 1.0f, 1.0f, &Format, false, 0);
	}
}
