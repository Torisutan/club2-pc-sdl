// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDPOWERUP_H
#define MCHUD_HUDPOWERUP_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "vector/vector4.h"

class mcCarPickups;

class hudPowerupShared : public hudShared {
public:
	hudPowerupShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudPowerupShared"; }

	Vector4 RegularColor;                // +0x10
	Vector4 InvertedColor;               // +0x20
};

// The power-up that the player can use, and the one that is in use.
class hudPowerup : public hudElement {
public:
	hudPowerup();
	~hudPowerup();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual const char *GetClassName() { return "hudPowerup"; }
	virtual void Draw();
	virtual void PositionChanged();

	void Init(int player, hudHud *hud, int anchor);

private:
	void UpdateActivePosition();

	DataSingleton<hudPowerupShared> Shared;                // +0x30
	mcCarPickups *Pickups;               // +0x34
	int ScreenSize;                      // +0x38
	float Opacity;                       // +0x3C
	float ActiveOpacity;                 // +0x40
	int Powerup;                         // +0x44, the last one
	int ActivePowerup;                   // +0x48
	int ActiveX;                         // +0x4C
	int ActiveY;                         // +0x50
	int ActiveOffsetX;                   // +0x54
	int ActiveOffsetY;                   // +0x58
};

#endif
