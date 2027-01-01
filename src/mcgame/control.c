#include "mcgame/control.h"

#include <stdio.h>
#include <string.h>
#include "core/file.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "data/stream.h"
#include "input/dinput8.h"
#include "input/deadzone.h"
#include "input/joystick.h"
#include "input/keyboard.h"
#include "input/pad.h"
#include "mcgame/userdata.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "vector/mathutil.h"


// Two sets: the keyboard and mouse, and the joystick.
enum { BINDINGS_KEYBOARD, BINDINGS_JOYSTICK, NumBindingSets };

mcBinding Bindings[NumBindingSets][NUM_ACTIONS];
bool DevicesFound;
mcInputDevice InputDevices[MaxInputDevices];

int SelectedDevice = mcInputDevice::KEYBOARD;
int SelectedStick = -1;
int SelectedTransmissionMode = 1;

struct mcActionName {
	int Action;
	const char *Name;
};

// 0x0063BC08
extern const mcActionName ActionNames[] = {
	{ ACTION_STEER_LEFT, "STEER_LEFT" },
	{ ACTION_STEER_RIGHT, "STEER_RIGHT" },
	{ ACTION_STEER_UP, "STEER_UP" },
	{ ACTION_STEER_DOWN, "STEER_DOWN" },
	{ ACTION_ANALOG_STEER, "ANALOG_STEER" },
	{ ACTION_ANALOG_STEER_UP_DN, "ANALOG_STEER_UP_DN" },
	{ ACTION_ANALOG_GAS_BRAKE, "ANALOG_GAS_BRAKE" },
	{ ACTION_ANALOG_GAS, "ANALOG_GAS" },
	{ ACTION_ANALOG_BRAKE, "ANALOG_BRAKE" },
	{ ACTION_GAS, "GAS" },
	{ ACTION_BRAKE, "BRAKE" },
	{ ACTION_SHIFT_UP, "SHIFT_UP" },
	{ ACTION_SHIFT_DOWN, "SHIFT_DOWN" },
	{ ACTION_HANDBRAKE, "HANDBRAKE" },
	{ ACTION_WEIGHT_XFER, "WEIGHT_XFER" },
	{ ACTION_NITRO, "NITRO" },
	{ ACTION_LOOKBACK, "LOOKBACK" },
	{ ACTION_CAM_UP, "CAM_UP" },
	{ ACTION_CAM_DOWN, "CAM_DOWN" },
	{ ACTION_MAP, "MAP" },
	{ ACTION_MAP_ZOOM_IN, "MAP_ZOOM_IN" },
	{ ACTION_MAP_ZOOM_OUT, "MAP_ZOOM_OUT" },
	{ ACTION_HEADLIGHTS, "HEADLIGHTS" },
	{ ACTION_HORN, "HORN" },
	{ ACTION_PAUSE, "PAUSE" },
	{ ACTION_TALK, "TALK" },
	{ ACTION_MUSIC_UP, "MUSIC_UP" },
	{ ACTION_MUSIC_DOWN, "MUSIC_DOWN" },
	{ ACTION_POPUP_LEFT, "POPUP_LEFT" },
	{ ACTION_POPUP_RIGHT, "POPUP_RIGHT" },
	{ ACTION_POPUP_UP, "POPUP_UP" },
	{ ACTION_POPUP_DOWN, "POPUP_DOWN" },
	{ ACTION_POPUP_ANALOG_LEFT_RIGHT, "POPUP_ANALOG_LEFT_RIGHT" },
	{ ACTION_POPUP_ANALOG_UP_DOWN, "POPUP_ANALOG_UP_DOWN" },
	{ ACTION_POPUP_SELECT, "POPUP_SELECT" },
	{ ACTION_POPUP_BACK, "POPUP_BACK" },
};

struct mcInputName {
	int Source;
	int Parameter;
	const char *Name;
};

extern const int NumActionNames = sizeof(ActionNames) / sizeof(ActionNames[0]);	// 0x0063BD28

