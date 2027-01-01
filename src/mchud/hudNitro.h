// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDNITRO_H
#define MCHUD_HUDNITRO_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"

class gfxTexture;
class sndControl;

class hudNitroShared : public hudShared {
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

	hudNitroShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudNitroShared"; }

	TexData SinglePlayer;                // +0x10
	TexData MultiPlayer;                 // +0x30
};

// Read again for each number of players on the screen.
class hudNitroSharedNumViewports : public hudShared {
public:
	hudNitroSharedNumViewports();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudNitroSharedNumViewports"; }

	float Scaling;                       // +0x10
};

// The bottles of nitro.
class hudNitro : public hudElement {
public:
	hudNitro();
	~hudNitro();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudNitro"; }
	virtual void Draw();

	void Init(int player, hudHud *hud, int anchor);

private:
	signed char UsedHeight;              // +0x30, what is left of the bar of a bottle that was just used, less than 0 before the first draw
	signed char LastCount;               // +0x31, bottles on the screen
	DataSingleton<hudNitroShared> Shared;                  // +0x32
	DataSingleton<hudNitroSharedNumViewports> SharedNumViewports;                  // +0x33
	gfxTexture *Texture;                 // +0x34
	sndControl *Sound;                   // +0x38
	const hudNitroShared::TexData *Tex;  // +0x3C
	int Unknown40;                       // +0x40
};

#endif
