#include "mchud/hud.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "mcgame/mcdata.h"
#include "mcgame/racestate.h"
#include "mchud/hudArrow.h"
#include "mchud/hudChat.h"
#include "mchud/hudClock.h"
#include "mchud/hudDamage.h"
#include "mchud/hudDropCounter.h"
#include "mchud/hudFlag.h"
#include "mchud/hudGear.h"
#include "mchud/hudLapCounter.h"
#include "mchud/hudMap.h"
#include "mchud/hudNitro.h"
#include "mchud/hudPowerup.h"
#include "mchud/hudRankDisplay.h"
#include "mchud/hudRearViewMirror.h"
#include "mchud/hudSpeedometer.h"
#include "mchud/hudSSTurbo.h"
#include "mchud/hudTachometer.h"
#include "mchud/hudTimer.h"
#include "mchud/splash.h"
#include "vector/mathutil.h"


const char *hudHud::AnchorNames[NumAnchors] = {
	"speedometer", "localMap", "globalMap", "rearviewMirror", "leftStatsGrp", "rightStatsGrp", "chat", "notify", "origin"
};

// 0x004993A0
hudHud::~hudHud()
{
	delete Arrow;
	delete LocalMap;
	delete GlobalMap;
	delete RearViewMirror;
	delete Speedometer;
	delete Tachometer;
	delete Gear;
	delete Damage;
	delete SSTurbo;
	delete Nitro;
	delete Timer;
	delete Clock;
	delete Splash;
	delete RankDisplay;
	delete LapCounter;
	delete DropCounter;
	delete Powerup;
	delete Flag;
	delete Chat;
}

// 0x004994C0
void hudHud::Init(int player)
{
	Player = player;
	char file[100];
	formatf(file, sizeof(file), "hud_%d_player_game-player_%d", CurrentRace.NumViews, CurrentRace.Players[player].View);
	SetName(file);
	Load();
	Arrow->Init(player);
	LocalMap->Init(player, this, ANCHOR_LOCAL_MAP);
	GlobalMap->Init(player, this, ANCHOR_GLOBAL_MAP);
	RearViewMirror->Init(player, this, ANCHOR_REAR_VIEW_MIRROR);
	Speedometer->Init(player, this, ANCHOR_SPEEDOMETER);
	Gear->Init(player, this, ANCHOR_SPEEDOMETER);
	Damage->Init(player, this, ANCHOR_SPEEDOMETER);
	SSTurbo->Init(player, this, ANCHOR_SPEEDOMETER);
	Nitro->Init(player, this, ANCHOR_SPEEDOMETER);
	Timer->Init(player, this, ANCHOR_LEFT_STATS);
	Clock->Init(player, this, ANCHOR_LEFT_STATS);
	Tachometer->Init(player, this, ANCHOR_SPEEDOMETER);
	Splash->Init(player);
	RankDisplay->Init(player, this, ANCHOR_LEFT_STATS);
	LapCounter->Init(player, this, ANCHOR_RIGHT_STATS);
	DropCounter->Init(player, this, ANCHOR_RIGHT_STATS);
	Powerup->Init(player, this, ANCHOR_LOCAL_MAP);
	Flag->Init(player, this, ANCHOR_LOCAL_MAP);
	Chat->Init(player, this, ANCHOR_CHAT);
}

// 0x004995F0
void hudHud::Update()
{
	Chat->Update();
	Damage->Update();
	RearViewMirror->Update();
	SSTurbo->Update();
	Nitro->Update();
	Timer->Update();
	Clock->Update();
	RankDisplay->Update();
	LapCounter->Update();
	DropCounter->Update();
	Tachometer->Update();
	Gear->Update();
	Speedometer->Update();
	Powerup->Update();
	Flag->Update();
	LocalMap->Update();
	GlobalMap->Update();
}