static const mcInputName InputNames[] = {
	{ ioMapper::KEY, 0x00, "" },
	{ ioMapper::KEY, 0x3B, "f1" },
	{ ioMapper::KEY, 0x3C, "f2" },
	{ ioMapper::KEY, 0x3D, "f3" },
	{ ioMapper::KEY, 0x3E, "f4" },
	{ ioMapper::KEY, 0x3F, "f5" },
	{ ioMapper::KEY, 0x40, "f6" },
	{ ioMapper::KEY, 0x41, "f7" },
	{ ioMapper::KEY, 0x42, "f8" },
	{ ioMapper::KEY, 0x43, "f9" },
	{ ioMapper::KEY, 0x44, "f10" },
	{ ioMapper::KEY, 0x57, "f11" },
	{ ioMapper::KEY, 0x58, "f12" },
	{ ioMapper::KEY, 0x46, "scroll" },
	{ ioMapper::KEY, 0x29, "`" },
	{ ioMapper::KEY, 0x02, "1" },
	{ ioMapper::KEY, 0x03, "2" },
	{ ioMapper::KEY, 0x04, "3" },
	{ ioMapper::KEY, 0x05, "4" },
	{ ioMapper::KEY, 0x06, "5" },
	{ ioMapper::KEY, 0x07, "6" },
	{ ioMapper::KEY, 0x08, "7" },
	{ ioMapper::KEY, 0x09, "8" },
	{ ioMapper::KEY, 0x0A, "9" },
	{ ioMapper::KEY, 0x0B, "0" },
	{ ioMapper::KEY, 0x0C, "-" },
	{ ioMapper::KEY, 0x0D, "=" },
	{ ioMapper::KEY, 0x0E, "backspace" },
	{ ioMapper::KEY, 0x0F, "tab" },
	{ ioMapper::KEY, 0x10, "Q" },
	{ ioMapper::KEY, 0x11, "W" },
	{ ioMapper::KEY, 0x12, "E" },
	{ ioMapper::KEY, 0x13, "R" },
	{ ioMapper::KEY, 0x14, "T" },
	{ ioMapper::KEY, 0x15, "Y" },
	{ ioMapper::KEY, 0x16, "U" },
	{ ioMapper::KEY, 0x17, "I" },
	{ ioMapper::KEY, 0x18, "O" },
	{ ioMapper::KEY, 0x19, "P" },
	{ ioMapper::KEY, 0x1A, "[" },
	{ ioMapper::KEY, 0x1B, "]" },
	{ ioMapper::KEY, 0x2B, "\\" },
	{ ioMapper::KEY, 0x1E, "A" },
	{ ioMapper::KEY, 0x1F, "S" },
	{ ioMapper::KEY, 0x20, "D" },
	{ ioMapper::KEY, 0x21, "F" },
	{ ioMapper::KEY, 0x22, "G" },
	{ ioMapper::KEY, 0x23, "H" },
	{ ioMapper::KEY, 0x24, "J" },
	{ ioMapper::KEY, 0x25, "K" },
	{ ioMapper::KEY, 0x26, "L" },
	{ ioMapper::KEY, 0x27, ";" },
	{ ioMapper::KEY, 0x28, "'" },
	{ ioMapper::KEY, 0x1C, "return" },
	{ ioMapper::KEY, 0x2A, "shift" },
	{ ioMapper::KEY, 0x2C, "Z" },
	{ ioMapper::KEY, 0x2D, "X" },
	{ ioMapper::KEY, 0x2E, "C" },
	{ ioMapper::KEY, 0x2F, "V" },
	{ ioMapper::KEY, 0x30, "B" },
	{ ioMapper::KEY, 0x31, "N" },
	{ ioMapper::KEY, 0x32, "M" },
	{ ioMapper::KEY, 0x33, "," },
	{ ioMapper::KEY, 0x34, "." },
	{ ioMapper::KEY, 0x35, "/" },
	{ ioMapper::KEY, 0x1D, "control" },
	{ ioMapper::KEY, 0x38, "alt" },
	{ ioMapper::KEY, 0x39, "space" },
	{ ioMapper::KEY, 0xCB, "lft_arrow" },
	{ ioMapper::KEY, 0xCD, "rgt_arrow" },
	{ ioMapper::KEY, 0xC8, "up_arrow" },
	{ ioMapper::KEY, 0xD0, "dn_arrow" },
	{ ioMapper::KEY, 0x52, "numpad_0" },
	{ ioMapper::KEY, 0x4F, "numpad_1" },
	{ ioMapper::KEY, 0x50, "numpad_2" },
	{ ioMapper::KEY, 0x51, "numpad_3" },
	{ ioMapper::KEY, 0x4B, "numpad_4" },
	{ ioMapper::KEY, 0x4C, "numpad_5" },
	{ ioMapper::KEY, 0x4D, "numpad_6" },
	{ ioMapper::KEY, 0x47, "numpad_7" },
	{ ioMapper::KEY, 0x48, "numpad_8" },
	{ ioMapper::KEY, 0x49, "numpad_9" },
	{ ioMapper::KEY, 0x9C, "numpad_enter" },
	{ ioMapper::KEY, 0x53, "numpad_point" },
	{ ioMapper::KEY, 0x35, "numpad_slash" },
	{ ioMapper::KEY, 0x37, "numpad_multiply" },
	{ ioMapper::KEY, 0xB5, "numpad_divide" },
	{ ioMapper::KEY, 0x4E, "+" },
	{ ioMapper::KEY, 0x4A, "minus" },
	{ ioMapper::KEY, 0xD2, "insert" },
	{ ioMapper::KEY, 0xC7, "home" },
	{ ioMapper::KEY, 0xC9, "pageup" },
	{ ioMapper::KEY, 0xD3, "delete" },
	{ ioMapper::KEY, 0xCF, "end" },
	{ ioMapper::KEY, 0xD1, "pagedown" },
	{ ioMapper::JOYSTICK_BUTTON, 0, "padbtn_1" },
	{ ioMapper::JOYSTICK_BUTTON, 1, "padbtn_2" },
	{ ioMapper::JOYSTICK_BUTTON, 2, "padbtn_3" },
	{ ioMapper::JOYSTICK_BUTTON, 3, "padbtn_4" },
	{ ioMapper::JOYSTICK_BUTTON, 4, "padbtn_5" },
	{ ioMapper::JOYSTICK_BUTTON, 5, "padbtn_6" },
	{ ioMapper::JOYSTICK_BUTTON, 6, "padbtn_7" },
	{ ioMapper::JOYSTICK_BUTTON, 7, "padbtn_8" },
	{ ioMapper::JOYSTICK_BUTTON, 8, "padbtn_9" },
	{ ioMapper::JOYSTICK_BUTTON, 9, "padbtn_10" },
	{ ioMapper::JOYSTICK_BUTTON, 10, "padbtn_11" },
	{ ioMapper::JOYSTICK_BUTTON, 11, "padbtn_12" },
	{ ioMapper::JOYSTICK_BUTTON, 12, "padbtn_13" },
	{ ioMapper::JOYSTICK_BUTTON, 13, "padbtn_14" },
	{ ioMapper::JOYSTICK_BUTTON, 14, "padbtn_15" },
	{ ioMapper::JOYSTICK_BUTTON, 15, "padbtn_16" },
	{ ioMapper::JOYSTICK_AXIS, 0, "padanalog1_x" },
	{ ioMapper::JOYSTICK_AXIS, 1, "padanalog1_y" },
	{ ioMapper::JOYSTICK_AXIS, 2, "padanalog1_z" },
	{ ioMapper::JOYSTICK_AXIS, 3, "padanalog2_x" },
	{ ioMapper::JOYSTICK_AXIS, 4, "padanalog2_y" },
	{ ioMapper::JOYSTICK_AXIS, 5, "padanalog2_z" },
	{ ioMapper::JOYSTICK_AXIS, 6, "padslider_0" },
	{ ioMapper::JOYSTICK_AXIS, 7, "padslider_1" },
	{ ioMapper::JOYSTICK_POV, 0, "povhat0_up" },
	{ ioMapper::JOYSTICK_POV, 1, "povhat0_right" },
	{ ioMapper::JOYSTICK_POV, 2, "povhat0_down" },
	{ ioMapper::JOYSTICK_POV, 3, "povhat0_left" },
	{ ioMapper::JOYSTICK_POV, 4, "povhat1_up" },
	{ ioMapper::JOYSTICK_POV, 5, "povhat1_right" },
	{ ioMapper::JOYSTICK_POV, 6, "povhat1_down" },
	{ ioMapper::JOYSTICK_POV, 7, "povhat1_left" },
	{ ioMapper::JOYSTICK_POV, 8, "povhat2_up" },
	{ ioMapper::JOYSTICK_POV, 9, "povhat2_right" },
	{ ioMapper::JOYSTICK_POV, 10, "povhat2_down" },
	{ ioMapper::JOYSTICK_POV, 11, "povhat2_left" },
	{ ioMapper::JOYSTICK_POV, 12, "povhat3_up" },
	{ ioMapper::JOYSTICK_POV, 13, "povhat3_right" },
	{ ioMapper::JOYSTICK_POV, 14, "povhat3_down" },
	{ ioMapper::JOYSTICK_POV, 15, "povhat3_left" },
	{ ioMapper::MOUSE_POSITION, 0, "mouse_xaxis" },
	{ ioMapper::MOUSE_POSITION, 1, "mouse_yaxis" },
	{ ioMapper::MOUSE_ALL_BUTTONS, 4, "mouseMiddle" },
	{ ioMapper::MOUSE_ALL_BUTTONS, 1, "mouseLeft" },
	{ ioMapper::MOUSE_ALL_BUTTONS, 2, "mouseRight" },
	{ ioMapper::MOUSE_ALL_BUTTONS, 8, "mouseXtra1" },
	{ ioMapper::MOUSE_ALL_BUTTONS, 16, "mouseXtra2" },
	{ ioMapper::MOUSE_ALL_BUTTONS, 18, "mouseXtra3" },
	{ ioMapper::MOUSE_ALL_BUTTONS, 20, "mouseXtra4" },
	{ ioMapper::MOUSE_ALL_BUTTONS, 24, "mouseXtra5" },
	{ ioMapper::MOUSE_WHEEL, 0, "mouseWheelUp" },
	{ ioMapper::MOUSE_WHEEL, 1, "mouseWheelDown" },
};
static const int NumInputNames = sizeof(InputNames) / sizeof(InputNames[0]);

