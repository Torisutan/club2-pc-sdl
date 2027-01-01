// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDSSTURBO_H
#define MCHUD_HUDSSTURBO_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "vector/vector4.h"

class gfxTexture;
class sndControl;

class hudSSTurboShared : public hudShared {
public:
	// The parts of the texture.
	struct TexData {
		TexData();

		void FileIO(datParser &parser, const char *name);

		int Width;                       // +0x00
		int Height;                      // +0x04
		int BackgroundX;                 // +0x08
		int BackgroundY;                 // +0x0C
		int BarX;                        // +0x10
		int BarY;                        // +0x14
		int BarBottom;                   // +0x18, distance to the bottom
		int BarHeight;                   // +0x1C
	};

	hudSSTurboShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudSSTurboShared"; }

	Vector4 RegularTurboColor;           // +0x10
	Vector4 HighlightTurboColor;         // +0x20
	Vector4 RegularBurnoutColor;         // +0x30
	Vector4 HighlightBurnoutColor;       // +0x40
	float LowerHighlightThreshold;       // +0x50
	float UpperHighlightThreshold;       // +0x54
	TexData SinglePlayer;                // +0x58
	TexData MultiPlayer;                 // +0x78
};

// Read again for each number of players on the screen.
class hudSSTurboSharedNumViewports : public hudShared {
public:
	hudSSTurboSharedNumViewports();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudSSTurboSharedNumViewports"; }

	float Scaling;                       // +0x10
};

// How much slipstream turbo there is, or how far the engine is wound up for a burnout.
class hudSSTurbo : public hudElement {
public:
	hudSSTurbo();
	~hudSSTurbo();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudSSTurbo"; }
	virtual void Draw();

	void Init(int player, hudHud *hud, int anchor);

private:
	DataSingleton<hudSSTurboShared> Shared;                // +0x30
	DataSingleton<hudSSTurboSharedNumViewports> SharedNumViewports;                // +0x31
	gfxTexture *Texture;                 // +0x34
	sndControl *MeterSound;              // +0x38
	sndControl *FullSound;               // +0x3C
	const hudSSTurboShared::TexData *Tex;                  // +0x40
	float BlinkAngle;                    // +0x44
	float LastTurbo;                     // +0x48
};

#endif
