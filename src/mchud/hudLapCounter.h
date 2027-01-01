// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDLAPCOUNTER_H
#define MCHUD_HUDLAPCOUNTER_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "text/format.h"
#include "vector/vector4.h"

class mcRaceBase;
class txtFontTex;

class hudLapCounterShared : public hudShared {
public:
	hudLapCounterShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudLapCounterShared"; }

	Vector4 RegularColor;                // +0x10
};

// Read again for each number of players on the screen.
class hudLapCounterSharedNumViewports : public hudShared {
public:
	hudLapCounterSharedNumViewports();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudLapCounterSharedNumViewports"; }

	float DescScale;                     // +0x10
	float MainScale;                     // +0x14
};

// The number of the lap and its time.
class hudLapCounter : public hudElement {
public:
	hudLapCounter();
	~hudLapCounter();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual const char *GetClassName() { return "hudLapCounter"; }
	virtual void Draw();
	virtual void Reset();
	virtual void Update();
	virtual void PositionChanged();
	virtual void Init(int player, hudHud *hud, int anchor);

	int GetNumLaps() const { return NumLaps; }
	float GetBestTime() const { return BestTime; }
	virtual void ResetFormat();

private:
	void SetFormat();
	void UpdateSecondPosition();

	DataSingleton<hudLapCounterShared> Shared;         // +0x30
	DataSingleton<hudLapCounterSharedNumViewports> SharedNumViewports; // +0x31
	txtFormat Format;                    // +0x34
	txtFontTex *Font;                    // +0x74
	int NumLaps;                         // +0x78
	int Lap;                             // +0x7C, from 1
	int LastLap;                         // +0x80, of the last update
	int SecondX;                         // +0x84, of the time
	int SecondY;                         // +0x88
	int SecondOffsetX;                   // +0x8C
	int SecondOffsetY;                   // +0x90
	float LapTime;                       // +0x94
	float BestTime;                      // +0x98
	float LapStart;                      // +0x9C
	bool NewBest;                        // +0xA0
	mcRaceBase *Race;                    // +0xA4
};

#endif
