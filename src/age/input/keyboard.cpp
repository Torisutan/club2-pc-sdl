// Names: see keyboard.h.
#include "keyboard.h"
#include "data/regress.h"
#include <SDL3/SDL.h>
#include <string.h>


int ioKeyboard::m_Active;
unsigned char ioKeyboard::m_Keys[2][256];
unsigned char ioKeyboard::Presses[MaxPresses];
int ioKeyboard::NumPresses;

// The scan codes of DirectInput in the order of those of SDL, which are those of USB.
static const unsigned char ScanCodes[] = {
	0, 0, 0, 0,
	0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,	// A to M
	0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C,	// N to Z
	0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,	// 1 to 0
	0x1C, 0x01, 0x0E, 0x0F, 0x39,                        // return, escape, backspace, tab, space
	0x0C, 0x0D, 0x1A, 0x1B, 0x2B, 0x2B, 0x27, 0x28, 0x29, 0x33, 0x34, 0x35,	// - = [ ] \ (and # of other countries) ; ' ` , . /
	0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x57, 0x58,	// caps lock, F1 to F12
	0xB7, 0x46, 0xC5, 0xD2, 0xC7, 0xC9, 0xD3, 0xCF, 0xD1,	// print, scroll lock, pause, insert, home, page up, delete, end, page down
	0xCD, 0xCB, 0xD0, 0xC8,                              // right, left, down, up
	0x45, 0xB5, 0x37, 0x4A, 0x4E, 0x9C,                  // number pad: lock, / * - + enter
	0x4F, 0x50, 0x51, 0x4B, 0x4C, 0x4D, 0x47, 0x48, 0x49, 0x52, 0x53,	// number pad: 1 to 9, 0, point
	0x56, 0xDD                                           // the key beside the left shift in other countries, menu
};

// Left control, shift, alt, Windows, and the same at the right.
static const unsigned char ModifierScanCodes[] = { 0x1D, 0x2A, 0x38, 0xDB, 0x9D, 0x36, 0xB8, 0xDC };

// 0 for a key that the game does not know.
static int GetScanCode(int scanCode)
{
	if (scanCode >= 0 && scanCode < (int)SDL_arraysize(ScanCodes))
		return ScanCodes[scanCode];
	if (scanCode >= SDL_SCANCODE_LCTRL && scanCode <= SDL_SCANCODE_RGUI)
		return ModifierScanCodes[scanCode - SDL_SCANCODE_LCTRL];
	return 0;
}

