// The file name is ours.
#include "mchud/hudRankDisplay.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "mcgame/mcdata.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racer.h"
#include "mcgame/racedestroy.h"
#include "text/fonttex.h"
#include "text/stringdata.h"
#include "text/stringtable.h"


// 0x004A3A70
void hudRankDisplay::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "rank_display");
	char file[100];
	formatf(file, sizeof(file), "rank_display_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Race = RACEMGR->Race;
	Font = txtGetFontTex("crystalclear", false);
	Font->SetHalfPixel(true);
	NumRacers = -1;
	SetReady(true);
}

// 0x004A3B20
void hudRankDisplay::Reset()
{
	NumRacers = -1;
}

// 0x004A3B30
void hudRankDisplay::SetFormat()
{
	Format.SetBox(0, 200, 0, 140);
	Format.SetAlign(txtFormat::RIGHT);
	Format.SetFixedWidth(false);
}

// 0x004A3B60
void hudRankDisplay::PositionChanged()
{
	SetFormat();
}

// 0x004A3B70
hudRankDisplayShared::hudRankDisplayShared() : RegularColor(0.5f, 0.5f, 0.5f, 0.8f), HighlightColor(0.3f, 0.3f, 0.3f, 0.8f)
{
	LoadOnce("rankdisplay");
}

// 0x004A3BE0
void hudRankDisplayShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("RegularColor", &RegularColor);
	parser.AddValue("HighlightColor", &HighlightColor);
}

// 0x004A3C20
hudRankDisplaySharedNumViewports::hudRankDisplaySharedNumViewports()
{
	DescScale = 0.5f;
	MainScale = 1.0f;
}

// 0x004A3C50
void hudRankDisplaySharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("DescScale", &DescScale);
	parser.AddValue("MainScale", &MainScale);
}

// 0x004A3C90
hudRankDisplay::hudRankDisplay()
{
	Font = 0;
	Race = 0;
	SetFormat();
}

// 0x004A3D50
hudRankDisplay::~hudRankDisplay()
{
	txtFreeFontTex(Font);
}

// 0x004A3DC0
void hudRankDisplay::Draw()
{
	USES_UNICODE;
	if (!Visible)
		return;
	if (Race && Race->Type != 0 && Race->Type != 1 && Race->Type != 2 && Race->Type != 3) {
		const hudRankDisplaySharedNumViewports *shared = SharedNumViewports.operator->();
		if (CurrentRace.Unknown159) {
			int i;
			for (i = 0, NumRacers = 0; i < CurrentRace.NumPlayers; i++) {
				if (PLAYERMGR->IsValid(i) || Race->Players[i].Finished)
					NumRacers++;
			}
		} else if (NumRacers < 0)
			NumRacers = RACERS->Count;
		int type = Race->Type;
		if (IsCheckpointRace(type)) {
			mcPlayerProgress *progress = &Race->Players[Player];
			if (NumRacers != 1) {
				Format.SetScale(shared->DescScale, shared->DescScale);
				Format.SetPosition(0, 0);
				Format.Color = PackColor(Shared->RegularColor);
				const wchar_t *title = STRINGTABLE.Get("Position")->Text;
				Font->Draw(X, Y, title, &Format, false, 0);
				int width = 0;
				int height = 0;
				Font->Measure(width, height, title, 1.0f, 1.0f, &Format);
				Format.SetScale(shared->MainScale, shared->MainScale);
				Format.SetPosition(0, 0);
				char text[30];
				formatf(text, sizeof(text), "%d/%d", progress->Place, NumRacers);
				const wchar_t *wide = UNICODE_COPY(text);
				Font->Draw(X, Y + height, wide, &Format, false, 0);
			}
		} else if (Race->Type == mcRaceConfig::TYPE_DESTROY && NumRacers != 1) {
			Format.SetScale(shared->DescScale, shared->DescScale);
			Format.SetPosition(0, 0);
			Format.Color = PackColor(Shared->RegularColor);
			const wchar_t *title = STRINGTABLE.Get("HE_Num_Destroyed")->Text;
			Font->Draw(X, Y, title, &Format, false, 0);
			int width = 0;
			int height = 0;
			Font->Measure(width, height, title, 1.0f, 1.0f, &Format);
			Format.SetScale(shared->MainScale, shared->MainScale);
			Format.SetPosition(0, 0);
			char text[30];
			formatf(text, sizeof(text), "%d/%d", ((mcRaceDestroy *)Race)->GetNumDestroyed(), NumRacers - 1);
			const wchar_t *wide = UNICODE_COPY(text);
			Font->Draw(X, Y + height, wide, &Format, false, 0);
		}
	}
}
