// The file name is ours.
#include "mchud/hudClock.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "text/fonttex.h"
#include "text/stringtable.h"


// 0x004A40F0
void mcHudClock::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "timer");
	char file[100];
	formatf(file, sizeof(file), "timer_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Race = RACEMGR->Race;
	Font = txtGetFontTex("crystalclear", false);
	Font->SetHalfPixel(true);
	Time = 0.0f;
	SetReady(true);
}

// 0x004A41A0
void mcHudClock::Reset()
{
	if (!Visible)
		SetVisible(true);
	Time = 0.0f;
}

// 0x004A41C0
void mcHudClock::SetFormat()
{
	Format.SetBox(0, 50, 0, 250);
	Format.SetAlign(txtFormat::RIGHT);
	Format.SetFixedWidth(false);
}

// 0x004A41F0
mcHudClockShared::mcHudClockShared() : RegularColor(0.0f, 0.7f, 0.4f, 0.8f)
{
	LoadOnce("clock");
}

// 0x004A4250
void mcHudClockShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("RegularColor", &RegularColor);
}

// 0x004A4280
mcHudClockSharedNumViewports::mcHudClockSharedNumViewports()
{
	MainScale = 1.0f;
}

// 0x004A42B0
mcHudClock::mcHudClock()
{
	Font = 0;
	Race = 0;
	SetFormat();
}

// 0x004A4370
mcHudClock::~mcHudClock()
{
	txtFreeFontTex(Font);
}

// 0x004A43E0
void mcHudClock::Draw()
{
	USES_UNICODE;
	if (!Visible)
		return;
	if (Race && !Race->Timed && Race->Type != 0 && Race->Type != 1 && Race->Type != 2 && Race->Type != 3) {
		mcPlayerProgress *progress = &Race->Players[Player];
		const mcHudClockSharedNumViewports *shared = SharedNumViewports.operator->();
		Time = RACESTATE->GetTime();
		if (progress->Finished)
			Time = progress->Time;
		int minutes = (int)(Time * (1.0f / 60.0f));
		int seconds = (int)Time % 60;
		int hundredths = (int)(Time * 100.0f) % 100;
		if (Time < 1.0e-8f) {
			minutes = 0;
			seconds = 0;
			hundredths = 0;
		} else if (minutes > 99) {
			minutes = 99;
			seconds = 59;
			hundredths = 99;
		}
		SetFormat();
		Format.SetFixedWidth(false);
		Format.SetAlign(txtFormat::CENTER);
		Format.Color = PackColor(Shared->RegularColor);
		Format.SetScale(shared->MainScale, shared->MainScale);
		Format.SetPosition(0, 0);
		char text[40];
		formatf(text, sizeof(text), "%i:%02i:%02i", minutes, seconds, hundredths);
		const wchar_t *wide = UNICODE_COPY(text);
		Font->Draw(X, Y, wide, &Format, false, 0);
	}
}

// 0x004A4830
void mcHudClockSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("MainScale", &MainScale);
}

// The copy that is not expanded of the inline function in text/fonttex.h; it is among the functions of another file, tagged here so that it is checked.
// 0x0044F940
// txtFontTex::Draw(int x, int y, const wchar_t *text, txtFormat *format, bool measureOnly, txtDrawBuffer *buffer)
