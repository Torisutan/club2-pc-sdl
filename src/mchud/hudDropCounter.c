// The file name is ours.
#include "mchud/hudDropCounter.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "mcgame/mcdata.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "text/fonttex.h"
#include "text/stringdata.h"
#include "text/stringtable.h"


// 0x004A2BF0
void hudDropCounter::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "drop_counter");
	char file[100];
	formatf(file, sizeof(file), "drop_counter_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Race = RACEMGR->Race;
	Font = txtGetFontTex("crystalclear", false);
	Font->SetHalfPixel(true);
	SetReady(true);
}

// 0x004A2CA0
void hudDropCounter::SetFormat()
{
	Format.SetBox(0, 300, 0, 200);
	Format.SetAlign(txtFormat::RIGHT);
	Format.SetFixedWidth(false);
}

// 0x004A2CD0
hudDropCounterShared::hudDropCounterShared() : RegularColor(0.5f, 0.5f, 0.5f, 0.8f)
{
	LoadOnce("dropcounter");
}

// 0x004A2D30
hudDropCounterSharedNumViewports::hudDropCounterSharedNumViewports()
{
	DescScale = 0.5f;
	MainScale = 1.0f;
}

// 0x004A2D60
hudDropCounter::hudDropCounter()
{
	Font = 0;
	Race = 0;
	SetFormat();
}

// 0x004A2E20
hudDropCounter::~hudDropCounter()
{
	txtFreeFontTex(Font);
}

// 0x004A4250
void hudDropCounterShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("RegularColor", &RegularColor);
}

// 0x004A3C50
void hudDropCounterSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("DescScale", &DescScale);
	parser.AddValue("MainScale", &MainScale);
}

// 0x004A2E90
void hudDropCounter::Draw()
{
	USES_UNICODE;
	if (Race->Type != 10 && Race->Type != 11)
		return;
	const hudDropCounterSharedNumViewports *shared = SharedNumViewports.operator->();
	mcPlayerProgress *progress = &Race->Players[Player];
	int drops;
	if (CurrentRace.Teams)
		drops = Race->Teams[PLAYERMGR->GetPlayer(Player)->Team].Drops;
	else
		drops = progress->Drops;
	const wchar_t *title = STRINGTABLE.Get("Drops")->Text;
	SetFormat();
	Format.Color = PackColor(Shared->RegularColor);
	Format.SetScale(shared->DescScale, shared->DescScale);
	Format.SetPosition(0, 0);
	Font->Draw(X, Y, title, 1.0f, 1.0f, &Format, false, 0);
	int width = 0;
	int height = 0;
	Font->Measure(width, height, title, 1.0f, 1.0f, &Format);
	char text[40];
	wchar_t wide[40];
	const wchar_t *number;
	if (Race->GetNumDrops()) {
		formatf(text, sizeof(text), "%d/%d", drops, Race->GetNumDrops());
		number = UNICODE_COPY(text);
	} else {
		wchar_t infinity[2] = { 0x221E, 0 };
		formatf(text, sizeof(text), "%d/", drops);
		WStringFormat(wide, UNICODE_COPY("%s%s"), UNICODE_COPY(text), infinity);
		number = wide;
	}
	Format.SetPosition(0, 0);
	Format.SetScale(shared->MainScale, shared->MainScale);
	Font->Draw(X, Y + height, number, 1.0f, 1.0f, &Format, false, 0);
}
