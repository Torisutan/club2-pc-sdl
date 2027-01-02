// The file name is as those of the other classes. The names of the methods are ours, except GetEventIdMatchingKeyId.
// IsKeyDue is in docs/wip/ui_input.c.
#include "ui/input.h"
#include "ui/base.h"
#include "core/output.h"
#include "input/deadzone.h"
#include "input/dinput8.h"
#include "input/input.h"
#include "input/joystick.h"
#include "input/keyboard.h"
#include "input/pad.h"
#include "vector/mathutil.h"


unsigned int uiInput::DefaultButtons[KeyCount];
int uiInput::DefaultScanCodes[KeyCount];
bool uiInput::DefaultRepeats[KeyCount];
uiInput::Pressure uiInput::Pressures[KeyCount];
bool uiInput::Initialized;
int uiInput::DefaultDevices = 0x33331;
int uiInput::DefaultBlocks = 7;
float uiInput::RepeatInterval = 0.2f;
float uiInput::RepeatDelay = 0.7f;
float uiInput::DefaultStickThreshold = 0.7f;
float uiInput::DefaultKeyStrength = 0.7f;

// 0x00561090
uiInput::uiInput(const char *name, const uiRef<uiMaster> &master)
	: uiWidget(name, master, true, true), Devices(DefaultDevices), Blocks(DefaultBlocks), StickThreshold(DefaultStickThreshold),
	  KeyStrength(DefaultKeyStrength), IgnoreKeysDown(false)
{
	for (int i = 0; i < KeyCount; i++) {
		SendTimes[i] = 0.0f;
		LastKeysDown[i] = false;
		KeysDown[i] = false;
		FirstSend[i] = false;
		Strengths[i] = 0.0f;
		Buttons[i] = DefaultButtons[i];
		ScanCodes[i] = DefaultScanCodes[i];
		Repeats[i] = DefaultRepeats[i];
	}
	AddToMaster(100000);
}

// 0x005611F0
uiInput::~uiInput()
{
}

// 0x00561200
void uiInput::InitClass()
{
	for (int i = 0; i < KeyCount; i++)
		DefaultRepeats[i] = true;
	DefaultDevices = 0x33331;
	DefaultBlocks = UpBlocksDown | LeftBlocksRight | CancelBlocksAccept;
	RepeatInterval = 0.15f;
	RepeatDelay = 0.5f;
	DefaultStickThreshold = 0.7f;
	DefaultKeyStrength = 0.7f;

	DefaultScanCodes[Accept] = KEY_RETURN;
	DefaultScanCodes[Cancel] = KEY_BACKSPACE;
	DefaultScanCodes[Up] = KEY_UP;
	DefaultScanCodes[Down] = KEY_DOWN;
	DefaultScanCodes[Left] = KEY_LEFT;
	DefaultScanCodes[Right] = KEY_RIGHT;
	DefaultScanCodes[Start] = KEY_SPACE;
	DefaultScanCodes[Select] = KEY_TAB;
	DefaultScanCodes[Extra1] = KEY_F1;
	DefaultScanCodes[Extra2] = KEY_F2;
	DefaultScanCodes[Extra3] = KEY_F3;
	DefaultScanCodes[Extra4] = KEY_F4;

	DefaultButtons[Accept] = ioPad::CROSS;
	DefaultButtons[Cancel] = ioPad::TRIANGLE;
	DefaultButtons[Up] = ioPad::UP;
	DefaultButtons[Down] = ioPad::DOWN;
	DefaultButtons[Left] = ioPad::LEFT;
	DefaultButtons[Right] = ioPad::RIGHT;
	DefaultButtons[Start] = ioPad::START;
	DefaultButtons[Select] = ioPad::SELECT;
	DefaultButtons[Extra1] = ioPad::CIRCLE;
	DefaultButtons[Extra2] = ioPad::SQUARE;
	DefaultButtons[Extra3] = ioPad::L2;
	DefaultButtons[Extra4] = ioPad::R2;

	Pressures[0].Index = 0;
	Pressures[0].Button = ioPad::RIGHT;
	Pressures[1].Index = 1;
	Pressures[1].Button = ioPad::LEFT;
	Pressures[2].Index = 2;
	Pressures[2].Button = ioPad::UP;
	Pressures[3].Index = 3;
	Pressures[3].Button = ioPad::DOWN;
	Pressures[4].Index = 4;
	Pressures[4].Button = ioPad::TRIANGLE;
	Pressures[5].Index = 5;
	Pressures[5].Button = ioPad::CIRCLE;
	Pressures[6].Index = 6;
	Pressures[6].Button = ioPad::CROSS;
	Pressures[7].Index = 7;
	Pressures[7].Button = ioPad::SQUARE;
	Pressures[8].Index = 8;
	Pressures[8].Button = ioPad::L1;
	Pressures[9].Index = 9;
	Pressures[9].Button = ioPad::R1;
	Pressures[10].Index = 10;
	Pressures[10].Button = ioPad::L2;
	Pressures[11].Index = 11;
	Pressures[11].Button = ioPad::R2;
	Initialized = true;
}