// 0x00467500
float ioValue::GetAxis(float deadZone) const
{
	float axis = Clamp(((Value ^ Invert) - 127.5f) * (1.0f / 127.5f), -1.0f, 1.0f);
	return AddDeadZone(axis, deadZone);
}

// 0x00467570
bool IsAxisAction(int action)
{
	return action == ACTION_ANALOG_GAS_BRAKE || action == ACTION_ANALOG_STEER || action == ACTION_ANALOG_STEER_UP_DN;
}

// 0x00467590
bool IsPedalAction(int action)
{
	return action == ACTION_ANALOG_GAS || action == ACTION_ANALOG_BRAKE;
}

// 0x004675B0
bool IsPopupAxisAction(int action)
{
	if (action >= ACTION_POPUP_ANALOG_LEFT_RIGHT && action <= ACTION_POPUP_ANALOG_UP_DOWN)
		return true;
	return false;
}

// 0x004675D0
bool IsPopupAction(int action)
{
	if (action >= ACTION_POPUP_LEFT && action <= ACTION_POPUP_BACK)
		return true;
	return false;
}

// 0x004675F0
void ClearBindings(int set)
{
	for (int i = 0; i < NUM_ACTIONS; i++) {
		Bindings[set][i].Source = 0;
		Bindings[set][i].Parameter = 0;
	}
}

