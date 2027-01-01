// Names: see pad.h.
#include "pad.h"
#include "joystick.h"
#include "keyboard.h"
#include "dinput8.h"


enum { KeyCount = 18 };

struct ioPadKey {
	int Key;
	unsigned int Button;
};

// The keys that stand for the buttons of a pad when sm_UseKeymap is set. Our name.
static ioPadKey KeyMap[KeyCount] = {
	{ DIK_I, ioPad::TRIANGLE },
	{ DIK_K, ioPad::CROSS },
	{ DIK_J, ioPad::SQUARE },
	{ DIK_L, ioPad::CIRCLE },
	{ DIK_9, ioPad::R1 },
	{ DIK_O, ioPad::R2 },
	{ DIK_W, ioPad::UP },
	{ DIK_A, ioPad::LEFT },
	{ DIK_S, ioPad::DOWN },
	{ DIK_D, ioPad::RIGHT },
	{ DIK_2, ioPad::L1 },
	{ DIK_Q, ioPad::L2 },
	{ DIK_T, ioPad::SELECT },
	{ DIK_Y, ioPad::START },
	{ DIK_LEFT, ioPad::LEFT },
	{ DIK_DOWN, ioPad::DOWN },
	{ DIK_RIGHT, ioPad::RIGHT },
	{ DIK_UP, ioPad::UP },
};