// 0x00561420
void uiInput::AddReceiver(const uiRef<uiWidget> &receiver, unsigned int event, uiEventMethod method)
{
	if (event == uiInputAny) {
		uiWidget::AddReceiver(receiver, uiInputAccept, method);
		uiWidget::AddReceiver(receiver, uiInputCancel, method);
		uiWidget::AddReceiver(receiver, uiInputUp, method);
		uiWidget::AddReceiver(receiver, uiInputDown, method);
		uiWidget::AddReceiver(receiver, uiInputLeft, method);
		uiWidget::AddReceiver(receiver, uiInputRight, method);
		uiWidget::AddReceiver(receiver, uiInputStart, method);
		uiWidget::AddReceiver(receiver, uiInputSelect, method);
		uiWidget::AddReceiver(receiver, uiInputExtra1, method);
		uiWidget::AddReceiver(receiver, uiInputExtra2, method);
		uiWidget::AddReceiver(receiver, uiInputExtra3, method);
		uiWidget::AddReceiver(receiver, uiInputExtra4, method);
	} else
		uiWidget::AddReceiver(receiver, event, method);
}

// 0x00561500
void uiInput::RemoveReceiver(const uiRef<uiWidget> &receiver, unsigned int event)
{
	if (event == uiInputAny) {
		uiWidget::RemoveReceiver(receiver, uiInputAccept);
		uiWidget::RemoveReceiver(receiver, uiInputCancel);
		uiWidget::RemoveReceiver(receiver, uiInputUp);
		uiWidget::RemoveReceiver(receiver, uiInputDown);
		uiWidget::RemoveReceiver(receiver, uiInputLeft);
		uiWidget::RemoveReceiver(receiver, uiInputRight);
		uiWidget::RemoveReceiver(receiver, uiInputStart);
		uiWidget::RemoveReceiver(receiver, uiInputSelect);
		uiWidget::RemoveReceiver(receiver, uiInputExtra1);
		uiWidget::RemoveReceiver(receiver, uiInputExtra2);
		uiWidget::RemoveReceiver(receiver, uiInputExtra3);
		uiWidget::RemoveReceiver(receiver, uiInputExtra4);
	} else
		uiWidget::RemoveReceiver(receiver, event);
}

// 0x005615D0
void uiInput::Reset()
{
	float time = uiBase::GetTime();
	IgnoreKeysDown = true;
	for (int i = 0; i < KeyCount; i++) {
		SendTimes[i] = time;
		LastKeysDown[i] = true;
		KeysDown[i] = false;
		FirstSend[i] = true;
	}
}

// 0x00561610
bool uiInput::IsKeySent(int key)
{
	if (IsActive() && IsUpdated())
		return KeysSent[key];
	return false;
}

// 0x00561640
void uiInput::SetDevices(int devices)
{
	Devices = devices;
}

// 0x00561650
void uiInput::SetDefaultDevices(int devices)
{
	DefaultDevices = devices;
}

