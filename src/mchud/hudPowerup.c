// The file name is ours.
#include "mchud/hudPowerup.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "mcgame/carpickups.h"
#include "mcgame/playermgr.h"
#include "mcgame/powerupgfx.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"


// 0x0049F160
void hudPowerup::Init(int player, hudHud *hud, int anchor)
{
	hudElement::Init(player, hud, anchor, "powerup");
	Pickups = GetPlayer(player)->GetCar()->Pickups;
	SetReady(true);
}

// 0x0049F380
void hudPowerup::UpdateActivePosition()
{
	if (Hud) {
		Hud->GetAnchor(Anchor, ActiveX, ActiveY);
		ActiveX += ActiveOffsetX;
		ActiveY += ActiveOffsetY;
	} else {
		ActiveX = ActiveOffsetX;
		ActiveY = ActiveOffsetY;
	}
}

// 0x0049F3D0
void hudPowerup::FileIO(datParser &parser)
{
	hudElement::FileIO(parser);
	parser.AddValue("ScreenSize", &ScreenSize);
	parser.AddValue("ActivePosX", &ActiveOffsetX);
	parser.AddValue("ActivePosY", &ActiveOffsetY);
}

// 0x0049F430
void hudPowerup::AfterLoad()
{
	hudElement::AfterLoad();
	UpdateActivePosition();
}

// 0x0049F440
hudPowerupShared::hudPowerupShared() : RegularColor(1.0f, 1.0f, 1.0f, 1.0f), InvertedColor(1.0f, 1.0f, 1.0f, 1.0f)
{
	LoadOnce("powerup");
}

// 0x0049F4A0
void hudPowerupShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("RegularColor", &RegularColor);
	parser.AddValue("InvertedColor", &InvertedColor);
}

// 0x0049F4E0
hudPowerup::hudPowerup()
{
	Pickups = 0;
	Opacity = 0.0f;
	ActiveOpacity = 0.0f;
	Powerup = 0;
	ActivePowerup = 0;
	ActiveX = 0;
	ActiveY = 0;
	ActiveOffsetX = 0;
	ActiveOffsetY = 0;
	ScreenSize = 32;
}

// 0x0049F560
hudPowerup::~hudPowerup()
{
}

// 0x0049F5A0
void hudPowerup::PositionChanged()
{
	UpdateActivePosition();
}

// 0x0049F1A0
void hudPowerup::Draw()
{
	if (!Visible)
		return;
	const hudPowerupShared *shared = Shared.operator->();
	bool fadingOut = false;
	int powerup = Pickups->Powerup;
	int activePowerup = Pickups->GetActivePowerup();
	if (powerup == mcCarPickups::NoPowerup) {
		if (Opacity > 0.0f) {
			Opacity -= RACESTATE->GetSeconds();
			if (Opacity > 0.0f) {
				powerup = Powerup;
				fadingOut = true;
			} else
				Opacity = 0.0f;
		}
	} else {
		Opacity += RACESTATE->GetSeconds();
		if (Opacity > 1.0f)
			Opacity = 1.0f;
	}
	if (powerup != mcCarPickups::NoPowerup) {
		Vector4 color;
		color.Set(shared->RegularColor);
		color.w *= Opacity;
		Powerup = powerup;
		FUN_00529ae0(X, Y, ScreenSize, powerup, color);
	}

	if (activePowerup == mcCarPickups::NoPowerup) {
		if (ActiveOpacity > 0.0f) {
			ActiveOpacity -= RACESTATE->GetSeconds();
			if (ActiveOpacity > 0.0f)
				activePowerup = ActivePowerup;
			else
				ActiveOpacity = 0.0f;
		}
	} else {
		ActiveOpacity += RACESTATE->GetSeconds();
		if (ActiveOpacity > 1.0f)
			ActiveOpacity = 1.0f;
	}
	if (activePowerup != mcCarPickups::NoPowerup) {
		Vector4 color;
		color.Set(shared->InvertedColor);
		color.w *= ActiveOpacity;
		ActivePowerup = activePowerup;
		int x, y;
		if (fadingOut && powerup == activePowerup) {
			// It moves from one place to the other.
			x = (int)((X - ActiveX) * Opacity + ActiveX);
			y = (int)((Y - ActiveY) * Opacity + ActiveY);
		} else {
			x = ActiveX;
			y = ActiveY;
		}
		FUN_00529ae0(x, y, ScreenSize, activePowerup, color);
	}
}