// The button of the pad for each button of a joystick, by the type of the joystick. Our name.
static unsigned int ButtonMaps[][16] = {
	{ ioPad::TRIANGLE, ioPad::SQUARE, ioPad::CROSS, ioPad::CIRCLE, ioPad::R1, ioPad::R2, ioPad::L1, ioPad::L2,
	  ioPad::START, ioPad::SELECT, ioPad::R3, ioPad::L3 },	// TYPE_UNKNOWN
	{ ioPad::TRIANGLE, ioPad::SQUARE, ioPad::CROSS, ioPad::CIRCLE, ioPad::R1, ioPad::R2, ioPad::L1, ioPad::L2,
	  ioPad::START, ioPad::SELECT, ioPad::R3, ioPad::L3 },	// TYPE_DIRECTPAD_PRO
	{ ioPad::TRIANGLE, ioPad::CIRCLE, ioPad::CROSS, ioPad::SQUARE, ioPad::L2, ioPad::R2, ioPad::L1, ioPad::R1,
	  ioPad::SELECT, ioPad::START, ioPad::R3, ioPad::L3, ioPad::UP, ioPad::RIGHT, ioPad::DOWN, ioPad::LEFT },	// TYPE_SMART_JOY_PAD
	{ ioPad::CROSS, ioPad::CIRCLE, ioPad::R2, ioPad::SQUARE, ioPad::TRIANGLE, ioPad::L2, ioPad::L1, ioPad::R1,
	  ioPad::START },	// TYPE_SIDEWINDER
	{ ioPad::TRIANGLE, ioPad::CIRCLE, ioPad::CROSS, ioPad::SQUARE, ioPad::L2, ioPad::R2, ioPad::L1, ioPad::R1,
	  ioPad::SELECT, ioPad::L3, ioPad::R3, ioPad::START, ioPad::UP, ioPad::RIGHT, ioPad::DOWN, ioPad::LEFT },	// TYPE_XK_PC200X
	{ ioPad::TRIANGLE, ioPad::CIRCLE, ioPad::CROSS, ioPad::SQUARE, ioPad::L2, ioPad::R2, ioPad::L1, ioPad::R1,
	  ioPad::START, ioPad::SELECT, ioPad::L3, ioPad::R3, ioPad::UP, ioPad::RIGHT, ioPad::DOWN, ioPad::LEFT },	// TYPE_MP_8866
	{ ioPad::TRIANGLE, ioPad::CIRCLE, ioPad::CROSS, ioPad::SQUARE, ioPad::L1, ioPad::R1, ioPad::L2, ioPad::R2,
	  ioPad::START, ioPad::SELECT, ioPad::L3, ioPad::R3, ioPad::UP, ioPad::RIGHT, ioPad::DOWN, ioPad::LEFT },	// TYPE_6
	{ ioPad::TRIANGLE, ioPad::CIRCLE, ioPad::CROSS, ioPad::SQUARE, ioPad::L2, ioPad::R2, ioPad::L1, ioPad::R1,
	  ioPad::START, ioPad::SELECT, ioPad::L3, ioPad::R3 },	// TYPE_PSX_USB_ADAPTOR
	{ ioPad::CROSS, ioPad::SQUARE, ioPad::TRIANGLE, ioPad::CIRCLE, ioPad::R1, ioPad::R2, ioPad::L1, ioPad::L2,
	  ioPad::START, ioPad::SELECT, ioPad::R3, ioPad::L3 },	// TYPE_WINGMAN_CORDLESS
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
			LeftX = stick.Axes[0] >> 8;
			LeftY = stick.Axes[1] >> 8;

			if (stick.AxisCount >= 4) {
				if (stick.Type == ioJoystick::TYPE_6) {
					RightX = stick.Axes[6] >> 8;
					RightY = stick.Axes[2] >> 8;
				} else if (stick.Type == ioJoystick::TYPE_SMART_JOY_PAD || stick.Type == ioJoystick::TYPE_XK_PC200X || stick.Type == ioJoystick::TYPE_MP_8866) {
					RightX = stick.Axes[2] >> 8;
					RightY = stick.Axes[5] >> 8;
				} else if (stick.Type == ioJoystick::TYPE_PSX_USB_ADAPTOR) {
					RightX = stick.Axes[5] >> 8;
					RightY = stick.Axes[2] >> 8;
				} else if (stick.Type == ioJoystick::TYPE_WINGMAN_CORDLESS) {
					RightX = stick.Axes[5] >> 8;
					RightY = stick.Axes[6] >> 8;
				} else {
					RightX = stick.Axes[2] >> 8;
					RightY = stick.Axes[3] >> 8;
				}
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

			if (stick.PovCount && stick.ButtonCount + 4 < 32) {
				short pov = stick.Povs[0];
				if (pov == 0) {
					Buttons |= 1 << stick.ButtonCount;
				} else if (pov == 4500) {
					Buttons |= 1 << stick.ButtonCount;
					Buttons |= 1 << (stick.ButtonCount + 1);
				} else if (pov == 9000) {
					Buttons |= 1 << (stick.ButtonCount + 1);
				} else if (pov == 13500) {
					Buttons |= 1 << (stick.ButtonCount + 1);
					Buttons |= 1 << (stick.ButtonCount + 2);
				} else if (pov == 18000) {
					Buttons |= 1 << (stick.ButtonCount + 2);
				} else if (pov == 22500) {
					Buttons |= 1 << (stick.ButtonCount + 2);
					Buttons |= 1 << (stick.ButtonCount + 3);
				} else if (pov == 27000) {
					Buttons |= 1 << (stick.ButtonCount + 3);
				} else if (pov == 31500) {
					Buttons |= 1 << (stick.ButtonCount + 3);
					Buttons |= 1 << stick.ButtonCount;
				}
			}

			if (stick.Type == ioJoystick::TYPE_MP_8866 || stick.Type == ioJoystick::TYPE_6) {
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
			} else if (stick.AxisCount == 6) {
				if (stick.Axes[7] < 20000)
					Buttons |= LEFT;
				else if (stick.Axes[7] > 40000)
					Buttons |= RIGHT;
				if (stick.Axes[6] < 20000)
					Buttons |= UP;
				else if (stick.Axes[6] > 40000)
					Buttons |= DOWN;
			}
		}

		int type = stick.Type;
		for (int i = 0; i < 16; i++) {
			if (stick.Buttons & (1 << i))
				Buttons |= ButtonMaps[type][i];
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
