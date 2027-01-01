// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDRANKDISPLAY_H
#define MCHUD_HUDRANKDISPLAY_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "text/format.h"
#include "vector/vector4.h"

class mcRaceBase;
class txtFontTex;

class hudRankDisplayShared : public hudShared {
public:
	hudRankDisplayShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudRankDisplayShared"; }

	Vector4 RegularColor;                // +0x10
	Vector4 HighlightColor;              // +0x20
};

// Read again for each number of players on the screen.
class hudRankDisplaySharedNumViewports : public hudShared {
public:
	hudRankDisplaySharedNumViewports();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudRankDisplaySharedNumViewports"; }

	float DescScale;                     // +0x10
	float MainScale;                     // +0x14
};

// The place in the race.
class hudRankDisplay : public hudElement {
public:
	hudRankDisplay();
	~hudRankDisplay();

	virtual const char *GetClassName() { return "hudRankDisplay"; }
	virtual void FileIO(datParser &parser) { hudElement::FileIO(parser); }
	virtual void Draw();
	virtual void Reset();
	virtual void PositionChanged();
	virtual void Init(int player, hudHud *hud, int anchor);

private:
	void SetFormat();

	DataSingleton<hudRankDisplayShared> Shared;        // +0x30
	DataSingleton<hudRankDisplaySharedNumViewports> SharedNumViewports; // +0x31
	txtFormat Format;                    // +0x34
	txtFontTex *Font;                    // +0x74
	int NumRacers;                       // +0x78, less than 0 before the first draw
	mcRaceBase *Race;                    // +0x7C
};

#endif
