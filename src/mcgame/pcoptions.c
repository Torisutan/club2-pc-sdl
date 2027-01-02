#include "mcgame/pcoptions.h"
#include "core/file.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "mcgame/mcdata.h"
#include "mcgame/userdata.h"
#include "text/language.h"

#include <string.h>


mcPCOptions PCOptions;                                   // 0x006C3250

// LINK merged several of the short functions with those of other files.
// 0x0053B340
const char *mcPCOptions::GetAudioDriver() const
{
	return AudioDriver;
}

// 0x004DBAC0
int mcPCOptions::GetScreenWidth() const
{
	return ScreenWidth;
}

// 0x0055E960
int mcPCOptions::GetScreenHeight() const
{
	return ScreenHeight;
}

// 0x0053B350
int mcPCOptions::GetScreenDepth() const
{
	return ScreenDepth;
}

// 0x0055E970
int mcPCOptions::GetDrawDistance() const
{
	return DrawDistance;
}

// 0x005AEBD0
int mcPCOptions::GetEnvironmentMapping() const
{
	return EnvironmentMapping;
}

// 0x0053B360
int mcPCOptions::GetInputDevice() const
{
	return InputDevice;
}

// 0x0053B370
int mcPCOptions::GetInputDevice2() const
{
	return InputDevice2;
}

// 0x0053B380
int mcPCOptions::GetReflections() const
{
	return Reflections;
}

// 0x0055E950
int mcPCOptions::GetShadows() const
{
	return Shadows;
}

// 0x0053B390
int mcPCOptions::GetFullScreenEffects() const
{
	return FullScreenEffects;
}

// 0x0053B3A0
bool mcPCOptions::Save()
{
	coreFileMethods *methods = CurrentFileMethods;
	CurrentFileMethods = &coreFileStandard;
	Stream *file = ASSETP->Create(GetUserdataFolder(), "options", "cfg", false);
	CurrentFileMethods = methods;
	if (!file)
		return false;

	datTokenizer tokenizer("options", file);
	tokenizer.PutStr("AudioDriver: %s\n", GetAudioDriver());
	tokenizer.PutStr("ScreenWidth: %d\n", GetScreenWidth());
	tokenizer.PutStr("ScreenHeight: %d\n", GetScreenHeight());
	tokenizer.PutStr("ScreenDepth: %d\n", GetScreenDepth());
	tokenizer.PutStr("DrawDistance: %d\n", GetDrawDistance());
	tokenizer.PutStr("EnvironmentMapping: %d\n", GetEnvironmentMapping());
	tokenizer.PutStr("Reflections: %d\n", GetReflections());
	tokenizer.PutStr("Shadows: %d\n", GetShadows());
	tokenizer.PutStr("FullScreenEffects: %d\n", GetFullScreenEffects());
	const char *language = txtLanguage::GetCode(Language);
	if (language)
		tokenizer.PutStr("Language: %s\n", language);
	tokenizer.PutStr("InputDevice: %d %d\n", GetInputDevice(), GetInputDevice2());
	SetChanged(false);
	file->Close();
	return true;
}

// 0x0053B540
void mcPCOptions::SaveChanges()
{
	if (Changed)
		Save();
}

// 0x0053B550
void mcPCOptions::SetAudioDriver(const char *name)
{
	strncpy(AudioDriver, name, sizeof(AudioDriver));
	AudioDriver[sizeof(AudioDriver) - 1] = 0;
	AudioDriverChanged = true;
	SetChanged(true);
}

// 0x0053B580
void mcPCOptions::SetScreenWidth(int width)
{
	if (ScreenWidth != width) {
		ScreenWidth = width;
		SetChanged(true);
	}
}

// 0x0053B5A0
void mcPCOptions::SetScreenHeight(int height)
{
	if (ScreenHeight != height) {
		ScreenHeight = height;
		SetChanged(true);
	}
}

// 0x0053B5C0
void mcPCOptions::SetScreenDepth(int depth)
{
	if (ScreenDepth != depth) {
		ScreenDepth = depth;
		SetChanged(true);
	}
}

// 0x0053B5E0
void mcPCOptions::SetDrawDistance(int distance)
{
	if (DrawDistance != distance) {
		DrawDistance = distance;
		SetChanged(true);
	}
}