// 0x00603300
int ioKeyboard::GetBufferedText(char *buffer, int size)
{
	bool shift = m_Keys[m_Active][KEY_LSHIFT] || m_Keys[m_Active][KEY_RSHIFT];
	int length = 0;
	int count = GetBufferedInput(buffer, 3);

	for (int i = 0; i < count; i++) {
		switch (buffer[i]) {
		case KEY_NUMPAD1:
			if (shift)
				break;
			[[fallthrough]];
		case KEY_1:
			buffer[length++] = !shift ? '1' : '!';
			break;
		case KEY_NUMPAD2:
			if (shift)
				break;
			[[fallthrough]];
		case KEY_2:
			buffer[length++] = !shift ? '2' : '@';
			break;
		case KEY_NUMPAD3:
			if (shift)
				break;
			[[fallthrough]];
		case KEY_3:
			buffer[length++] = !shift ? '3' : '#';
			break;
		case KEY_NUMPAD4:
			if (shift)
				break;
			[[fallthrough]];
		case KEY_4:
			buffer[length++] = !shift ? '4' : '$';
			break;
		case KEY_NUMPAD5:
			if (shift)
				break;
			[[fallthrough]];
		case KEY_5:
			buffer[length++] = !shift ? '5' : '%';
			break;
		case KEY_NUMPAD6:
			if (shift)
				break;
			[[fallthrough]];
		case KEY_6:
			buffer[length++] = !shift ? '6' : '^';
			break;
		case KEY_NUMPAD7:
			if (shift)
				break;
			[[fallthrough]];
		case KEY_7:
			buffer[length++] = !shift ? '7' : '&';
			break;
		case KEY_NUMPAD8:
			if (shift)
				break;
			[[fallthrough]];
		case KEY_8:
			buffer[length++] = !shift ? '8' : '*';
			break;
		case KEY_NUMPAD9:
			if (shift)
				break;
			[[fallthrough]];
		case KEY_9:
			buffer[length++] = !shift ? '9' : '(';
			break;
		case KEY_NUMPAD0:
			if (shift)
				break;
			[[fallthrough]];
		case KEY_0:
			buffer[length++] = !shift ? '0' : ')';
			break;
		case KEY_MINUS:
			buffer[length++] = !shift ? '-' : '_';
			break;
		case KEY_EQUALS:
			buffer[length++] = !shift ? '=' : '+';
			break;
		case KEY_BACKSPACE:
			buffer[length++] = KEY_BACKSPACE;
			break;
		case KEY_Q:
			buffer[length++] = !shift ? 'q' : 'Q';
			break;
		case KEY_W:
			buffer[length++] = !shift ? 'w' : 'W';
			break;
		case KEY_E:
			buffer[length++] = !shift ? 'e' : 'E';
			break;
		case KEY_R:
			buffer[length++] = !shift ? 'r' : 'R';
			break;
		case KEY_T:
			buffer[length++] = !shift ? 't' : 'T';
			break;
		case KEY_Y:
			buffer[length++] = !shift ? 'y' : 'Y';
			break;
		case KEY_U:
			buffer[length++] = !shift ? 'u' : 'U';
			break;
		case KEY_I:
			buffer[length++] = !shift ? 'i' : 'I';
			break;
		case KEY_O:
			buffer[length++] = !shift ? 'o' : 'O';
			break;
		case KEY_P:
			buffer[length++] = !shift ? 'p' : 'P';
			break;
		case KEY_LBRACKET:
			buffer[length++] = !shift ? '[' : '{';
			break;
		case KEY_RBRACKET:
			buffer[length++] = !shift ? ']' : '}';
			break;
		case KEY_A:
			buffer[length++] = !shift ? 'a' : 'A';
			break;
		case KEY_S:
			buffer[length++] = !shift ? 's' : 'S';
			break;
		case KEY_D:
			buffer[length++] = !shift ? 'd' : 'D';
			break;
		case KEY_F:
			buffer[length++] = !shift ? 'f' : 'F';
			break;
		case KEY_G:
			buffer[length++] = !shift ? 'g' : 'G';
			break;
		case KEY_H:
			buffer[length++] = !shift ? 'h' : 'H';
			break;
		case KEY_J:
			buffer[length++] = !shift ? 'j' : 'J';
			break;
		case KEY_K:
			buffer[length++] = !shift ? 'k' : 'K';
			break;
		case KEY_L:
			buffer[length++] = !shift ? 'l' : 'L';
			break;
		case KEY_SEMICOLON:
			buffer[length++] = !shift ? ';' : ':';
			break;
		case KEY_APOSTROPHE:
			buffer[length++] = !shift ? '\'' : '"';
			break;
		case KEY_BACKSLASH:
			buffer[length++] = !shift ? '\\' : '|';
			break;
		case KEY_Z:
			buffer[length++] = !shift ? 'z' : 'Z';
			break;
		case KEY_X:
			buffer[length++] = !shift ? 'x' : 'X';
			break;
		case KEY_C:
			buffer[length++] = !shift ? 'c' : 'C';
			break;
		case KEY_V:
			buffer[length++] = !shift ? 'v' : 'V';
			break;
		case KEY_B:
			buffer[length++] = !shift ? 'b' : 'B';
			break;
		case KEY_N:
			buffer[length++] = !shift ? 'n' : 'N';
			break;
		case KEY_M:
			buffer[length++] = !shift ? 'm' : 'M';
			break;
		case KEY_COMMA:
			buffer[length++] = !shift ? ',' : '<';
			break;
		case KEY_PERIOD:
			buffer[length++] = !shift ? '.' : '>';
			break;
		case KEY_SLASH:
			buffer[length++] = !shift ? '/' : '?';
			break;
		case KEY_SPACE:
			buffer[length++] = ' ';
			break;
		}
	}
	return length;
}

// 0x00603A10
void ioKeyboard::Update()
{
	m_Active ^= 1;
	if (datRegress::IsActive()) {
		datRegress::GetKeys(m_Keys[m_Active]);
		return;
	}

	int count;
	const bool *keys = SDL_GetKeyboardState(&count);
	memset(m_Keys[m_Active], 0, sizeof(m_Keys[0]));
	for (int i = 0; i < count; i++) {
		if (keys[i])
			m_Keys[m_Active][GetScanCode(i)] = 0x80;
	}
	m_Keys[m_Active][0] = 0;
}

void ioKeyboard::Press(int scanCode)
{
	int key = GetScanCode(scanCode);
	if (key && NumPresses < MaxPresses)
		Presses[NumPresses++] = (unsigned char)key;
}

// 0x00603A90
int ioKeyboard::GetBufferedInput(char *buffer, int size)
{
	if (datRegress::IsActive())
		return datRegress::GetPresses(buffer, size);

	int length = NumPresses < size ? NumPresses : size;
	memcpy(buffer, Presses, length);
	NumPresses = 0;
	return length;
}