// 0x00467620
const char *GetInputName(int source, int parameter)
{
	for (int i = 0; i < NumInputNames; i++)
		if (source == InputNames[i].Source && parameter == InputNames[i].Parameter)
			return InputNames[i].Name;
	return 0;
}

// 0x00467660
bool HasInputName(int source, int parameter)
{
	return GetInputName(source, parameter) != 0;
}

// 0x00467680
bool IsActionKeyPressed(int action)
{
	int key = Bindings[BINDINGS_KEYBOARD][action].Parameter;
	// alt+tab does not count
	if (key == KEY_TAB && (ioKeyboard::KeyPressed(KEY_LALT) || ioKeyboard::KeyPressed(KEY_RALT)))
		return false;
	return ioKeyboard::KeyPressed(key) != 0;
}

static inline void Bind(int set, int action, int source, int parameter)
{
	Bindings[set][action].Source = source;
	Bindings[set][action].Parameter = parameter;
}

// 0x004676F0
const char *GetActionInputName(int set, int action)
{
	mcBinding binding = Bindings[set][action];
	return GetInputName(binding.Source, binding.Parameter);
}

// 0x00467720
void SetWheelBindings()
{
	ClearBindings(BINDINGS_JOYSTICK);
	Bind(BINDINGS_JOYSTICK, ACTION_BRAKE, ioMapper::JOYSTICK_BUTTON, 3);
	Bind(BINDINGS_JOYSTICK, ACTION_GAS, ioMapper::JOYSTICK_BUTTON, 2);
	Bind(BINDINGS_JOYSTICK, ACTION_WEIGHT_XFER, ioMapper::JOYSTICK_BUTTON, 6);
	Bind(BINDINGS_JOYSTICK, ACTION_LOOKBACK, ioMapper::JOYSTICK_BUTTON, 4);
	Bind(BINDINGS_JOYSTICK, ACTION_HANDBRAKE, ioMapper::JOYSTICK_BUTTON, 7);
	Bind(BINDINGS_JOYSTICK, ACTION_NITRO, ioMapper::JOYSTICK_BUTTON, 5);
	Bind(BINDINGS_JOYSTICK, ACTION_HORN, ioMapper::JOYSTICK_BUTTON, 11);
	Bind(BINDINGS_JOYSTICK, ACTION_HEADLIGHTS, ioMapper::JOYSTICK_BUTTON, 10);
	Bind(BINDINGS_JOYSTICK, ACTION_CAM_UP, ioMapper::JOYSTICK_BUTTON, 0);
	Bind(BINDINGS_JOYSTICK, ACTION_MAP, ioMapper::JOYSTICK_POV, 0);
	Bind(BINDINGS_JOYSTICK, ACTION_MAP_ZOOM_IN, ioMapper::JOYSTICK_POV, 2);
	Bind(BINDINGS_JOYSTICK, ACTION_MUSIC_UP, ioMapper::JOYSTICK_POV, 1);
	Bind(BINDINGS_JOYSTICK, ACTION_MUSIC_DOWN, ioMapper::JOYSTICK_POV, 3);
	Bind(BINDINGS_JOYSTICK, ACTION_PAUSE, ioMapper::JOYSTICK_BUTTON, 12);
	Bind(BINDINGS_JOYSTICK, ACTION_ANALOG_STEER, ioMapper::JOYSTICK_AXIS, 0);
	Bind(BINDINGS_JOYSTICK, ACTION_ANALOG_GAS, ioMapper::JOYSTICK_AXIS, 1);
	Bind(BINDINGS_JOYSTICK, ACTION_ANALOG_BRAKE, ioMapper::JOYSTICK_AXIS, 5);
	Bind(BINDINGS_JOYSTICK, ACTION_ANALOG_STEER_UP_DN, ioMapper::JOYSTICK_AXIS, 1);
	Bind(BINDINGS_JOYSTICK, ACTION_POPUP_ANALOG_LEFT_RIGHT, ioMapper::JOYSTICK_AXIS, 0);
	Bind(BINDINGS_JOYSTICK, ACTION_POPUP_ANALOG_UP_DOWN, ioMapper::JOYSTICK_AXIS, 1);
	Bind(BINDINGS_JOYSTICK, ACTION_POPUP_SELECT, ioMapper::JOYSTICK_BUTTON, 3);
	Bind(BINDINGS_JOYSTICK, ACTION_POPUP_BACK, ioMapper::JOYSTICK_BUTTON, 2);
}