// 0x00499680
void hudHud::Draw()
{
	if (!Visible)
		return;
	int type = CurrentRace.RaceType;
	if (GAMESTATE->State != mcGameStateBase::STATE_REPLAY && !GAMESTATE->SimulationPaused && RACESTATE->State != mcRaceState::STATE_RACE_OVER) {
		if (RACESTATE->State == mcRaceState::STATE_RESULTS && !CurrentRace.Unknown159) {
			if (GameMode == MODE_1 || GameMode == MODE_CAREER || type == mcRaceConfig::TYPE_CTF || type == mcRaceConfig::TYPE_DETONATE)
				Splash->Draw();
			return;
		}
		gfxRenderState::Default();
		Arrow->Draw();
		Damage->Draw();
		RearViewMirror->Draw();
		SSTurbo->Draw();
		Nitro->Draw();
		Timer->Draw();
		Clock->Draw();
		RankDisplay->Draw();
		LapCounter->Draw();
		DropCounter->Draw();
		Tachometer->Draw();
		Gear->Draw();
		Speedometer->Draw();
		Powerup->Draw();
		Flag->Draw();
		LocalMap->Draw();
		if (GAMESTATE->State != mcGameStateBase::STATE_REPLAY)
			Splash->Draw();
		GlobalMap->Draw();
		if (CurrentRace.Unknown159) {
			gfxRenderState::Default();
			Chat->Draw();
		}
	} else if (CurrentRace.Unknown159)
		Chat->Draw();
}

// 0x004997C0
void hudHud::Reset()
{
	Splash->Reset();
	Tachometer->Reset();
	Speedometer->Reset();
	Gear->Reset();
	Damage->Reset();
	Powerup->Reset();
	Flag->Reset();
	Chat->Reset();
	LocalMap->Reset();
	GlobalMap->Reset();
	RearViewMirror->Reset();
	SSTurbo->Reset();
	Nitro->Reset();
	Timer->Reset();
	Clock->Reset();
	RankDisplay->Reset();
	LapCounter->Reset();
	DropCounter->Reset();
}

// 0x00499860
void hudHud::SetElementsVisible(bool visible)
{
	Arrow->SetVisible(visible);
	Tachometer->SetVisible(visible);
	Speedometer->SetVisible(visible);
	Gear->SetVisible(visible);
	Damage->SetVisible(visible);
	Powerup->SetVisible(visible);
	Flag->SetVisible(visible);
	Chat->SetVisible(visible);
	LocalMap->SetVisible(visible);
	RearViewMirror->SetVisible(visible);
	SSTurbo->SetVisible(visible);
	Nitro->SetVisible(visible);
	Timer->SetVisible(visible);
	Clock->SetVisible(visible);
	RankDisplay->SetVisible(visible);
	LapCounter->SetVisible(visible);
	DropCounter->SetVisible(visible);
}

// 0x00499910
void hudHud::SetChatActive(bool active)
{
	Chat->SetActive(active);
	ChatActive = active;
}

// 0x00499930
bool hudHud::IsChatActive()
{
	return Chat->IsActive();
}

// 0x00499940
const char *hudHud::GetTuneDirName()
{
	if (gfxPipeline::m_iWidth > 1024 && gfxPipeline::m_iHeight > 768)
		return "tune/hud/dynamic-hires";
	return "tune/hud/dynamic";
}

// LINK merged this with the same function of the elements.
// 0x004A24E0
const char *hudHud::GetDirName()
{
	return GetTuneDirName();
}

// 0x00499970
hudHud::Side::Side()
{
	RelativePosition = 0.0f;
	MinDistance = 0;
	MaxDistance = 2000;
}

// 0x00499990
int hudHud::Side::GetPosition(int first, int last)
{
	int size = last - first;
	int position = Min(Max(MinDistance, (int)(size * RelativePosition)), size - MinDistance);
	if (RelativePosition < 0.5f) {
		if (position < MaxDistance)
			return position + first;
		return MaxDistance + first;
	}
	if (position > size - MaxDistance)
		return position + first;
	return size - MaxDistance + first;
}

// 0x00499A00
void hudHud::Side::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.RelativePosBetweenTwoSides", name);
	parser.AddValue(value, &RelativePosition);
	formatf(value, sizeof(value), "%s.MinDistToSide", name);
	parser.AddValue(value, &MinDistance);
	formatf(value, sizeof(value), "%s.MaxDistToCloserSide", name);
	parser.AddValue(value, &MaxDistance);
}

