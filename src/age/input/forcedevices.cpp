// Names: see forcedevices.h.
#include "forcedevices.h"
#include "dinput8.h"
#include "input/forcedevices.h"
#include "input/dinput8.h"


DWORD ioForceDevices::AxesFound[MaxChannels];
bool ioForceDevices::FoundWheel[MaxChannels];
bool ioForceDevices::FoundGamepad[MaxChannels];
DIJOYSTATE2 ioForceDevices::LastStates[MaxChannels];
IDirectInputDevice8A *ioForceDevices::FoundDevices[MaxChannels];
bool ioForceDevices::FoundJoystick[MaxChannels];
DWORD ioForceDevices::ForceAxes[MaxChannels];
IDirectInputDevice8A *ioForceDevices::Devices[MaxChannels];
DIJOYSTATE2 ioForceDevices::States[MaxChannels];
bool ioForceDevices::Unknown0085F878[MaxChannels];
IDirectInput8A *ioForceDevices::DirectInput;

// 0x006022F0
void ioForceDevices::Clear()
{
	for (int i = 0; i < MaxChannels; i++) {
		Devices[i] = NULL;
		FoundDevices[i] = NULL;
		Unknown0085F878[i] = false;
		ForceAxes[i] = 0;
		AxesFound[i] = 0;
		IsJoystick[i] = false;
		FoundJoystick[i] = false;
		IsWheel[i] = false;
		FoundWheel[i] = false;
		IsGamepad[i] = false;
		FoundGamepad[i] = false;
	}
	ZeroMemory(States, sizeof(States));
	ZeroMemory(LastStates, sizeof(LastStates));
	ZeroMemory(Unknown0000, sizeof(Unknown0000));
}

// 0x00602380
HRESULT ioForceDevices::CreateDirectInput()
{
	HRESULT result = DirectInput8Create(GetModuleHandle(NULL), DIRECTINPUT_VERSION, IID_IDirectInput8A, (void **)&DirectInput, NULL);
	if (FAILED(result))
		return result;
	return S_OK;
}

// 0x006023B0
BOOL ioForceDevices::EnumDevice(const DIDEVICEINSTANCEA *instance)
{
	DIPROPDWORD autoCenter;
	autoCenter.diph.dwSize = sizeof(DIPROPDWORD);
	autoCenter.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	autoCenter.diph.dwObj = 0;
	autoCenter.diph.dwHow = DIPH_DEVICE;
	autoCenter.dwData = DIPROPAUTOCENTER_OFF;

	for (int i = 0; i < MaxChannels; i++) {
		if (!FoundDevices[i]) {
			if (FAILED(DirectInput->CreateDevice(instance->guidInstance, &FoundDevices[i], NULL)))
				return DIENUM_CONTINUE;

			switch (GET_DIDEVICE_TYPE(instance->dwDevType)) {
			case DI8DEVTYPE_JOYSTICK:
				FoundJoystick[i] = true;
				break;
			case DI8DEVTYPE_GAMEPAD:
				FoundGamepad[i] = true;
				break;
			case DI8DEVTYPE_DRIVING:
				FoundWheel[i] = true;
				break;
			}

			if (FoundWheel[i])
				FoundDevices[i]->SetProperty(DIPROP_AUTOCENTER, &autoCenter.diph);
			break;
		}
	}
	return DIENUM_CONTINUE;
}


// 0x00602470
BOOL CALLBACK ioForceDevices::EnumDeviceProc(const DIDEVICEINSTANCEA *instance, void *context)
{
	ioForceDevices *devices = (ioForceDevices *)&context;
	if (devices)
		return devices->EnumDevice(instance);
	return DIENUM_STOP;
}

// 0x00602490
BOOL ioForceDevices::EnumForceAxis(const DIDEVICEOBJECTINSTANCEA *object, DWORD *count)
{
	if (object->dwFlags & DIDOI_FFACTUATOR)
		(*count)++;
	if (*count > 2)
		*count = 2;
	return DIENUM_CONTINUE;
}


// 0x006024C0
BOOL CALLBACK ioForceDevices::EnumForceAxisProc(const DIDEVICEOBJECTINSTANCEA *object, void *context)
{
	ioForceDevices *devices = (ioForceDevices *)&context;
	if (devices)
		return devices->EnumForceAxis(object, (DWORD *)context);
	return DIENUM_STOP;
}