// 0x00467870
void SetJoystickBindings()
{
	ClearBindings(BINDINGS_JOYSTICK);
	Bind(BINDINGS_JOYSTICK, ACTION_BRAKE, ioMapper::JOYSTICK_BUTTON, 3);
	Bind(BINDINGS_JOYSTICK, ACTION_GAS, ioMapper::JOYSTICK_BUTTON, 2);
	Bind(BINDINGS_JOYSTICK, ACTION_WEIGHT_XFER, ioMapper::JOYSTICK_BUTTON, 6);
	Bind(BINDINGS_JOYSTICK, ACTION_LOOKBACK, ioMapper::JOYSTICK_BUTTON, 4);
	Bind(BINDINGS_JOYSTICK, ACTION_HANDBRAKE, ioMapper::JOYSTICK_BUTTON, 7);
	Bind(BINDINGS_JOYSTICK, ACTION_NITRO, ioMapper::JOYSTICK_BUTTON, 5);
	Bind(BINDINGS_JOYSTICK, ACTION_HORN, ioMapper::JOYSTICK_BUTTON, 11);
	Bind(BINDINGS_JOYSTICK, ACTION_HEADLIGHTS, ioMapper::JOYSTICK_BUTTON, 10);
	Bind(BINDINGS_JOYSTICK, ACTION_CAM_UP, ioMapper::JOYSTICK_BUTTON, 0);
	Bind(BINDINGS_JOYSTICK, ACTION_ANALOG_STEER, ioMapper::JOYSTICK_AXIS, 0);
	Bind(BINDINGS_JOYSTICK, ACTION_ANALOG_STEER_UP_DN, ioMapper::JOYSTICK_AXIS, 1);
	Bind(BINDINGS_JOYSTICK, ACTION_POPUP_ANALOG_LEFT_RIGHT, ioMapper::JOYSTICK_AXIS, 0);
	Bind(BINDINGS_JOYSTICK, ACTION_POPUP_ANALOG_UP_DOWN, ioMapper::JOYSTICK_AXIS, 1);
	Bind(BINDINGS_JOYSTICK, ACTION_POPUP_SELECT, ioMapper::JOYSTICK_BUTTON, 3);
	Bind(BINDINGS_JOYSTICK, ACTION_POPUP_BACK, ioMapper::JOYSTICK_BUTTON, 2);
}

