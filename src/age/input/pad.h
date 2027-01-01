// A game pad in the terms of the PlayStation 2: every joystick, and the keyboard, is turned into its buttons and sticks.
// Names: ioPad in the community list (from Midtown Madness 2). The members and the enumerators have our names.
#ifndef INPUT_PAD_H
#define INPUT_PAD_H

#include "vector/mathutil.h"

class ioPad {
public:
	enum { MaxPads = 4 };

	enum {
		L2 = 0x1,
		R2 = 0x2,
		L1 = 0x4,
		R1 = 0x8,
		TRIANGLE = 0x10,
		CIRCLE = 0x20,
		CROSS = 0x40,
		SQUARE = 0x80,
		SELECT = 0x100,
		L3 = 0x200,
		R3 = 0x400,
		START = 0x800,
		UP = 0x1000,
		RIGHT = 0x2000,
		DOWN = 0x4000,
		LEFT = 0x8000
	};

	ioPad();
	~ioPad() {}

	static void BeginAll();
	static void EndAll();                                // empty, one of many at 0x005C3560
	static void UpdateAll();

	// Our names from here on.
	static const ioPad &GetPad(int index) { return PADS[index]; }
	bool IsConnected() const { return Type == 4; }
	unsigned int GetButtons() const { return Buttons; }
	unsigned int GetButtonsIfConnected() const { return Type == 4 ? Buttons : 0; }
	float GetPressure(int button) const { return 0.0f; }
	// The left stick, from -1 to 1. The exe has copies that are not inlined at 0x0046A270 and 0x0046A2C0.
	float GetLeftX() const { return Clamp((LeftX - 127.5f) * (1.0f / 127.5f), -1.0f, 1.0f); }
	float GetLeftY() const { return Clamp((LeftY - 127.5f) * (1.0f / 127.5f), -1.0f, 1.0f); }
	float GetRightX() const { return Clamp((RightX - 127.5f) * (1.0f / 127.5f), -1.0f, 1.0f); }	// not inlined at 0x00426460
	// 0x0046A220 is the copy that is not inlined.
	float GetRightY() const { return Clamp((RightY - 127.5f) * (1.0f / 127.5f), -1.0f, 1.0f); }
	unsigned int GetPressed() const { return (LastButtons ^ Buttons) & Buttons; }	// the buttons that were not down in the frame before
	unsigned int GetChanged() const { return LastButtons ^ Buttons; }
	bool AreSticksOn() const { return HasSticks; }
	bool IsUnknown08() const { return Unknown08; }

private:
	friend class ioMapper;

	void Begin(int index);
	void Update();

	static ioPad PADS[MaxPads];
	static bool sm_UseKeymap;

	int Index;                      // +0x00
	int Type;                       // +0x04, 1 at first, 4 after Begin
	bool Unknown08;                 // +0x08
	unsigned int Buttons;           // +0x0C
	unsigned char LeftX;            // +0x10, 0 to 255 with 128 in the middle
	unsigned char LeftY;            // +0x11
	unsigned char RightX;           // +0x12
	unsigned char RightY;           // +0x13
	bool HasSticks;                 // +0x14
	unsigned int LastButtons;       // +0x18
};

#endif
