// Names: see keyboard.h. s_keybDI, g_keybDev, hwndTop and dipdw are in the exe's messages.
#include "keyboard.h"
#include "winpriv.h"
#include "data/regress.h"
#include <string.h>


static IDirectInput8W *s_keybDI;
IDirectInputDevice8W *g_keybDev;

int ioKeyboard::m_Active;
unsigned char ioKeyboard::m_Keys[2][256];

// 0x00603300
int ioKeyboard::GetBufferedText(char *buffer, int size)
{
	bool shift = m_Keys[m_Active][DIK_LSHIFT] || m_Keys[m_Active][DIK_RSHIFT];
	int length = 0;
	int count = GetBufferedInput(buffer, 3);

	for (int i = 0; i < count; i++) {
		switch (buffer[i]) {
		case DIK_NUMPAD1:
			if (shift)
				break;
		case DIK_1:
			buffer[length++] = !shift ? '1' : '!';
			break;
		case DIK_NUMPAD2:
			if (shift)
				break;
		case DIK_2:
			buffer[length++] = !shift ? '2' : '@';
			break;
		case DIK_NUMPAD3:
			if (shift)
				break;
		case DIK_3:
			buffer[length++] = !shift ? '3' : '#';
			break;
		case DIK_NUMPAD4:
			if (shift)
				break;
		case DIK_4:
			buffer[length++] = !shift ? '4' : '$';
			break;
		case DIK_NUMPAD5:
			if (shift)
				break;
		case DIK_5:
			buffer[length++] = !shift ? '5' : '%';
			break;
		case DIK_NUMPAD6:
			if (shift)
				break;
		case DIK_6:
			buffer[length++] = !shift ? '6' : '^';
			break;
		case DIK_NUMPAD7:
			if (shift)
				break;
		case DIK_7:
			buffer[length++] = !shift ? '7' : '&';
			break;
		case DIK_NUMPAD8:
			if (shift)
				break;
		case DIK_8:
			buffer[length++] = !shift ? '8' : '*';
			break;
		case DIK_NUMPAD9:
			if (shift)
				break;
		case DIK_9:
			buffer[length++] = !shift ? '9' : '(';
			break;
		case DIK_NUMPAD0:
			if (shift)
				break;
		case DIK_0:
			buffer[length++] = !shift ? '0' : ')';
			break;
		case DIK_MINUS:
			buffer[length++] = !shift ? '-' : '_';
			break;
		case DIK_EQUALS:
			buffer[length++] = !shift ? '=' : '+';
			break;
		case DIK_BACK:
			buffer[length++] = DIK_BACK;
			break;
		case DIK_Q:
			buffer[length++] = !shift ? 'q' : 'Q';
			break;
		case DIK_W:
			buffer[length++] = !shift ? 'w' : 'W';
			break;
		case DIK_E:
			buffer[length++] = !shift ? 'e' : 'E';
			break;
		case DIK_R:
			buffer[length++] = !shift ? 'r' : 'R';
			break;
		case DIK_T:
			buffer[length++] = !shift ? 't' : 'T';
			break;
		case DIK_Y:
			buffer[length++] = !shift ? 'y' : 'Y';
			break;
		case DIK_U:
			buffer[length++] = !shift ? 'u' : 'U';
			break;
		case DIK_I:
			buffer[length++] = !shift ? 'i' : 'I';
			break;
		case DIK_O:
			buffer[length++] = !shift ? 'o' : 'O';
			break;
		case DIK_P:
			buffer[length++] = !shift ? 'p' : 'P';
			break;
		case DIK_LBRACKET:
			buffer[length++] = !shift ? '[' : '{';
			break;
		case DIK_RBRACKET:
			buffer[length++] = !shift ? ']' : '}';
			break;
		case DIK_A:
			buffer[length++] = !shift ? 'a' : 'A';
			break;
		case DIK_S:
			buffer[length++] = !shift ? 's' : 'S';
			break;
		case DIK_D:
			buffer[length++] = !shift ? 'd' : 'D';
			break;
		case DIK_F:
			buffer[length++] = !shift ? 'f' : 'F';
			break;
		case DIK_G:
			buffer[length++] = !shift ? 'g' : 'G';
			break;
		case DIK_H:
			buffer[length++] = !shift ? 'h' : 'H';
			break;
		case DIK_J:
			buffer[length++] = !shift ? 'j' : 'J';
			break;
		case DIK_K:
			buffer[length++] = !shift ? 'k' : 'K';
			break;
		case DIK_L:
			buffer[length++] = !shift ? 'l' : 'L';
			break;
		case DIK_SEMICOLON:
			buffer[length++] = !shift ? ';' : ':';
			break;
		case DIK_APOSTROPHE:
			buffer[length++] = !shift ? '\'' : '"';
			break;
		case DIK_BACKSLASH:
			buffer[length++] = !shift ? '\\' : '|';
			break;
		case DIK_Z:
			buffer[length++] = !shift ? 'z' : 'Z';
			break;
		case DIK_X:
			buffer[length++] = !shift ? 'x' : 'X';
			break;
		case DIK_C:
			buffer[length++] = !shift ? 'c' : 'C';
			break;
		case DIK_V:
			buffer[length++] = !shift ? 'v' : 'V';
			break;
		case DIK_B:
			buffer[length++] = !shift ? 'b' : 'B';
			break;
		case DIK_N:
			buffer[length++] = !shift ? 'n' : 'N';
			break;
		case DIK_M:
			buffer[length++] = !shift ? 'm' : 'M';
			break;
		case DIK_COMMA:
			buffer[length++] = !shift ? ',' : '<';
			break;
		case DIK_PERIOD:
			buffer[length++] = !shift ? '.' : '>';
			break;
		case DIK_SLASH:
			buffer[length++] = !shift ? '/' : '?';
			break;
		case DIK_SPACE:
			buffer[length++] = ' ';
			break;
		}
	}
	return length;
}

