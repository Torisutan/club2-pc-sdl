// The file name is ours.
#include "mchud/hudElement.h"
#include "core/output.h"
#include "data/parser.h"
#include "mcgame/mcdata.h"
#include "mchud/hud.h"


// 0x0049E180
hudElement::hudElement()
{
	Player = 0;
	X = 0;
	Y = 0;
	Hud = 0;
	Anchor = hudHud::ANCHOR_NONE;
	OffsetX = 0;
	OffsetY = 0;
	Visible = false;
	Ready = false;
	NumViews = 1;
	NumViews = CurrentRace.NumViews;
}

// 0x0049E1D0
hudElement::~hudElement()
{
}

// 0x0049E1E0
void hudElement::Init(int player, hudHud *hud, int anchor, const char *name)
{
	Hud = hud;
	Anchor = anchor;
	Player = player;
	char file[100];
	formatf(file, sizeof(file), "%s_%d_player_game-player_%d", name, NumViews, CurrentRace.Players[player].View);
	SetName(file);
	Load();
}

// 0x0049E240
void hudElement::Init(int player, const char *name)
{
	Init(player, 0, hudHud::ANCHOR_NONE, name);
}

// 0x0049E270
void hudElement::SetReady(bool ready)
{
	Ready = ready;
}

// 0x0049E280
void hudElement::UpdatePosition()
{
	if (Hud) {
		Hud->GetAnchor(Anchor, X, Y);
		X += OffsetX;
		Y += OffsetY;
	} else {
		X = OffsetX;
		Y = OffsetY;
	}
	PositionChanged();
}

// 0x0049E2D0
void hudElement::FileIO(datParser &parser)
{
	parFileIO::FileIO(parser);
	parser.AddValue("PosX", &OffsetX);
	parser.AddValue("PosY", &OffsetY);
}

// 0x0049E310
void hudElement::AfterLoad()
{
	UpdatePosition();
}

// 0x005C3560
void hudElement::Update()
{
}

// LINK merged what follows with functions of other files.
// 0x0044D4C0
void hudElement::GetPosition(int &x, int &y)
{
	x = X;
	y = Y;
}

// 0x004A24E0
const char *hudElement::GetDirName()
{
	return hudHud::GetTuneDirName();
}