// 0x00561660
void uiInput::SetScanCode(int key, int scanCode)
{
	ScanCodes[key] = scanCode;
}

// 0x00561680
void uiInput::SetDefaultScanCode(int key, int scanCode)
{
	DefaultScanCodes[key] = scanCode;
}

// 0x00561690
void uiInput::SetButton(int key, unsigned int button)
{
	Buttons[key] = button;
}

// 0x005616A0
unsigned int uiInput::GetEventIdMatchingKeyId(int key)
{
	switch (key) {
	case Accept:
		return uiInputAccept;
	case Cancel:
		return uiInputCancel;
	case Up:
		return uiInputUp;
	case Down:
		return uiInputDown;
	case Left:
		return uiInputLeft;
	case Right:
		return uiInputRight;
	case Start:
		return uiInputStart;
	case Select:
		return uiInputSelect;
	case Extra1:
		return uiInputExtra1;
	case Extra2:
		return uiInputExtra2;
	case Extra3:
		return uiInputExtra3;
	case Extra4:
		return uiInputExtra4;
	default:
		Quitf("uiInput::GetEventIdMatchingKeyId: unsupported key id: %d", key);
		return 0;
	}
}


// 0x00561760
bool uiInput::IsKeyDue(int key)
{
	if (IsActive() && IsUpdated() && KeysDown[key]) {
		if (!LastKeysDown[key])
			return true;
		if (Repeats[key]) {
			float time = uiBase::GetTime();
			return FirstSend[key] == true ? Abs(SendTimes[key] - time) > RepeatDelay : Abs(SendTimes[key] - time) > RepeatInterval;
		}
	}
	return false;
}

// 0x00561810
void uiInput::ReadStick(int pad, bool *down)
{
	if (pad == 0) {
		if (!(Devices & PadStick))
			return;
	} else if (pad == 1) {
		if (!(Devices & PadStick << PadShift))
			return;
	} else if (pad == 2) {
		if (!(Devices & PadStick << 2 * PadShift))
			return;
	} else if (pad == 3) {
		if (!(Devices & PadStick << 3 * PadShift))
			return;
	}

	const ioPad &state = ioPad::GetPad(pad);
	bool wheel = false;
	if (ioJoystick::GetStick(pad).HasDevice()) {
		DIDEVICEINSTANCEW info;
		ioJoystick::GetStick(pad).GetDeviceInfo(&info);
		if (GET_DIDEVICE_TYPE(info.dwDevType) == DI8DEVTYPE_DRIVING)
			wheel = true;
		if (state.AreSticksOn() == true && state.IsConnected() && !wheel) {
			if (state.GetLeftY() < -StickThreshold)
				down[Up] = true;
			if (state.GetLeftY() > StickThreshold)
				down[Down] = true;
			if (state.GetLeftX() < -StickThreshold)
				down[Left] = true;
			if (state.GetLeftX() > StickThreshold)
				down[Right] = true;
		}
	}
}

// 0x00561920
void uiInput::AddStickStrength(float x, float y)
{
	if (x < 0.0f)
		Strengths[Left] = Max(Strengths[Left], x * -1.0f);
	else
		Strengths[Right] = Max(Strengths[Right], x);
	if (y < 0.0f)
		Strengths[Up] = Max(Strengths[Up], y * -1.0f);
	else
		Strengths[Down] = Max(Strengths[Down], y);
}

// 0x00561A60
bool uiInput::IsKeyAllowed(int key, const bool *down, int blocks)
{
	switch (key) {
	case Accept:
		return !(blocks & CancelBlocksAccept && down[Cancel] || blocks & StartBlocksAccept && down[Start]);
	case Cancel:
		return !(blocks & CancelBlocksAccept && down[Accept]);
	case Up:
		return !(blocks & UpBlocksDown && down[Down]);
	case Down:
		return !(blocks & UpBlocksDown && down[Up]);
	case Left:
		return !(blocks & LeftBlocksRight && down[Right]);
	case Right:
		return !(blocks & LeftBlocksRight && down[Left]);
	default:
		return true;
	}
}

