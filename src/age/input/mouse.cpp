// Names: see mouse.h. s_mouseDI, s_mouseDev, hwndTop, dipdw and DIMouseCaps are in the exe's messages.
#include "mouse.h"
#include "winpriv.h"
#include "data/regress.h"
#include <SDL3/SDL.h>


static IDirectInput8W *s_mouseDI;
static IDirectInputDevice8W *s_mouseDev;
static DIMOUSESTATE2 s_mouseState;	// our name

int ioMouse::m_X;
int ioMouse::m_dX;
int ioMouse::m_Height;
int ioMouse::m_Y;
int ioMouse::m_Width;
unsigned int ioMouse::m_Buttons;
int ioMouse::m_dZ;
unsigned int ioMouse::m_LastButtons;
int ioMouse::m_dY;
bool ioMouse::m_HasWheel;
float ioMouse::m_InvWidth;
float ioMouse::m_InvHeight;

// 0x006044F0
void ioMouse::Begin()
{
	diInit();
	s_mouseDI = lpDI;
	s_mouseDI->AddRef();
	CHECK(s_mouseDI->CreateDevice(GUID_SysMouse,&s_mouseDev,NULL));

	HWND hwndTop = hwndMain;
	while (GetParent(hwndTop))
		hwndTop = GetParent(hwndTop);
	CHECK(s_mouseDev->SetCooperativeLevel(hwndTop,DISCL_FOREGROUND | DISCL_NONEXCLUSIVE));
	CHECK(s_mouseDev->SetDataFormat(&c_dfDIMouse2));

	DIPROPDWORD dipdw;
	dipdw.diph.dwSize = sizeof(DIPROPDWORD);
	dipdw.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	dipdw.diph.dwHow = DIPH_DEVICE;
	dipdw.diph.dwObj = 0;
	dipdw.dwData = 32;
	CHECK(s_mouseDev->SetProperty(DIPROP_BUFFERSIZE, &dipdw.diph));

	DIDEVCAPS DIMouseCaps;
	DIMouseCaps.dwSize = sizeof(DIDEVCAPS);
	CHECK(s_mouseDev->GetCapabilities(&DIMouseCaps));
	m_HasWheel = (DIMouseCaps.dwFlags & DIDC_ATTACHED) && DIMouseCaps.dwAxes > 2;

	s_mouseDev->Acquire();
}

// 0x00604690
void ioMouse::End()
{
	if (s_mouseDev) {
		s_mouseDev->Unacquire();
		s_mouseDev = NULL;
	}
	if (s_mouseDI) {
		s_mouseDI->Release();
		s_mouseDI = NULL;
	}
}

// 0x006046D0
void ioMouse::Update()
{
	if (datRegress::IsActive())
		return;

	// The window has the position and the buttons, the device what moved.
	float x, y;
	SDL_MouseButtonFlags buttons = SDL_GetMouseState(&x, &y);
	int width, height;
	SDL_GetWindowSize(gfxWindow, &width, &height);
	m_X = (int)x * m_Width / width;
	m_Y = (int)y * m_Height / height;
	m_LastButtons = m_Buttons;
	m_Buttons = (buttons & SDL_BUTTON_LMASK ? 0x01 : 0) | (buttons & SDL_BUTTON_RMASK ? 0x02 : 0) | (buttons & SDL_BUTTON_MMASK ? 0x04 : 0)
		| (buttons & SDL_BUTTON_X1MASK ? 0x08 : 0) | (buttons & SDL_BUTTON_X2MASK ? 0x10 : 0);

	if (s_mouseDev->GetDeviceState(sizeof(s_mouseState), &s_mouseState) != DI_OK) {
		s_mouseDev->Acquire();
		if (s_mouseDev->GetDeviceState(sizeof(s_mouseState), &s_mouseState) != DI_OK)
			return;
	}
	m_dX = s_mouseState.lX;
	m_dY = s_mouseState.lY;
	m_dZ = s_mouseState.lZ / WHEEL_DELTA;
}
