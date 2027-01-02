// The file name is ours: the original is not known.
#include "mcgame/options.h"

#include <string.h>
#include "data/args.h"
#include "data/string.h"
#include "core/output.h"
#include "data/unicode.h"
#include "gfx/palmode.h"
#include "mcgame/mcdata.h"
#include "mcgame/playercamera.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "vector/mathutil.h"


mcOptions Options;                                       // 0x006C2C70

// The menu is linear, the ear is not.
static inline float Square(float a)
{
	return a * a;
}

// 0x0053DF40
void mcOptions::UpdateVolumes(bool changed)
{
	VolumesChanged = changed;
	for (int i = 0; i < 4; i++)
		Volumes[i] = Square(VolumeSettings[i]);
}

// 0x0053DF90
void mcOptions::SetChanged(bool changed)
{
	Changed = changed;
}

// 0x0053DFA0
mcOptionsData &mcOptionsData::Copy(const mcOptionsData &options)
{
	return *this = options;
}

// The nearest step of the menu.
// 0x0053DFC0
static float RoundVolume(float volume)
{
	volume = Clamp(volume, 0.0f, 1.0f);
	return (int)(volume * 10.0f + 0.5f) * 0.1f;
}

// 0x0053E010
void mcOptions::SetPlayerName(const char *name)
{
	if (strcmp(name, PlayerName)) {
		formatf(PlayerName, sizeof(PlayerName), "%s", name);
		SetChanged(true);
	}
}

// 0x0053E070
void mcOptions::SetUserName(const wchar_t *name)
{
	if (WStringCompare(name, UserName)) {
		WStringCopy(UserName, name);
		SetChanged(true);
	}
}

// 0x0053E0B0
void mcOptions::SetControllerConfig(int profile, int config)
{
	if (ControllerConfig[profile] != config) {
		ControllerConfig[profile] = config;
		SetChanged(true);
	}
}

// 0x0053E0D0
void mcOptions::SetVibration(int profile, int on)
{
	if (Vibration[profile] != on) {
		Vibration[profile] = on;
		SetChanged(true);
	}
}

// 0x0053E0F0
void mcOptions::SetCinematicCamera(int profile, int on)
{
	if (CinematicCamera[profile] != on) {
		CinematicCamera[profile] = on;
		SetChanged(true);
	}
}

// 0x0053E110
void mcOptions::SetMirror(int profile, int on)
{
	if (Mirror[profile] != on) {
		Mirror[profile] = on;
		SetChanged(true);
	}
}

// 0x0053E130
void mcOptions::SetCamera(int profile, int camera)
{
	if (Camera[profile] != camera) {
		Camera[profile] = camera;
		SetChanged(true);
	}
}

// 0x0053E150
void mcOptions::SetMapRotation(int profile, int rotation)
{
	if (MapRotation[profile] != rotation) {
		MapRotation[profile] = rotation;
		SetChanged(true);
	}
}

// 0x0053E170
void mcOptions::SetIconTransparency(int profile, int transparency)
{
	if (IconTransparency[profile] != transparency) {
		IconTransparency[profile] = transparency;
		SetChanged(true);
	}
}

// 0x0053E190
void mcOptions::SetSpeedometer(int profile, int speedometer)
{
	if (Speedometer[profile] != speedometer) {
		Speedometer[profile] = speedometer;
		SetChanged(true);
	}
}

// 0x0053E1B0
void mcOptions::SetSubtitles(bool on)
{
	if (Subtitles != on) {
		Subtitles = on;
		SetChanged(true);
	}
}

// 0x0053E1D0
void mcOptions::SetVolume(int option, float volume)
{
	float rounded = RoundVolume(volume);
	if (rounded != VolumeSettings[option]) {
		VolumeSettings[option] = rounded;
		UpdateVolumes(true);
		SetChanged(true);
	}
}

// 0x0053E210
void mcOptions::SetChatText(int index, const char *text)
{
	if (strcmp(text, ChatTexts[index])) {
		formatf(ChatTexts[index], sizeof(ChatTexts[index]), "%s", text);
		SetChanged(true);
	}
}

