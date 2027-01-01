// Names: see mouse.h. s_mouseDI, s_mouseDev, hwndTop, dipdw and DIMouseCaps are in the exe's messages.
#include "mouse.h"
#include "winpriv.h"
#include "data/regress.h"


static IDirectInput8W *s_mouseDI;
static IDirectInputDevice8W *s_mouseDev;
static DIMOUSESTATE2 s_mouseState;	// our name

bool ioMouse::m_UseWindow;
int ioMouse::m_X;
int ioMouse::m_dX;
int ioMouse::m_Height;
int ioMouse::m_WindowWheel;
unsigned int ioMouse::m_WindowButtons;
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
void ioMouse::Begin(bool useWindow)
{
	m_UseWindow = useWindow;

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
	if (!s_mouseDev) {
		m_dZ = m_WindowWheel;
		m_WindowWheel = 0;
		m_LastButtons = m_Buttons;
		m_Buttons = m_WindowButtons;
		return;
	}

	if (s_mouseDev->GetDeviceState(sizeof(s_mouseState), &s_mouseState) != DI_OK) {
		s_mouseDev->Acquire();
		if (s_mouseDev->GetDeviceState(sizeof(s_mouseState), &s_mouseState) != DI_OK) {
			m_Buttons = 0;
			m_LastButtons = 0;
			return;
		}
	}

	m_dX = s_mouseState.lX;
	m_dY = s_mouseState.lY;
	m_dZ = s_mouseState.lZ / WHEEL_DELTA;
	m_LastButtons = m_Buttons;
	if (m_UseWindow) {
		m_Buttons = m_WindowButtons;
	} else {
		m_Buttons = (s_mouseState.rgbButtons[0] ? 0x01 : 0) | (s_mouseState.rgbButtons[1] ? 0x02 : 0)
			| (s_mouseState.rgbButtons[2] ? 0x04 : 0) | (s_mouseState.rgbButtons[3] ? 0x08 : 0)
			| (s_mouseState.rgbButtons[4] ? 0x10 : 0) | (s_mouseState.rgbButtons[5] ? 0x12 : 0)
			| (s_mouseState.rgbButtons[6] ? 0x14 : 0) | (s_mouseState.rgbButtons[7] ? 0x18 : 0);
	}
}