// 0x00467960
void SetMouseBindings()
{
	ClearBindings(BINDINGS_JOYSTICK);
	Bind(BINDINGS_JOYSTICK, ACTION_ANALOG_STEER, ioMapper::MOUSE_POSITION, 0);
	Bind(BINDINGS_JOYSTICK, ACTION_HANDBRAKE, ioMapper::MOUSE_ALL_BUTTONS, 4);
	Bind(BINDINGS_JOYSTICK, ACTION_GAS, ioMapper::MOUSE_ALL_BUTTONS, 1);
	Bind(BINDINGS_JOYSTICK, ACTION_BRAKE, ioMapper::MOUSE_ALL_BUTTONS, 2);
}

// 0x004679C0
void SetKeyboardBindings()
{
	ClearBindings(BINDINGS_KEYBOARD);
	Bind(BINDINGS_KEYBOARD, ACTION_STEER_LEFT, ioMapper::KEY, KEY_LEFT);
	Bind(BINDINGS_KEYBOARD, ACTION_STEER_RIGHT, ioMapper::KEY, KEY_RIGHT);
	Bind(BINDINGS_KEYBOARD, ACTION_STEER_UP, ioMapper::KEY, KEY_W);
	Bind(BINDINGS_KEYBOARD, ACTION_STEER_DOWN, ioMapper::KEY, KEY_S);
	Bind(BINDINGS_KEYBOARD, ACTION_GAS, ioMapper::KEY, KEY_UP);
	Bind(BINDINGS_KEYBOARD, ACTION_BRAKE, ioMapper::KEY, KEY_DOWN);
	Bind(BINDINGS_KEYBOARD, ACTION_SHIFT_UP, ioMapper::KEY, KEY_E);
	Bind(BINDINGS_KEYBOARD, ACTION_SHIFT_DOWN, ioMapper::KEY, KEY_Q);
	Bind(BINDINGS_KEYBOARD, ACTION_HANDBRAKE, ioMapper::KEY, KEY_SPACE);
	Bind(BINDINGS_KEYBOARD, ACTION_WEIGHT_XFER, ioMapper::KEY, KEY_LSHIFT);
	Bind(BINDINGS_KEYBOARD, ACTION_NITRO, ioMapper::KEY, KEY_X);
	Bind(BINDINGS_KEYBOARD, ACTION_LOOKBACK, ioMapper::KEY, KEY_NUMPAD0);
	Bind(BINDINGS_KEYBOARD, ACTION_CAM_UP, ioMapper::KEY, KEY_C);
	Bind(BINDINGS_KEYBOARD, ACTION_CAM_DOWN, ioMapper::KEY, KEY_V);
	Bind(BINDINGS_KEYBOARD, ACTION_MAP, ioMapper::KEY, KEY_M);
	Bind(BINDINGS_KEYBOARD, ACTION_MAP_ZOOM_IN, ioMapper::KEY, KEY_COMMA);
	Bind(BINDINGS_KEYBOARD, ACTION_MAP_ZOOM_OUT, ioMapper::KEY, KEY_PERIOD);
	Bind(BINDINGS_KEYBOARD, ACTION_HEADLIGHTS, ioMapper::KEY, KEY_F);
	Bind(BINDINGS_KEYBOARD, ACTION_HORN, ioMapper::KEY, KEY_H);
	Bind(BINDINGS_KEYBOARD, ACTION_PAUSE, ioMapper::KEY, KEY_P);
	Bind(BINDINGS_KEYBOARD, ACTION_TALK, ioMapper::KEY, KEY_TAB);
	Bind(BINDINGS_KEYBOARD, ACTION_UNKNOWN26, ioMapper::KEY, KEY_R);
	Bind(BINDINGS_KEYBOARD, ACTION_MUSIC_UP, ioMapper::KEY, KEY_EQUALS);
	Bind(BINDINGS_KEYBOARD, ACTION_MUSIC_DOWN, ioMapper::KEY, KEY_MINUS);
	Bindings[BINDINGS_KEYBOARD][ACTION_POPUP_LEFT].Parameter = KEY_LEFT;
	Bindings[BINDINGS_KEYBOARD][ACTION_POPUP_RIGHT].Parameter = KEY_RIGHT;
	Bindings[BINDINGS_KEYBOARD][ACTION_POPUP_UP].Parameter = KEY_UP;
	Bindings[BINDINGS_KEYBOARD][ACTION_POPUP_DOWN].Parameter = KEY_DOWN;
	Bindings[BINDINGS_KEYBOARD][ACTION_POPUP_SELECT].Parameter = KEY_RETURN;
	Bindings[BINDINGS_KEYBOARD][ACTION_POPUP_BACK].Parameter = KEY_B;
}

