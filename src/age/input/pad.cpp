// Names: see pad.h.
#include "pad.h"
#include "joystick.h"
#include "keyboard.h"


enum { KeyCount = 18 };

struct ioPadKey {
	int Key;
	unsigned int Button;
};

// The keys that stand for the buttons of a pad when sm_UseKeymap is set. Our name.
static ioPadKey KeyMap[KeyCount] = {
	{ KEY_I, ioPad::TRIANGLE },
	{ KEY_K, ioPad::CROSS },
	{ KEY_J, ioPad::SQUARE },
	{ KEY_L, ioPad::CIRCLE },
	{ KEY_9, ioPad::R1 },
	{ KEY_O, ioPad::R2 },
	{ KEY_W, ioPad::UP },
	{ KEY_A, ioPad::LEFT },
	{ KEY_S, ioPad::DOWN },
	{ KEY_D, ioPad::RIGHT },
	{ KEY_2, ioPad::L1 },
	{ KEY_Q, ioPad::L2 },
	{ KEY_T, ioPad::SELECT },
	{ KEY_Y, ioPad::START },
	{ KEY_LEFT, ioPad::LEFT },
	{ KEY_DOWN, ioPad::DOWN },
	{ KEY_RIGHT, ioPad::RIGHT },
	{ KEY_UP, ioPad::UP },
};

// The button of the pad for each button of a joystick, and of a gamepad. Our names.
static const unsigned int JoystickButtons[16] = {
	ioPad::TRIANGLE, ioPad::SQUARE, ioPad::CROSS, ioPad::CIRCLE, ioPad::R1, ioPad::R2, ioPad::L1, ioPad::L2,
	ioPad::START, ioPad::SELECT, ioPad::R3, ioPad::L3
};
static const unsigned int GamepadButtons[16] = {
	ioPad::TRIANGLE, ioPad::CIRCLE, ioPad::CROSS, ioPad::SQUARE, ioPad::L2, ioPad::R2, ioPad::L1, ioPad::R1,
	ioPad::SELECT, 0, ioPad::L3, ioPad::R3, ioPad::START
};

ioPad ioPad::PADS[MaxPads];
bool ioPad::sm_UseKeymap;

// 0x00603B40
ioPad::ioPad()
{
	Type = 1;
	Unknown08 = false;
	LastButtons = 0;
}

// 0x00603B60
void ioPad::Begin(int index)
{
	HasSticks = ioJoystick::StickCount && ioJoystick::STICKS[0].AxisCount >= 2;
	LeftX = LeftY = RightX = RightY = 0x80;
	Type = 4;
}

// 0x00603BA0
void ioPad::Update()
{
	LastButtons = Buttons;
	Buttons = 0;

	if (sm_UseKeymap) {
		for (int i = 0; i < KeyCount; i++) {
			if (ioKeyboard::KeyDown(KeyMap[i].Key))
				Buttons |= KeyMap[i].Button;
		}
	}

	if (ioJoystick::StickCount > Index) {
		ioJoystick &stick = ioJoystick::STICKS[Index];

		if (HasSticks) {
			LeftX = (unsigned char)(stick.Axes[0] >> 8);
			LeftY = (unsigned char)(stick.Axes[1] >> 8);

			if (stick.AxisCount >= 4) {
				RightX = (unsigned char)(stick.Axes[2] >> 8);
				RightY = (unsigned char)(stick.Axes[stick.IsGamepad() ? 5 : 3] >> 8);
			} else if (stick.PovCount) {
				short pov = stick.Povs[0];
				RightX = RightY = 0x80;
				if (pov == 0)
					RightY = 0;
				else if (pov == 9000)
					RightX = 255;
				else if (pov == 18000)
					RightY = 255;
				else if (pov == 27000)
					RightX = 0;
			}

			short pov = stick.Povs[0];
			if (pov != -1) {
				if (pov < 9000 || pov > 27000)
					Buttons |= UP;
				else if (pov > 9000 && pov < 27000)
					Buttons |= DOWN;
				if (pov > 0 && pov < 18000)
					Buttons |= RIGHT;
				else if (pov > 18000)
					Buttons |= LEFT;
			}
		}

		const unsigned int *buttons = stick.IsGamepad() ? GamepadButtons : JoystickButtons;
		for (int i = 0; i < 16; i++) {
			if (stick.Buttons & (1 << i))
				Buttons |= buttons[i];
		}
	}
}

// 0x006040F0
void ioPad::BeginAll()
{
	for (int i = 0; i < MaxPads; i++) {
		PADS[i].Index = i;
		PADS[i].Begin(i);
	}
}

// 0x00604110
void ioPad::UpdateAll()
{
	for (int i = 0; i < MaxPads; i++)
		PADS[i].Update();
}

// 0x005C3560
void ioPad::EndAll()
{
}
