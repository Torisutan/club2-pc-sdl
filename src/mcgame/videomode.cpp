// Our file name: the exe has nothing here. The functions come after pcoptions.c and before progressmanager.c. All names but SafeBeginGfx are ours.
#include "core/output.h"
#include "data/args.h"
#include "gfx/pipeline.h"
#include "mcgame/mcdata.h"


// The modes of the consoles, as ResolutionNames has them.
enum {
	MODE_640x480, MODE_640x448, MODE_512x448, MODE_640x576, MODE_720x576, MODE_720x480, MODE_640x480P, MODE_720x480P, MODE_1280x720P
};
static int VideoMode = MODE_640x448;                     // 0x0066315C

// 0x0053B9E0
void InitVideoMode()
{
	int mode = MODE_640x480;
	if (datArgParser::Get("pc_480"))
		mode = MODE_720x480P;
	if (datArgParser::Get("pc_720"))
		mode = MODE_1280x720P;
	VideoMode = mode;
}

// 0x0053BA20
void gfxPipeline::SafeBeginGfx()
{
	switch (VideoMode) {
	case MODE_720x480P:
		SetRes(720, 480, 32, 32, false);
		break;
	case MODE_1280x720P:
		SetRes(1280, 720, 32, 32, false);
		break;
	default:
		SetRes(640, 480, 32, 32, false);
		break;
	}
}

// The mode of the pictures of the menu.
// 0x0053BA70
int GetMenuResolution()
{
	switch (VideoMode) {
	case MODE_512x448:
		return MODE_512x448;
	case MODE_720x576:
	case MODE_720x480:
	case MODE_720x480P:
	case MODE_1280x720P:
		return MODE_720x480;
	default:
		return MODE_640x480;
	}
}

// 0x0053BAB0
const char *GetResolutionName()
{
	return ResolutionNames[GetMenuResolution()];
}

// These do something on a console only. That they belong here is a guess; LINK merged them with functions of other files.
// 0x005C3560
void FUN_005c3560()
{
}

// 0x005C3560
void FUN_005c3560(int)
{
}

// 0x005C3560
void FUN_005c3560(int, float)
{
}

// 0x004AF3A0
int FUN_004af3a0()
{
	return 0;
}
