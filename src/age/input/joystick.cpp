// Names: see joystick.h. dev and dc are in the exe's messages.
#include "joystick.h"
#include "winpriv.h"
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>


// Narrows size characters. Our name.
inline char *UnicodeToAscii(char *dest, const wchar_t *src, int size)
{
	for (int i = 0; i < size; i++)
		dest[i] = (char)src[i];
	return dest;
}

// A temporary narrow copy of a string, on the stack of the caller, like W2A of ATL. Our names; data/unicode.h has the opposite.
#define USES_ASCII int asciiSize
#define ASCII_COPY(string) \
	(!(string) ? 0 : (asciiSize = wcslen(string) + 1, UnicodeToAscii((char *)_alloca(asciiSize), string, asciiSize)))

int ioJoystick::StickCount;
ioJoystick ioJoystick::STICKS[MaxSticks];

// 0x00604970
void ioJoystick::GetDeviceInfo(DIDEVICEINSTANCEW *info)
{
	info->dwSize = sizeof(DIDEVICEINSTANCEW);
	m_Device->GetDeviceInfo(info);
}

// 0x00604990
BOOL CALLBACK ioJoystick::EnumDeviceProc(const DIDEVICEINSTANCEW *instance, void *context)
{
	USES_ASCII;
	const char *product = ASCII_COPY(instance->tszProductName);
	const char *name = ASCII_COPY(instance->tszInstanceName);

	const char *type = getenv("JOYSTICK_TYPE");
	if (type) {
		STICKS[StickCount].Type = atoi(type);
	} else if (!strcmp("PSX/USB Pad Adaptor (4-axis, 12-button, POV,effects)", product)) {
		STICKS[StickCount].Type = TYPE_PSX_USB_ADAPTOR;
	} else if (!strcmp("USB PSX JOYDAPTER", product) || !strcmp("USB PSX JOYDAPTER", name)) {
		STICKS[StickCount].Type = TYPE_SMART_JOY_PAD;
	} else if (!strcmp("DirectPad Pro Controller", product)) {
		STICKS[StickCount].Type = TYPE_DIRECTPAD_PRO;
	} else if (!strncmp("Microsoft SideWinder Game Pad Pro", product, 33) || !strncmp("SideWinder Game Pad Pro", name, 23)) {
		STICKS[StickCount].Type = TYPE_SIDEWINDER;
	} else if (!strcmp("HID-compliant game controller", product) || !strcmp("USB Human Interface Device", product)) {
		STICKS[StickCount].Type = TYPE_SMART_JOY_PAD;
	} else if (!strcmp("MP-8866 Dual USB Joypad", product)) {
		STICKS[StickCount].Type = TYPE_MP_8866;
	} else if (!strcmp("Dual USB Force Feedback Joypad (MP-8866)", product)) {
		STICKS[StickCount].Type = TYPE_MP_8866;
	} else if (!stricmp("Logitech WingMan Cordless Gamepad USB", product)) {
		STICKS[StickCount].Type = TYPE_WINGMAN_CORDLESS;
	} else if (!stricmp("WingMan Cordless Gamepad", product)) {
		STICKS[StickCount].Type = TYPE_WINGMAN_CORDLESS;
	} else if (!strcmp("4 axis 16 button joystick", product)) {
		STICKS[StickCount].Type = TYPE_SMART_JOY_PAD;
		Errorf("*****");
		Errorf("***** Do you have a 'smart joy pad' or a 'PS-PC USB XK-PC200x'?");
		Errorf("***** Add JOYSTICK_TYPE=2 to your environment for 'smart joy pad'");
		Errorf("***** Add JOYSTICK_TYPE=4 to your environment for 'XK-PC200x'");
		Errorf("*****");
	} else if (!strcmp("Interact Gaming Device", product)) {
		STICKS[StickCount].Type = TYPE_SMART_JOY_PAD;
	} else {
		STICKS[StickCount].Type = TYPE_UNKNOWN;
	}

	STICKS[StickCount++].m_Guid = instance->guidInstance;
	return DIENUM_CONTINUE;
}