// 0x0053B600
void mcPCOptions::SetInputDevice(int device, int device2)
{
	if (InputDevice != device || InputDevice2 != device2) {
		InputDevice = device;
		InputDevice2 = device2;
		SetChanged(true);
	}
}

// 0x0053B630
void mcPCOptions::SetEnvironmentMapping(int on)
{
	if (EnvironmentMapping != on) {
		EnvironmentMapping = on;
		SetChanged(true);
	}
}

// 0x0053B650
void mcPCOptions::SetReflections(int on)
{
	if (Reflections != on) {
		Reflections = on;
		SetChanged(true);
	}
}

// 0x0053B670
void mcPCOptions::SetShadows(int on)
{
	if (Shadows != on) {
		Shadows = on;
		SetChanged(true);
	}
}

// 0x0053B690
void mcPCOptions::SetFullScreenEffects(int on)
{
	if (FullScreenEffects != on) {
		FullScreenEffects = on;
		SetChanged(true);
	}
}

// 0x0053B6B0
void mcPCOptions::SetLanguage(int language)
{
	Language = language;
	LanguageID = language;
	SetChanged(true);
}

// 0x0053B6D0
bool mcPCOptions::Load()
{
	coreFileMethods *methods = CurrentFileMethods;
	CurrentFileMethods = &coreFileStandard;
	Stream *file = ASSETP->Open(GetUserdataFolder(), "options", "cfg", false, true);
	if (!file)
		file = ASSETP->Open("userdata\\default.cfg", "", false, true);
	CurrentFileMethods = methods;
	if (!file)
		return false;

	datTokenizer tokenizer("options", file);
	char line[256];
	if (tokenizer.CheckToken("AudioDriver:") && tokenizer.GetLine(line, sizeof(line) - 1) > 0) {
		line[sizeof(line) - 1] = 0;
		SetAudioDriver(line);
	}
	if (tokenizer.CheckToken("ScreenWidth:"))
		SetScreenWidth(tokenizer.GetInt());
	if (tokenizer.CheckToken("ScreenHeight:"))
		SetScreenHeight(tokenizer.GetInt());
	if (tokenizer.CheckToken("ScreenDepth:"))
		SetScreenDepth(tokenizer.GetInt());
	if (tokenizer.CheckToken("DrawDistance:"))
		SetDrawDistance(tokenizer.GetInt());
	if (tokenizer.CheckToken("EnvironmentMapping:"))
		SetEnvironmentMapping(tokenizer.GetInt());
	if (tokenizer.CheckToken("Reflections:"))
		SetReflections(tokenizer.GetInt());
	if (tokenizer.CheckToken("Shadows:"))
		SetShadows(tokenizer.GetInt());
	if (tokenizer.CheckToken("FullScreenEffects:"))
		SetFullScreenEffects(tokenizer.GetInt());
	if (tokenizer.CheckToken("Language:") && tokenizer.GetLine(line, sizeof(line) - 1) > 0) {
		line[sizeof(line) - 1] = 0;
		int language = txtLanguage::Find(line);
		if (language != -1)
			SetLanguage(language);
	}
	if (tokenizer.CheckToken("InputDevice:")) {
		int device = tokenizer.GetInt();
		int device2 = tokenizer.GetInt();
		SetInputDevice(device, device2);
	}
	SetChanged(false);
	file->Close();
	return true;
}

// 0x0053B960
void mcPCOptions::SetDefaults()
{
	Unknown00 = 0;
	SetAudioDriver("Miles Fast 2D Positional Audio");
	SetScreenWidth(640);
	SetScreenHeight(480);
	SetScreenDepth(32);
	SetDrawDistance(500);
	SetEnvironmentMapping(1);
	SetReflections(1);
	SetShadows(1);
	SetFullScreenEffects(1);
	Language = 0;
}

// 0x0053B9C0
mcPCOptions::mcPCOptions()
{
	Changed = false;
	AudioDriverChanged = false;
	SetDefaults();
}

// 0x0049C490
void mcPCOptions::SetChanged(bool changed)
{
	Changed = changed;
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void mcPCOptions::Init()
{
}