// 0x00603890
void ioKeyboard::Begin(bool useWindow)
{
	diInit();
	s_keybDI = lpDI;
	s_keybDI->AddRef();
	CHECK(s_keybDI->CreateDevice(GUID_SysKeyboard,&g_keybDev,NULL));

	HWND hwndTop = hwndMain;
	while (GetParent(hwndTop))
		hwndTop = GetParent(hwndTop);
	CHECK(g_keybDev->SetCooperativeLevel(hwndTop,DISCL_FOREGROUND | DISCL_NONEXCLUSIVE));
	CHECK(g_keybDev->SetDataFormat(&c_dfDIKeyboard));

	DIPROPDWORD dipdw;
	dipdw.diph.dwSize = sizeof(DIPROPDWORD);
	dipdw.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	dipdw.diph.dwHow = DIPH_DEVICE;
	dipdw.diph.dwObj = 0;
	dipdw.dwData = 32;
	CHECK(g_keybDev->SetProperty(DIPROP_BUFFERSIZE, &dipdw.diph));

	g_keybDev->Acquire();
}

// 0x006039D0
void ioKeyboard::End()
{
	if (g_keybDev) {
		g_keybDev->Unacquire();
		g_keybDev->Release();
		g_keybDev = NULL;
	}
	if (s_keybDI) {
		s_keybDI->Release();
		s_keybDI = NULL;
	}
}

// 0x00603A10
void ioKeyboard::Update()
{
	if (datRegress::IsActive()) {
		m_Active ^= 1;
		datRegress::GetKeys(m_Keys[m_Active]);
		return;
	}
	if (!g_keybDev) {
		memcpy(m_Keys[1], m_Keys[0], sizeof(m_Keys[0]));
		return;
	}

	if (g_keybDev->GetDeviceState(sizeof(m_Keys[0]), m_Keys[m_Active ^ 1]) != DI_OK) {
		if (g_keybDev->Acquire() != DI_OK)
			return;
		if (g_keybDev->GetDeviceState(sizeof(m_Keys[0]), m_Keys[m_Active ^ 1]) != DI_OK)
			return;
	}
	m_Active ^= 1;
}

// 0x00603A90
int ioKeyboard::GetBufferedInput(char *buffer, int size)
{
	if (datRegress::IsActive())
		return datRegress::GetPresses(buffer, size);
	if (!g_keybDev)
		return 0;

	DIDEVICEOBJECTDATA data[32];
	DWORD count = 32;
	int length = 0;

	if (SUCCEEDED(g_keybDev->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), data, &count, 0))) {
		if (count) {
			if (count > 32)
				count = 32;
			for (DWORD i = 0; i < count; i++) {
				if (data[i].dwData & 0x80) {
					if (!buffer)
						m_Keys[m_Active][data[i].dwOfs & 0xFF] = 0x80;
					if (length < size)
						buffer[length++] = (char)data[i].dwOfs;
				}
			}
		}
		return length;
	}
	return 0;
}
