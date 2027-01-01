// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDGEAR_H
#define MCHUD_HUDGEAR_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "vector/vector4.h"

class gfxTexture;
class txtFontTex;
class vehEngine;

class hudGearShared : public hudShared {
public:
	// The parts of the texture.
	struct TexData {
		TexData();

		void FileIO(datParser &parser, const char *name);

		int RedLineWidth;                // +0x00
		int RedLineHeight;               // +0x04
		int RedLineX;                    // +0x08
		int RedLineY;                    // +0x0C
	};

	hudGearShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudGearShared"; }

	TexData Tex;                         // +0x10
	int TextOffsetX;                     // +0x20
	int TextOffsetY;                     // +0x24
	Vector4 RegularColor;                // +0x28
	Vector4 InvertedColor;               // +0x38, on the red line
};

// Read again for each number of players on the screen.
class hudGearSharedNumViewports : public hudShared {
public:
	hudGearSharedNumViewports();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudGearSharedNumViewports"; }

	float Scaling;                       // +0x10
};

// The gear, on a red background when it is time to change up.
class hudGear : public hudElement {
public:
	hudGear();
	~hudGear();

	virtual const char *GetClassName() { return "hudGear"; }
	virtual void Draw();

	void Init(int player, hudHud *hud, int anchor);

private:
	DataSingleton<hudGearShared> Shared; // +0x30
	DataSingleton<hudGearSharedNumViewports> SharedNumViewports;                   // +0x31
	txtFontTex *Font;                    // +0x34
	gfxTexture *Texture;                 // +0x38
	vehEngine *Engine;                   // +0x3C
	int Gear;                            // +0x40
};

#endif
