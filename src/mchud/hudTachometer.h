// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDTACHOMETER_H
#define MCHUD_HUDTACHOMETER_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"

class gfxTexture;
class gfxViewport;
class vehEngine;

class hudTachometerShared : public hudShared {
public:
	// The parts of the texture.
	struct TexData {
		TexData();

		void FileIO(datParser &parser, const char *name);

		int NeedleWidth;                 // +0x00
		int NeedleHeight;                // +0x04
		int NeedleX;                     // +0x08
		int NeedleY;                     // +0x0C
		int NeedleCenterX;               // +0x10
		int NeedleCenterY;               // +0x14
	};

	hudTachometerShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudDamageShared"; }

	TexData Tex;                         // +0x10
	int CenterX;                         // +0x28
	int CenterY;                         // +0x2C
	float ZeroRpmAngle;                  // +0x30, in degrees
	float MaxRpmAngle;                   // +0x34
};

// Read again for each number of players on the screen.
class hudTachometerSharedNumViewports : public hudShared {
public:
	hudTachometerSharedNumViewports();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudDamageSharedNumViewports"; }

	float Scaling;                       // +0x10
};

// The original returns the class names of the damage meter here, so the names of these three classes are ours.
class hudTachometer : public hudElement {
public:
	hudTachometer();
	~hudTachometer();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudDamage"; }
	virtual void Draw();

	void Init(int player, hudHud *hud, int anchor);

private:
	DataSingleton<hudTachometerShared> Shared;             // +0x30
	DataSingleton<hudTachometerSharedNumViewports> SharedNumViewports;             // +0x31
	gfxViewport *Viewport;               // +0x34
	gfxTexture *Dial;                    // +0x38
	gfxTexture *Texture;                 // +0x3C, with the needle
	vehEngine *Engine;                   // +0x40
};

#endif
