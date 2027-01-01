// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDCLOCK_H
#define MCHUD_HUDCLOCK_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "text/format.h"
#include "vector/vector4.h"

class mcRaceBase;
class txtFontTex;

class mcHudClockShared : public hudShared {
public:
	mcHudClockShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcHudClockShared"; }

	Vector4 RegularColor;                // +0x10
};

// Read again for each number of players on the screen.
class mcHudClockSharedNumViewports : public hudShared {
public:
	mcHudClockSharedNumViewports();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcHudClockSharedNumViewports"; }

	float MainScale;                     // +0x10
};

// The time since the start.
class mcHudClock : public hudElement {
public:
	mcHudClock();
	~mcHudClock();

	virtual const char *GetClassName() { return "mcHudClock"; }
	virtual void FileIO(datParser &parser) { hudElement::FileIO(parser); }
	virtual void Draw();
	virtual void Reset();
	virtual void Init(int player, hudHud *hud, int anchor);

private:
	void SetFormat();

	DataSingleton<mcHudClockShared> Shared;            // +0x30
	DataSingleton<mcHudClockSharedNumViewports> SharedNumViewports; // +0x31
	txtFormat Format;                    // +0x34
	txtFontTex *Font;                    // +0x74
	mcRaceBase *Race;                    // +0x78
	float Time;                          // +0x7C
};

#endif