// 0x00467B80
void AddBindings(datParser &parser)
{
	for (int i = 0; i < NumBindingSets; i++) {
		char name[32];
		sprintf(name, "map%d", i);
		datParser *map = parser.AddParser(name);

		for (int j = 0; j < NumActionNames; j++) {
			char value[256];
			sprintf(value, "%s%s", ActionNames[j].Name, "_DVC");
			map->AddValue(value, &Bindings[i][ActionNames[j].Action].Source);
			sprintf(value, "%s%s", ActionNames[j].Name, "_KEY");
			map->AddValue(value, &Bindings[i][ActionNames[j].Action].Parameter);
		}
	}
}

// 0x00467C60
int GetSelectedDevice()
{
	for (int i = 0; i < MaxInputDevices; i++)
		if (InputDevices[i].Valid && InputDevices[i].Type == SelectedDevice && InputDevices[i].Index == SelectedStick)
			return i;
	return 0;
}

// 0x00467CA0
void FindInputDevices()
{
	wcscpy(InputDevices[0].Name, STRINGTABLE.Get("CC_Keyboard")->Text);
	InputDevices[0].Icon = "ui_icon_pckeyboard";
	InputDevices[0].Image = "ui_pc_img_keyboard";
	InputDevices[0].Type = mcInputDevice::KEYBOARD;
	InputDevices[0].Valid = true;

	wcscpy(InputDevices[1].Name, STRINGTABLE.Get("CC_Mouse")->Text);
	InputDevices[1].Icon = "ui_icon_mouse";
	InputDevices[1].Image = "ui_pc_img_mouse 4";
	InputDevices[1].Type = mcInputDevice::MOUSE;
	InputDevices[1].Valid = true;

	for (int i = 2; i < MaxInputDevices; i++) {
		int stick = i - 2;
		if (ioPad::GetPad(stick).IsConnected() && ioJoystick::GetStick(stick).HasDevice()) {
			DIDEVICEINSTANCEW info;
			ioJoystick::GetStick(stick).GetDeviceInfo(&info);
			wcsncpy(InputDevices[i].Name, info.tszProductName, 259);
			InputDevices[i].Name[259] = 0;

			if (ioJoystick::GetStick(stick).IsWheel()) {
				InputDevices[i].Icon = "ui_icon_joystick";
				InputDevices[i].Image = "ui_pc_img_wheel";
			} else {
				InputDevices[i].Icon = "ui_icon_joystick";
				InputDevices[i].Image = "ui_pc_img_joystick";
			}
			InputDevices[i].Valid = true;
		} else {
			InputDevices[i].Valid = false;
		}
		InputDevices[i].Type = mcInputDevice::JOYSTICK;
		InputDevices[i].Index = stick;
	}
}

// 0x00467E00
mcControl::~mcControl()
{
	delete[] Values;
	delete Mapper;
}

// 0x00467E20
void mcControl::Update()
{
	Mapper->Update();
}

// 0x00467E30
bool mcControl::LoadMap()
{
	if (Mapper->Load("mc", 1))
		return true;
	return false;
}

// 0x00467E50
bool mcControl::SaveMap()
{
	if (Mapper->Save("mc", 1))
		return true;
	return false;
}

// 0x00467E70
float mcControl::GetValue(int action)
{
	int source = Bindings[BINDINGS_JOYSTICK][action].Source;
	if (source == ioMapper::PAD_AXIS || source == ioMapper::JOYSTICK_AXIS || source == ioMapper::MOUSE_POSITION)
		return Values[action].GetAxis(0.1f);
	return Values[action].IsDown();
}

// 0x00467EC0
bool mcControl::IsPressed(int action)
{
	return Values[action].IsPressed();
}

// 0x00467EF0
void mcControl::ApplyBindings()
{
	Mapper->Clear();
	for (int i = 0; i < NUM_ACTIONS; i++) {
		Values[i].Reset();
		for (int j = 0; j < NumBindingSets; j++) {
			if (Bindings[j][i].IsSet()) {
				if (Bindings[j][i].Source == ioMapper::KEY && (Bindings[j][i].Parameter == KEY_LCONTROL || Bindings[j][i].Parameter == KEY_RCONTROL))
					Mapper->Map(Bindings[j][i].Source, KEY_LCONTROL, KEY_RCONTROL, &Values[i]);
				else if (Bindings[j][i].Source == ioMapper::KEY && (Bindings[j][i].Parameter == KEY_LSHIFT || Bindings[j][i].Parameter == KEY_RSHIFT))
					Mapper->Map(Bindings[j][i].Source, KEY_LSHIFT, KEY_RSHIFT, &Values[i]);
				else
					Mapper->Map(Bindings[j][i].Source, Bindings[j][i].Parameter, &Values[i]);
			}
		}
	}
}

