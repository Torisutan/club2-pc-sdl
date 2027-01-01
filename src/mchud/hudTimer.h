// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDTIMER_H
#define MCHUD_HUDTIMER_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "text/format.h"
#include "vector/vector4.h"

class mcRaceBase;
class txtFontTex;

class mcHudTimerShared : public hudShared {
public:
	mcHudTimerShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcHudTimerShared"; }

	Vector4 RegularColor;                // +0x10
	Vector4 RunningOutOfTimeColor;       // +0x20
	Vector4 ExtraTimeColor;              // +0x30
	float LowerHighlightThreshold;       // +0x40, in seconds
	float UpperHighlightThreshold;       // +0x44
	float ExtraTimeFadeOutStart;         // +0x48
	float ExtraTimeFadeOutDone;          // +0x4C
};

// Read again for each number of players on the screen.
class mcHudTimerSharedNumViewports : public hudShared {
public:
	mcHudTimerSharedNumViewports();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcHudTimerSharedNumViewports"; }

	float MainScale;                     // +0x10
};

// The time that is left.
class mcHudTimer : public hudElement {
public:
	mcHudTimer();
	~mcHudTimer();

	virtual const char *GetClassName() { return "mcHudTimer"; }
	virtual void FileIO(datParser &parser) { hudElement::FileIO(parser); }
	virtual void Draw();
	virtual void Reset();
	virtual void PositionChanged();
	virtual void Init(int player, hudHud *hud, int anchor);

private:
	void SetFormat();

	DataSingleton<mcHudTimerShared> Shared;            // +0x30
	DataSingleton<mcHudTimerSharedNumViewports> SharedNumViewports; // +0x31
	txtFormat Format;                    // +0x34
	txtFontTex *Font;                    // +0x74
	bool ExtraTime;                      // +0x78, there was some a moment ago
	float ExtraTimeAge;                  // +0x7C
	mcRaceBase *Race;                    // +0x80
};

#endif
