// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDFLAG_H
#define MCHUD_HUDFLAG_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "vector/vector4.h"

class gfxTexture;
class mcCarPickups;

class hudFlagShared : public hudShared {
public:
	// A part of the texture.
	struct Segment {
		Segment();

		void FileIO(datParser &parser, const char *name);

		int Width;
		int Height;
		int X;
		int Y;
	};

	hudFlagShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudFlagShared"; }

	Segment Flag;                        // +0x10
	Segment Detonator;                   // +0x20
	Vector4 RegularColor;                // +0x30
	Vector4 RedColor;                    // +0x40
	Vector4 BlueColor;                   // +0x50
};

// Shown while the player has the flag, or the detonator.
class hudFlag : public hudElement {
public:
	hudFlag();
	~hudFlag();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudFlag"; }
	virtual void Draw();

	void Init(int player, hudHud *hud, int anchor);

private:
	DataSingleton<hudFlagShared> Shared; // +0x30
	gfxTexture *Texture;                 // +0x34
	mcCarPickups *Pickups;               // +0x38
	float ScreenScale;                   // +0x3C
	float Opacity;                       // +0x40
	hudFlagShared::Segment *Segment;     // +0x44
};

#endif