// 0x00467FC0
void mcControl::SetStick(int stick)
{
	Mapper->SetStick(stick);
}

// 0x00467FD0
bool mcControl::IsGasOnBrakeAxis()
{
	if (SelectedStick < 0 || !ioJoystick::GetStick(SelectedStick).HasDevice())
		return false;
	if (!ioJoystick::GetStick(SelectedStick).IsWheel())
		return false;
	int brake = Mapper->Find(&Values[ACTION_ANALOG_BRAKE]);
	int gas = Mapper->Find(&Values[ACTION_ANALOG_GAS]);
	if (brake >= 0 && gas >= 0 && Mapper->Sources[brake] == Mapper->Sources[gas] && Mapper->Parameters[brake] == Mapper->Parameters[gas])
		return true;
	return false;
}

// 0x00468080
bool GetActionInputText(int set, int action, wchar_t *text, int size)
{
	USES_UNICODE;

	text[0] = 0;
	const char *name = GetActionInputName(set, action);
	if (!name)
		return false;
	if (*name) {
		if (strlen(name) == 1) {
			wcscpy(text, UNICODE_COPY(name));
		} else {
			wcsncpy(text, STRINGTABLE.Get(name)->GetText(), size);
			text[size - 1] = 0;
		}
	}
	return true;
}

// 0x00468140
void GetDeviceName(char *name, int size)
{
	int device = GetSelectedDevice();
	if (!InputDevices[device].Valid) {
		Errorf("Selected device is not valid!");
		strncpy(name, "invalid", size);
	} else {
		switch (InputDevices[device].Type) {
		case mcInputDevice::JOYSTICK: {
			DIDEVICEINSTANCEW info;
			ioJoystick::GetStick(InputDevices[device].Index).GetDeviceInfo(&info);
			formatf(name, size, "inputdevice_%d", info.dwDevType);
			break;
		}
		case mcInputDevice::KEYBOARD:
			strncpy(name, "keyboard_only", size);
			break;
		case mcInputDevice::MOUSE:
			strncpy(name, "mouse", size);
			break;
		}
	}
	name[size - 1] = 0;
}

// 0x00468250
void SaveBindings()
{
	datParser parser("mapping");
	AddBindings(parser);

	char name[256];
	GetDeviceName(name, 255);
	Displayf("Saving: userdata/%s.map", name);

	char path[256];
	const char *root;
	if (datArgParser::Get("path", 0, &root))
		formatf(path, sizeof(path), "%s/userdata", root);
	else if (datAssetManager::GetPath()[0])
		formatf(path, sizeof(path), "%s/userdata", datAssetManager::GetPath());
	else
		formatf(path, sizeof(path), "userdata");
	coreFileMethods *methods = CurrentFileMethods;
	CurrentFileMethods = &coreFileStandard;
	parser.Save(path, name, "map", false);
	CurrentFileMethods = methods;
}

// 0x00468350
void LoadBindings()
{
	SetKeyboardBindings();
	switch (SelectedDevice) {
	case mcInputDevice::MOUSE:
		SetMouseBindings();
		break;
	case mcInputDevice::JOYSTICK:
		if (ioJoystick::GetStick(2).IsWheel())
			SetWheelBindings();
		else
			SetJoystickBindings();
		break;
	default:
		ClearBindings(BINDINGS_JOYSTICK);
		break;
	}

	datParser parser("mapping");
	AddBindings(parser);

	char name[256];
	GetDeviceName(name, 255);
	Displayf("Loading: userdata/%s.map", name);

	char path[256];
	const char *root;
	if (datArgParser::Get("path", 0, &root))
		formatf(path, sizeof(path), "%s/userdata", root);
	else if (datAssetManager::GetPath()[0])
		formatf(path, sizeof(path), "%s/userdata", datAssetManager::GetPath());
	else
		formatf(path, sizeof(path), "userdata");
	coreFileMethods *methods = CurrentFileMethods;
	CurrentFileMethods = &coreFileStandard;
	parser.Load(path, name, "map");
	CurrentFileMethods = methods;
}

// 0x00468490
mcControl::mcControl()
{
	Unknown00 = false;
	if (!DevicesFound) {
		DevicesFound = true;
		FindInputDevices();
		LoadBindings();
	}
	Mapper = NEW ioMapper;
	Values = NEW ioValue[NUM_ACTIONS];
}

// 0x00468530
void mcControl::Rebuild()
{
	ApplyBindings();
	LoadMap();
	SaveMap();
}

// 0x00468550
void SelectDevice(int device, int stick)
{
	SelectedDevice = device;
	SelectedStick = stick;
	LoadBindings();
}