// 0x006024E0
HRESULT ioForceDevices::SetWindow(HWND window)
{
	HRESULT result;

	for (int i = 0; i < MaxChannels; i++) {
		if (FoundDevices[i] && FoundWheel[i]) {
			if (FAILED(result = FoundDevices[i]->SetDataFormat(&c_dfDIJoystick2)))
				return result;
			if (FAILED(result = FoundDevices[i]->SetCooperativeLevel(window, DISCL_EXCLUSIVE | DISCL_FOREGROUND)))
				return result;
		}
	}
	return S_OK;
}

// 0x00602540
BOOL ioForceDevices::EnumAxis(const DIDEVICEOBJECTINSTANCEA *object, IDirectInputDevice8A *device)
{
	if (device) {
		if (object->dwType & DIDFT_AXIS) {
			DIPROPRANGE range;
			range.diph.dwSize = sizeof(DIPROPRANGE);
			range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
			range.diph.dwHow = DIPH_BYID;
			range.diph.dwObj = object->dwType;
			range.lMin = -10000;
			range.lMax = 10000;
			if (FAILED(device->SetProperty(DIPROP_RANGE, &range.diph)))
				return DIENUM_STOP;
		}
	}
	return DIENUM_CONTINUE;
}

// 0x006025B0
BOOL CALLBACK ioForceDevices::EnumAxisProc(const DIDEVICEOBJECTINSTANCEA *object, void *context)
{
	ioForceDevices *devices = (ioForceDevices *)context;
	if (devices)
		return devices->EnumAxis(object, (IDirectInputDevice8A *)context);
	return DIENUM_STOP;
}

// 0x006025D0
bool ioForceDevices::IsConnected(int channel)
{
	return channel >= 0 && channel < MaxChannels && Devices[channel] != NULL;
}

// 0x006025F0
void ioForceDevices::End()
{
	for (int i = 0; i < MaxChannels; i++) {
		if (Devices[i])
			Devices[i]->Unacquire();
		if (Devices[i]) {
			Devices[i]->Release();
			Devices[i] = NULL;
		}
	}
	if (DirectInput) {
		DirectInput->Release();
		DirectInput = NULL;
	}
}

// 0x00602640
ioForceDevices::~ioForceDevices()
{
	End();
}

// 0x00602650
HRESULT ioForceDevices::FindDevices()
{
	HRESULT result;

	if (FAILED(result = DirectInput->EnumDevices(DI8DEVCLASS_GAMECTRL, EnumDeviceProc, NULL, DIEDFL_ATTACHEDONLY)))
		return result;

	for (int i = 0; i < MaxChannels; i++) {
		IsJoystick[i] = FoundJoystick[i];
		IsWheel[i] = FoundWheel[i];
		IsGamepad[i] = FoundGamepad[i];
	}

	if (FoundDevices[0]) {
		Devices[0] = FoundDevices[0];
		if (FAILED(result = Devices[0]->EnumObjects(EnumForceAxisProc, &AxesFound[0], DIDFT_AXIS)))
			return result;
		ForceAxes[0] = AxesFound[0];

		if (FoundDevices[1]) {
			Devices[1] = FoundDevices[1];
			if (FAILED(result = Devices[1]->EnumObjects(EnumForceAxisProc, &AxesFound[1], DIDFT_AXIS)))
				return result;
			ForceAxes[1] = AxesFound[1];
		}
	}

	return S_OK;
}

// 0x00602720
HRESULT ioForceDevices::SetAxisRanges(int channel)
{
	HRESULT result;

	if (FoundDevices[channel] && FoundWheel[channel]) {
		if (FAILED(result = FoundDevices[channel]->EnumObjects(EnumAxisProc, FoundDevices[channel], DIDFT_ALL)))
			return result;
		Devices[channel] = FoundDevices[channel];
	}
	return S_OK;
}

// 0x00602760
HRESULT ioForceDevices::Begin()
{
	CreateDirectInput();
	return FindDevices();
}

// 0x00602770
ioForceDevices::ioForceDevices()
{
	Clear();
	Begin();
}