// 0x00604D10
bool ioJoystick::IsWheel()
{
	if (!m_Device)
		return false;

	DIDEVICEINSTANCEW info;
	GetDeviceInfo(&info);
	return (info.dwDevType & 0xFF) == DI8DEVTYPE_DRIVING;
}

// 0x00604D50
BOOL CALLBACK ioJoystick::EnumObjectProc(const DIDEVICEOBJECTINSTANCEW *object, void *context)
{
	return DIENUM_CONTINUE;
}

// 0x00604D60
void ioJoystick::Begin()
{
	IDirectInputDevice8W *dev = NULL;
	CHECK(lpDI->CreateDevice(m_Guid,&dev,0));
	CHECK(dev->QueryInterface(IID_IDirectInputDevice8W,(LPVOID*)&m_Device));
	dev->Release();
	CHECK(m_Device->EnumObjects(EnumObjectProc,this,DIDFT_ALL));
	CHECK(m_Device->SetDataFormat(&c_dfDIJoystick2));
	m_Device->Acquire();

	DIDEVCAPS_DX3 dc;
	memset(&dc, 0, sizeof(dc));
	dc.dwSize = sizeof(dc);
	CHECK(m_Device->GetCapabilities((DIDEVCAPS*)&dc));
	AxisCount = dc.dwAxes;
	ButtonCount = dc.dwButtons;
	PovCount = dc.dwPOVs;
}

// 0x00604EB0
void ioJoystick::Poll()
{
	if (m_Device)
		m_Device->Poll();
}

// 0x00604ED0
void ioJoystick::Update()
{
	DIJOYSTATE2 state;

	if (m_Device && m_Device->GetDeviceState(sizeof(state), &state) == DI_OK) {
		Axes[0] = state.lX;
		Axes[1] = state.lY;
		Axes[2] = state.lZ;
		Axes[3] = state.lRx;
		Axes[4] = state.lRy;
		Axes[5] = state.lRz;
		Axes[6] = state.rglSlider[0];
		Axes[7] = state.rglSlider[1];
		Povs[0] = (short)state.rgdwPOV[0];
		Povs[1] = (short)state.rgdwPOV[1];
		Povs[2] = (short)state.rgdwPOV[2];
		Povs[3] = (short)state.rgdwPOV[3];

		unsigned int buttons = 0;
		unsigned int bit = 1;
		for (int i = 0; i < 30; i++, bit <<= 1) {
			if (state.rgbButtons[i] & 0x80)
				buttons |= bit;
		}
		LastButtons = Buttons;
		Buttons = buttons;

		memcpy(LastButtonStates, ButtonStates, sizeof(ButtonStates));
		memcpy(ButtonStates, state.rgbButtons, sizeof(ButtonStates));
	}
}

// 0x00605020
void ioJoystick::End()
{
	if (m_Device) {
		m_Device->Unacquire();
		m_Device->Release();
		m_Device = NULL;
	}
}

// 0x00605050
void ioJoystick::BeginAll()
{
	diInit();
	lpDI->EnumDevices(DI8DEVCLASS_GAMECTRL, EnumDeviceProc, NULL, DIEDFL_ATTACHEDONLY);
	for (int i = 0; i < StickCount; i++)
		STICKS[i].Begin();
}

// 0x006050A0
void ioJoystick::PollAll()
{
	for (int i = 0; i < StickCount; i++)
		STICKS[i].Poll();
}

// 0x006050D0
void ioJoystick::UpdateAll()
{
	for (int i = 0; i < StickCount; i++)
		STICKS[i].Update();
}

// 0x00605100
void ioJoystick::EndAll()
{
	while (StickCount)
		STICKS[--StickCount].End();
}
