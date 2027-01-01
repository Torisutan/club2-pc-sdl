// The file name is control.c. The names of the actions are in the exe (ACTION_UNKNOWN26 has none), and "mapping" and "map%d" for
// the bindings; the other names here are ours.
#ifndef MCGAME_CONTROL_H
#define MCGAME_CONTROL_H

#include <wchar.h>
#include "input/mapper.h"

class datParser;

enum {
	ACTION_ANALOG_STEER,
	ACTION_STEER_LEFT,
	ACTION_STEER_RIGHT,
	ACTION_STEER_UP,
	ACTION_STEER_DOWN,
	ACTION_ANALOG_STEER_UP_DN,
	ACTION_ANALOG_GAS_BRAKE,
	ACTION_ANALOG_GAS,
	ACTION_ANALOG_BRAKE,
	ACTION_GAS,
	ACTION_BRAKE,
	ACTION_SHIFT_UP,
	ACTION_SHIFT_DOWN,
	ACTION_HANDBRAKE,
	ACTION_WEIGHT_XFER,
	ACTION_NITRO,
	ACTION_LOOKBACK,
	ACTION_CAM_UP,
	ACTION_CAM_DOWN,
	ACTION_MAP,
	ACTION_MAP_ZOOM_IN,
	ACTION_MAP_ZOOM_OUT,
	ACTION_HEADLIGHTS,
	ACTION_HORN,
	ACTION_PAUSE,
	ACTION_TALK,
	ACTION_UNKNOWN26,
	ACTION_MUSIC_UP,
	ACTION_MUSIC_DOWN,
	ACTION_POPUP_LEFT,
	ACTION_POPUP_RIGHT,
	ACTION_POPUP_UP,
	ACTION_POPUP_DOWN,
	ACTION_POPUP_ANALOG_LEFT_RIGHT,
	ACTION_POPUP_ANALOG_UP_DOWN,
	ACTION_POPUP_SELECT,
	ACTION_POPUP_BACK,
	NUM_ACTIONS
};

// A key, button or axis that does an action. No source and no parameter: none.
struct mcBinding {
	int Source;                     // of ioMapper
	int Parameter;

	bool IsSet() const { return Source || Parameter; }
};

// What the player can steer with: the keyboard, the mouse or a joystick.
struct mcInputDevice {
	enum { MOUSE, KEYBOARD, JOYSTICK };

	mcInputDevice() : Type(MOUSE), Index(-1), Valid(false), Icon(0), Image(0) { Name[0] = 0; }

	int Type;                       // +0x000
	int Index;                      // +0x004, of a joystick
	bool Valid;                     // +0x008
	wchar_t Name[260];              // +0x00A
	const char *Icon;               // +0x214
	const char *Image;              // +0x218
};

enum { MaxInputDevices = 6 };

extern int SelectedDevice;
// The joystick or wheel that the player has selected.
extern int SelectedStick;
// 0 manual, 1 automatic, as in vehTransmission.
extern int SelectedTransmissionMode;

extern mcInputDevice InputDevices[MaxInputDevices];

// Turns the bindings of the player into the state of the actions.
class mcControl {
public:
	mcControl();
	~mcControl();

	void Update();
	bool LoadMap();
	bool SaveMap();
	float GetValue(int action);
	bool IsPressed(int action);
	void ApplyBindings();
	void SetStick(int stick);
	bool IsGasOnBrakeAxis();
	void Rebuild();

private:
	bool Unknown00;                 // +0x00
	ioMapper *Mapper;               // +0x04
	ioValue *Values;                // +0x08, one for each action
};

bool IsAxisAction(int action);
bool IsPedalAction(int action);
bool IsPopupAxisAction(int action);
bool IsPopupAction(int action);

void ClearBindings(int set);
void SetJoystickBindings();
void SetMouseBindings();
void SetKeyboardBindings();
const char *GetInputName(int source, int parameter);
bool HasInputName(int source, int parameter);
// Has the key for this action been pressed in this frame?
bool IsActionKeyPressed(int action);
const char *GetActionInputName(int set, int action);
bool GetActionInputText(int set, int action, wchar_t *text, int size);

int GetSelectedDevice();
void FindInputDevices();
void GetDeviceName(char *name, int size);
void SaveBindings();
void LoadBindings();
void SelectDevice(int device, int stick);

#endif