// 0x00561B60
bool uiInput::IsKeyDown(int key)
{
	if (IsActive() && IsUpdated() && IsKeyAllowed(key, KeysDown, Blocks))
		return KeysDown[key];
	return false;
}

// 0x00561BB0
bool uiInput::IsKeyPressed(int key)
{
	if (IsKeyAllowed(key, KeysDown, Blocks))
		return IsKeySent(key);
	return false;
}

// The pads of the PlayStation 2 tell how hard a button is pressed. On the PC there is only the loop left.
inline float uiInput::GetPressure(const ioPad &pad, unsigned int button)
{
	float pressure = 0.0f;
	for (int i = 0; i < KeyCount; i++) {
		if (button & Pressures[i].Button)
			pressure = pad.GetPressure(Pressures[i].Index);
	}
	return pressure;
}

// 0x005619E0
float uiInput::GetButtonStrength(int pad, int key)
{
	float strength = 0.0f;
	const ioPad &state = ioPad::GetPad(pad);
	unsigned int buttons = state.GetButtons();
	if (state.IsUnknown08() == true) {
		strength = Max(strength, GetPressure(state, Buttons[key]));
		buttons &= ioPad::SELECT | ioPad::L3 | ioPad::R3 | ioPad::START;
	}
	if (Buttons[key] & buttons)
		strength = Max(strength, KeyStrength);
	return strength;
}

// 0x00561BF0
void uiInput::ReadKeys(bool *down)
{
	unsigned int buttons[ioPad::MaxPads];
	int i;
	for (i = 0; i < ioPad::MaxPads; i++)
		buttons[i] = ioPad::GetPad(i).GetButtonsIfConnected();
	for (i = 0; i < KeyCount; i++) {
		down[i] = false;
		if (Devices & Keyboard && ioKeyboard::KeyDown(ScanCodes[i]))
			down[i] = true;

		int pad1, pad2, pad3, pad4;
		if (i < Up) {
			pad1 = PadAll;
			pad2 = PadAll << PadShift;
			pad3 = PadAll << 2 * PadShift;
			pad4 = PadAll << 3 * PadShift;
		} else if (i < Extra1) {
			pad1 = PadDirections;
			pad2 = PadDirections << PadShift;
			pad3 = PadDirections << 2 * PadShift;
			pad4 = PadDirections << 3 * PadShift;
		} else {
			pad1 = PadExtras;
			pad2 = PadExtras << PadShift;
			pad3 = PadExtras << 2 * PadShift;
			pad4 = PadExtras << 3 * PadShift;
		}
		if (Devices & pad1 && Buttons[i] & buttons[0])
			down[i] = true;
		if (Devices & pad2 && Buttons[i] & buttons[1])
			down[i] = true;
		if (Devices & pad3 && Buttons[i] & buttons[2])
			down[i] = true;
		if (Devices & pad4 && Buttons[i] & buttons[3])
			down[i] = true;
	}
	for (i = 0; i < ioPad::MaxPads; i++)
		ReadStick(i, down);
}

// 0x00561D70
void uiInput::ReadStickStrength(int pad)
{
	if (ioPad::GetPad(pad).AreSticksOn() && ioPad::GetPad(pad).IsConnected()) {
		float x = AddDeadZone(ioPad::GetPad(pad).GetLeftX(), StickThreshold);
		float y = AddDeadZone(ioPad::GetPad(pad).GetLeftY(), StickThreshold);
		AddStickStrength(x, y);
	}
}

// 0x00561DF0
void uiInput::ReadButtonStrengths(int pad)
{
	Strengths[Accept] = Max(Strengths[Accept], GetButtonStrength(pad, Accept));
	Strengths[Cancel] = Max(Strengths[Cancel], GetButtonStrength(pad, Cancel));
	Strengths[Start] = Max(Strengths[Start], GetButtonStrength(pad, Start));
	Strengths[Select] = Max(Strengths[Select], GetButtonStrength(pad, Select));
}

