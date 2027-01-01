// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDDROPCOUNTER_H
#define MCHUD_HUDDROPCOUNTER_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "text/format.h"
#include "vector/vector4.h"

class mcRaceBase;
class txtFontTex;

class hudDropCounterShared : public hudShared {
public:
	hudDropCounterShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudDropCounterShared"; }

	Vector4 RegularColor;                // +0x10
};

// Read again for each number of players on the screen.
class hudDropCounterSharedNumViewports : public hudShared {
public:
	hudDropCounterSharedNumViewports();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudDropCounterSharedNumViewports"; }

	float DescScale;                     // +0x10
	float MainScale;                     // +0x14
};

// How many flags a player or team has brought in.
class hudDropCounter : public hudElement {
public:
	hudDropCounter();
	~hudDropCounter();

	virtual const char *GetClassName() { return "hudDropCounter"; }
	virtual void FileIO(datParser &parser) { hudElement::FileIO(parser); }
	virtual void Draw();
	virtual void Init(int player, hudHud *hud, int anchor);

private:
	void SetFormat();

	DataSingleton<hudDropCounterShared> Shared;        // +0x30
	DataSingleton<hudDropCounterSharedNumViewports> SharedNumViewports; // +0x31
	txtFormat Format;                    // +0x34
	txtFontTex *Font;                    // +0x74
	mcRaceBase *Race;                    // +0x78
};

#endif