// 0x0053E280
void mcOptionsData::SetDefaults()
{
	USES_UNICODE;

	for (int profile = 0; profile < MaxProfiles; profile++) {
		ControllerConfig[profile] = 0;
		Vibration[profile] = 1;
		CinematicCamera[profile] = 1;
		Mirror[profile] = 2;
		Camera[profile] = mcPlayerCamera::CAMERA_CHASE2;
		MapRotation[profile] = 0;
		IconTransparency[profile] = 0;
		Speedometer[profile] = Sku != SKU_USA && Sku != SKU_EUROPE1 && LanguageID != txtLanguage::ENGLISH ? 1 : 0;
	}
	Unknown20[0] = 0.1f;
	Unknown20[1] = 0.9f;
	Subtitles = gfxPalMode && LanguageID != txtLanguage::ENGLISH;
	VolumeSettings[0] = RoundVolume(0.8f);
	VolumeSettings[2] = VolumeSettings[1] = RoundVolume(1.0f);
	VolumeSettings[3] = RoundVolume(0.7f);
	Speakers = 0;
	PlayerName[0] = 0;
	UserName[0] = 0;
	for (int i = 0; i < MaxChatTexts; i++) {
		if (!STRINGTABLE.IsInitialized()) {
			formatf(ChatTexts[i], sizeof(ChatTexts[i]), "%d", i);
			continue;
		}
		switch (i) {
		case 0:
			formatf(ChatTexts[0], sizeof(ChatTexts[0]), "%s", ASCII_COPY(STRINGTABLE.Get("HK_Race_Again")->GetText()));
			break;
		case 1:
			formatf(ChatTexts[1], sizeof(ChatTexts[1]), "%s", ASCII_COPY(STRINGTABLE.Get("HK_I_Host_Next")->GetText()));
			break;
		case 2:
			formatf(ChatTexts[2], sizeof(ChatTexts[2]), "%s", ASCII_COPY(STRINGTABLE.Get("HK_Nice_Race")->GetText()));
			break;
		case 3:
			formatf(ChatTexts[3], sizeof(ChatTexts[3]), "%s", ASCII_COPY(STRINGTABLE.Get("HK_I_Win")->GetText()));
			break;
		case 4:
			formatf(ChatTexts[4], sizeof(ChatTexts[4]), "%s", ASCII_COPY(STRINGTABLE.Get("HK_Try_To_Keep_Up")->GetText()));
			break;
		case 5:
			formatf(ChatTexts[5], sizeof(ChatTexts[5]), "%s", ASCII_COPY(STRINGTABLE.Get("HK_Lets_Do_LA")->GetText()));
			break;
		case 6:
			formatf(ChatTexts[6], sizeof(ChatTexts[6]), "%s", ASCII_COPY(STRINGTABLE.Get("HK_Lets_Do_Paris")->GetText()));
			break;
		case 7:
			formatf(ChatTexts[7], sizeof(ChatTexts[7]), "%s", ASCII_COPY(STRINGTABLE.Get("HK_Lets_Do_Tokyo")->GetText()));
			break;
		case 8:
			formatf(ChatTexts[8], sizeof(ChatTexts[8]), "%s", ASCII_COPY(STRINGTABLE.Get("HK_Lets_Use_Powerups")->GetText()));
			break;
		case 9:
			formatf(ChatTexts[9], sizeof(ChatTexts[9]), "%s", ASCII_COPY(STRINGTABLE.Get("HK_Know_Any_Cheats")->GetText()));
			break;
		}
	}
}

// 0x0053E810
void mcOptions::ReadCommandLine()
{
	int config = 0;
	if (datArgParser::Get("controlcfg1", 0, config))
		SetControllerConfig(0, config);
	if (datArgParser::Get("controlcfg2", 0, config))
		SetControllerConfig(1, config);
	if (datArgParser::Get("nofeedback"))
		SetVibration(0, 0);
	if (datArgParser::Get("nocinematics"))
		SetCinematicCamera(0, 0);
	if (datArgParser::Get("subtitles"))
		SetSubtitles(true);
}

// 0x0053E8C0
mcOptionsData::mcOptionsData()
{
	Speakers = 0;
	SetDefaults();
}

// 0x0053E8E0
void mcOptions::Reset()
{
	SetDefaults();
	UpdateVolumes(true);
	ReadCommandLine();
}

// 0x0053E900
mcOptions::mcOptions()
{
	Changed = false;
	VolumesChanged = false;
	Reset();
}