// 0x00561EB0
void uiInput::ReadDirectionStrengths(int pad)
{
	if (ioJoystick::GetStick(pad).HasDevice()) {
		DIDEVICEINSTANCEW info;
		ioJoystick::GetStick(pad).GetDeviceInfo(&info);
		if (GET_DIDEVICE_TYPE(info.dwDevType) == DI8DEVTYPE_DRIVING) {
			Strengths[Left] = 0.0f;
			Strengths[Right] = 0.0f;
			Strengths[Up] = 0.0f;
			Strengths[Down] = 0.0f;
			return;
		}
		Strengths[Left] = Max(Strengths[Left], GetButtonStrength(pad, Left));
		Strengths[Right] = Max(Strengths[Right], GetButtonStrength(pad, Right));
		Strengths[Up] = Max(Strengths[Up], GetButtonStrength(pad, Up));
		Strengths[Down] = Max(Strengths[Down], GetButtonStrength(pad, Down));
	}
}

// 0x00561FD0
void uiInput::ReadExtraStrengths(int pad)
{
	Strengths[Extra1] = Max(Strengths[Extra1], GetButtonStrength(pad, Extra1));
	Strengths[Extra2] = Max(Strengths[Extra2], GetButtonStrength(pad, Extra2));
	Strengths[Extra3] = Max(Strengths[Extra3], GetButtonStrength(pad, Extra3));
	Strengths[Extra4] = Max(Strengths[Extra4], GetButtonStrength(pad, Extra4));
}

// 0x00562090
void uiInput::ReadStrengths()
{
	int i;
	for (i = 0; i < KeyCount; i++)
		Strengths[i] = 0.0f;
	if (Devices & Keyboard) {
		for (i = 0; i < KeyCount; i++) {
			if (ioKeyboard::KeyDown(ScanCodes[i]))
				Strengths[i] = Max(Strengths[i], KeyStrength);
		}
	}

	if (Devices & PadStick)
		ReadStickStrength(0);
	if (Devices & PadStick << PadShift)
		ReadStickStrength(1);
	if (Devices & PadStick << 2 * PadShift)
		ReadStickStrength(2);
	if (Devices & PadStick << 3 * PadShift)
		ReadStickStrength(3);

	if (Devices & PadAll)
		ReadButtonStrengths(0);
	if (Devices & PadAll << PadShift)
		ReadButtonStrengths(1);
	if (Devices & PadAll << 2 * PadShift)
		ReadButtonStrengths(2);
	if (Devices & PadAll << 3 * PadShift)
		ReadButtonStrengths(3);

	if (Devices & PadDirections)
		ReadDirectionStrengths(0);
	if (Devices & PadDirections << PadShift)
		ReadDirectionStrengths(1);
	if (Devices & PadDirections << 2 * PadShift)
		ReadDirectionStrengths(2);
	if (Devices & PadDirections << 3 * PadShift)
		ReadDirectionStrengths(3);

	if (Devices & PadExtras)
		ReadExtraStrengths(0);
	if (Devices & PadExtras << PadShift)
		ReadExtraStrengths(1);
	if (Devices & PadExtras << 2 * PadShift)
		ReadExtraStrengths(2);
	if (Devices & PadExtras << 3 * PadShift)
		ReadExtraStrengths(3);
}

// 0x00562320
void uiInput::Update()
{
	float time = uiBase::GetTime();
	uiWidget::Update();
	if (IsActive()) {
		int i;
		if (IgnoreKeysDown) {
			for (i = 0; i < KeyCount; i++)
				LastKeysDown[i] = true;
			IgnoreKeysDown = false;
		} else {
			for (i = 0; i < KeyCount; i++)
				LastKeysDown[i] = KeysDown[i];
		}
		ReadStrengths();
		ReadKeys(KeysDown);
		for (i = 0; i < KeyCount; i++) {
			KeysSent[i] = IsKeyDue(i);
			if (KeysSent[i]) {
				if (IsKeyAllowed(i, KeysDown, Blocks))
					SendEvent(GetEventIdMatchingKeyId(i), 0);
				FirstSend[i] = !LastKeysDown[i];
				SendTimes[i] = time;
			}
		}
	}
}
