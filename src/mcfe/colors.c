// The file name is ours: mcFeColors has no allocations.
#include "mcfe/colors.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "ui/master.h"
#include "ui/string.h"
#include "vector/mathutil.h"


static const char *SetKeys[mcFeColors::SetCount] = { "career", "careerHard", "arcade", "network", "raceEditor", "options" };

static const char *ColorKeys[mcFeColors::ColorCount] = {
	"background", "window_border", "title_upper_left", "title_upper_right", "title_lower_left", "title_lower_right",
	"perimeter", "perimeter_bars", "perimeter_glow", "perimeter_button_texts",
	"smoke", "smoke_background",
	"central_menu_rest_of_text", "central_menu_cursor", "central_menu_next_to_cursor", "central_menu_second_next_to_cursor",
	"central_menu_shadow", "central_menu_arrow", "central_menu_highlighted_arrow", "central_menu_message_mode_multiplier",
	"icon_menu_regular", "icon_menu_cursor", "icon_menu_message_mode_multiplier",
	"list_menu_regular", "list_menu_cursor", "list_menu_message_mode_multiplier",
	"big_icons_regular", "big_icons_controller", "big_icons_message_mode_multiplier",
	"message_text_regular", "message_text_shadow", "message_box_text_regular", "message_box_text_shadow",
	"vehicle_ambient", "vehicle_light_0", "vehicle_light_1", "vehicle_light_2", "vehicle_smoke",
	"heading_text_regular", "heading_text_shadow", "heading_message_mode_multiplier",
	"keyboard_key", "keyboard_char", "keyboard_selected", "keyboard_message_mode_multiplier",
	"generic_message_mode_multiplier"
};

// 0x00435300
mcFeColors::~mcFeColors()
{
}

// 0x004353A0
void mcFeColors::Update()
{
	uiWidget::Update();
	if (IsActive()) {
		float time = datTimeManager::GetElapsedTime();
		float start = ColorTransitionEnd - ColorTransitionDuration;
		float progress = Max(0.0f, Min(1.0f, (time - start) / (ColorTransitionEnd - start)));
		for (int i = 0; i < ColorCount; i++) {
			Vector4 color;
			CurrentColors[i].Scale(LastColors[i], 1.0f - progress);
			color.Scale(Colors[CurrentSet][i], progress);
			CurrentColors[i].Add(color);
		}
		if (MessageModeCount < 1 && !(time < MsgModeTransitionEnd)) {
			MessageMode = 0.0f;
		} else {
			start = MsgModeTransitionEnd - MsgModeTransitionDuration;
			progress = Max(0.0f, Min(1.0f, (time - start) / (MsgModeTransitionEnd - start)));
			MessageMode = progress;
			if (MessageModeCount < 1)
				MessageMode = 1.0f - progress;
		}
	}
}

// 0x004355D0
void mcFeColors::SetColors(int set, bool animate)
{
	for (int i = 0; i < ColorCount; i++)
		LastColors[i] = CurrentColors[i];
	CurrentSet = set;
	if (animate)
		ColorTransitionEnd = datTimeManager::GetElapsedTime() + ColorTransitionDuration;
	else
		ColorTransitionEnd = datTimeManager::GetElapsedTime();
}

// 0x00435620
void mcFeColors::SetMessageMode(bool on, bool animate)
{
	MessageModeCount = on ? MessageModeCount + 1 : MessageModeCount - 1;
	MessageModeCount = Max(0, MessageModeCount);
	if ((on == true && MessageModeCount == 1) || (!on && MessageModeCount == 0)) {
		if (animate) {
			float left = Max(0.0f, MsgModeTransitionEnd - datTimeManager::GetElapsedTime());
			MsgModeTransitionEnd = datTimeManager::GetElapsedTime() + MsgModeTransitionDuration - left;
		} else {
			MsgModeTransitionEnd = datTimeManager::GetElapsedTime();
		}
	}
}

// 0x004356C0
bool mcFeColors::IsMessageModeChanging()
{
	return datTimeManager::GetElapsedTime() < MsgModeTransitionEnd;
}


// 0x004356E0
Vector4 mcFeColors::GetColor(int color, bool ignoreMessageMode)
{
	if (ignoreMessageMode)
		return CurrentColors[color];
	Vector4 result;
	if (color >= CentralMenuRestOfText && color <= CentralMenuMessageModeMultiplier)
		result = CurrentColors[CentralMenuMessageModeMultiplier];
	else if (color >= IconMenuRegular && color <= IconMenuMessageModeMultiplier)
		result = CurrentColors[IconMenuMessageModeMultiplier];
	else if (color >= ListMenuRegular && color <= ListMenuMessageModeMultiplier)
		result = CurrentColors[ListMenuMessageModeMultiplier];
	else if (color >= BigIconsRegular && color <= BigIconsMessageModeMultiplier)
		result = CurrentColors[BigIconsMessageModeMultiplier];
	else if (color >= HeadingTextRegular && color <= HeadingMessageModeMultiplier)
		result = CurrentColors[HeadingMessageModeMultiplier];
	else if (color >= KeyboardKey && color <= KeyboardMessageModeMultiplier)
		result = CurrentColors[KeyboardMessageModeMultiplier];
	else if (color == GenericMessageModeMultiplier)
		result = CurrentColors[GenericMessageModeMultiplier];
	else
		result.Set(1.0f);
	result.Scale(MessageMode);
	Vector4 white(1.0f, 1.0f, 1.0f, 1.0f);
	white.Scale(1.0f - MessageMode);
	result.Add(white);
	if (color != GenericMessageModeMultiplier && color != CentralMenuMessageModeMultiplier && color != IconMenuMessageModeMultiplier &&
		color != ListMenuMessageModeMultiplier && color != BigIconsMessageModeMultiplier && color != HeadingMessageModeMultiplier &&
		color != KeyboardMessageModeMultiplier)
		result.Multiply(CurrentColors[color]);
	return result;
}

// 0x00435950
void mcFeColors::FileIO(datParser &parser)
{
	char key[160];
	formatf(key, sizeof(key), "%s.ColorTransitionDuration", Name->Get());
	parser.AddValue(key, &ColorTransitionDuration);
	formatf(key, sizeof(key), "%s.MsgModeTransitionDuration", Name->Get());
	parser.AddValue(key, &MsgModeTransitionDuration);
	for (int color = 0; color < ColorCount; color++) {
		for (int set = 0; set < SetCount; set++) {
			formatf(key, sizeof(key), "%s.%s.Color.%s", Name->Get(), SetKeys[set], ColorKeys[color]);
			parser.AddValue(key, &Colors[set][color]);
		}
	}
}

// 0x00435A90
mcFeColors::mcFeColors(const char *name, int priority) : uiWidget(name, 0, true, true), CurrentSet(Career), ColorTransitionDuration(1.0f),
	ColorTransitionEnd(0.0f), MsgModeTransitionDuration(0.5f), MsgModeTransitionEnd(0.0f), MessageMode(0.0f), MessageModeCount(0)
{
	for (int color = 0; color < ColorCount; color++) {
		for (int set = 0; set < SetCount; set++)
			Colors[set][color].Set(1.0f, 1.0f, 1.0f, 1.0f);
		CurrentColors[color].Set(1.0f, 1.0f, 1.0f, 1.0f);
		LastColors[color].Set(CurrentColors[color]);
	}
	SetFileFromMaster(true);
	SetTuned(true);
	AddToMaster(priority);
}