// 0x00499AB0
int hudHud::AnchorPoint::GetX(int left, int right)
{
	return X.GetPosition(left, right);
}

// 0x00499AC0
int hudHud::AnchorPoint::GetY(int top, int bottom)
{
	return Y.GetPosition(top, bottom);
}

// 0x00499AD0
void hudHud::AnchorPoint::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.X", name);
	X.FileIO(parser, value);
	formatf(value, sizeof(value), "%s.Y", name);
	Y.FileIO(parser, value);
}

// Two views are above each other, three or four are in the corners of the screen.
// 0x00499B60
void hudHud::GetAnchor(int anchor, int &x, int &y)
{
	int width = gfxPipeline::m_iWidth;
	int height = gfxPipeline::m_iHeight;
	int view = CurrentRace.Players[Player].View;
	int numViews = CurrentRace.NumViews;
	int top = view == 0 || (view == 1 && numViews > 2) ? 0 : height / 2;
	int bottom = (view == 0 && numViews == 1) || (view == 1 && numViews == 2) || view == 2 || view == 3 ? height : height / 2;
	int left = view == 0 || (view == 1 && numViews == 2) || view == 2 ? 0 : width / 2;
	int right = (view == 0 && numViews == 1) || view == 1 || view == 3 ? width : width / 2;
	x = Anchors[anchor].GetX(left, right);
	y = Anchors[anchor].GetY(top, bottom);
}

// 0x00499C50
void hudHud::FileIO(datParser &parser)
{
	for (int i = 0; i < NumAnchors; i++) {
		char name[100];
		formatf(name, sizeof(name), "anchor.%s.", AnchorNames[i]);
		Anchors[i].FileIO(parser, name);
	}
}

// 0x00499CA0
hudHud::hudHud()
	: Arrow(0), LocalMap(0), GlobalMap(0), RearViewMirror(0), Speedometer(0), Tachometer(0), Gear(0), Damage(0), SSTurbo(0), Nitro(0),
	  Timer(0), Clock(0), Splash(0), RankDisplay(0), LapCounter(0), DropCounter(0), Powerup(0), Flag(0), Chat(0),
	  Player(0)
{
#line 59
	Arrow = NEW hudArrow;
	LocalMap = NEW hudMapLocal;
	GlobalMap = NEW hudMapGlobal;
	RearViewMirror = NEW hudRearViewMirror;
	Speedometer = NEW hudSpeedometer;
	Tachometer = NEW hudTachometer;
	Gear = NEW hudGear;
	Damage = NEW hudDamage;
	SSTurbo = NEW hudSSTurbo;
	Nitro = NEW hudNitro;
	Timer = NEW mcHudTimer;
	Clock = NEW mcHudClock;
	Splash = NEW hudSplashMgr;
	RankDisplay = NEW hudRankDisplay;
	LapCounter = NEW hudLapCounter;
	DropCounter = NEW hudDropCounter;
	Powerup = NEW hudPowerup;
	Flag = NEW hudFlag;
	Chat = NEW hudChat;
	ChatActive = false;
	Visible = true;
}

// 0x00499FD0
hudHud *hudHud::Create(int player)
{
#line 116
	hudHud *hud = NEW hudHud;
	hud->Init(player);
	hud->Arrow->SetVisible(true);
	hud->LocalMap->SetVisible(true);
	hud->RearViewMirror->SetVisible(true);
	hud->Speedometer->SetVisible(true);
	hud->Gear->SetVisible(true);
	hud->Damage->SetVisible(true);
	hud->SSTurbo->SetVisible(true);
	hud->Nitro->SetVisible(true);
	hud->Timer->SetVisible(true);
	hud->Clock->SetVisible(true);
	hud->Tachometer->SetVisible(true);
	hud->Splash->SetVisible(true);
	hud->RankDisplay->SetVisible(true);
	hud->LapCounter->SetVisible(true);
	hud->Powerup->SetVisible(true);
	hud->Flag->SetVisible(true);
	hud->Chat->SetVisible(true);
	return hud;
}
