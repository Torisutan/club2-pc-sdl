// Names: ioKeyboard in mc2hook, mc2hook/age/input/keyboard.h (MIT), and the community list. KeyPressed is as in Midtown Madness 2.
#ifndef INPUT_KEYBOARD_H
#define INPUT_KEYBOARD_H

// The scan codes of DirectInput, which the files with the controls contain.
enum {
	KEY_ESCAPE = 0x01,
	KEY_1 = 0x02,
	KEY_2 = 0x03,
	KEY_3 = 0x04,
	KEY_4 = 0x05,
	KEY_5 = 0x06,
	KEY_6 = 0x07,
	KEY_7 = 0x08,
	KEY_8 = 0x09,
	KEY_9 = 0x0A,
	KEY_0 = 0x0B,
	KEY_MINUS = 0x0C,
	KEY_EQUALS = 0x0D,
	KEY_BACKSPACE = 0x0E,
	KEY_TAB = 0x0F,
	KEY_Q = 0x10,
	KEY_W = 0x11,
	KEY_E = 0x12,
	KEY_R = 0x13,
	KEY_T = 0x14,
	KEY_Y = 0x15,
	KEY_U = 0x16,
	KEY_I = 0x17,
	KEY_O = 0x18,
	KEY_P = 0x19,
	KEY_LBRACKET = 0x1A,
	KEY_RBRACKET = 0x1B,
	KEY_RETURN = 0x1C,
	KEY_LCONTROL = 0x1D,
	KEY_A = 0x1E,
	KEY_S = 0x1F,
	KEY_D = 0x20,
	KEY_F = 0x21,
	KEY_G = 0x22,
	KEY_H = 0x23,
	KEY_J = 0x24,
	KEY_K = 0x25,
	KEY_L = 0x26,
	KEY_SEMICOLON = 0x27,
	KEY_APOSTROPHE = 0x28,
	KEY_GRAVE = 0x29,
	KEY_LSHIFT = 0x2A,
	KEY_BACKSLASH = 0x2B,
	KEY_Z = 0x2C,
	KEY_X = 0x2D,
	KEY_C = 0x2E,
	KEY_V = 0x2F,
	KEY_B = 0x30,
	KEY_N = 0x31,
	KEY_M = 0x32,
	KEY_COMMA = 0x33,
	KEY_PERIOD = 0x34,
	KEY_SLASH = 0x35,
	KEY_RSHIFT = 0x36,
	KEY_MULTIPLY = 0x37,
	KEY_LALT = 0x38,
	KEY_SPACE = 0x39,
	KEY_F1 = 0x3B,
	KEY_F2 = 0x3C,
	KEY_F3 = 0x3D,
	KEY_F4 = 0x3E,
	KEY_F6 = 0x40,
	KEY_NUMPAD7 = 0x47,
	KEY_NUMPAD8 = 0x48,
	KEY_NUMPAD9 = 0x49,
	KEY_NUMPAD4 = 0x4B,
	KEY_NUMPAD5 = 0x4C,
	KEY_NUMPAD6 = 0x4D,
	KEY_NUMPAD1 = 0x4F,
	KEY_NUMPAD2 = 0x50,
	KEY_NUMPAD3 = 0x51,
	KEY_NUMPAD0 = 0x52,
	KEY_DECIMAL = 0x53,
	KEY_NUMPADENTER = 0x9C,
	KEY_RCONTROL = 0x9D,
	KEY_DIVIDE = 0xB5,
	KEY_RALT = 0xB8,
	KEY_HOME = 0xC7,
	KEY_UP = 0xC8,
	KEY_PAGEUP = 0xC9,
	KEY_LEFT = 0xCB,
	KEY_RIGHT = 0xCD,
	KEY_END = 0xCF,
	KEY_DOWN = 0xD0,
	KEY_PAGEDOWN = 0xD1,
	KEY_INSERT = 0xD2,
	KEY_DELETE = 0xD3
};

class ioKeyboard {
public:
	static void Update();
	static void Press(int scanCode);                     // our name: the window reports a key that goes down, by the number that SDL has for it

	// The keys that went down since the last call.
	static int GetBufferedInput(char *buffer, int size);
	// The same as text, for a US keyboard. At most three characters, size is not used. Our name.
	static int GetBufferedText(char *buffer, int size);

	static int KeyDown(int key) { return m_Keys[m_Active][key]; }
	// Is the key down now, and was not in the frame before?
	static int KeyPressed(int key) { return m_Keys[m_Active][key] & (m_Keys[0][key] ^ m_Keys[1][key]); }

private:
	enum { MaxPresses = 32 };

	static int m_Active;
	static unsigned char m_Keys[2][256];
	static unsigned char Presses[MaxPresses];
	static int NumPresses;
};

#endif
