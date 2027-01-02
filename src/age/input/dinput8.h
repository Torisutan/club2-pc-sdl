// The part of DirectInput 8 that the input library uses, with the names of Microsoft's dinput.h. That header is in the DirectX 8 SDK,
// not in the Platform SDK of Visual C++ 7.0.
#ifndef INPUT_DINPUT8_H
#define INPUT_DINPUT8_H

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0500	// for the messages of the mouse wheel and the fourth and fifth button
#endif
#include <windows.h>
#undef GetClassName	// it would rename the virtual functions of the classes that follow

#define DIRECTINPUT_VERSION 0x0800
#define DI_OK S_OK

extern "C" {
extern const GUID IID_IDirectInput8A;
extern const GUID IID_IDirectInput8W;
extern const GUID IID_IDirectInputDevice8W;
extern const GUID GUID_SysMouse;
extern const GUID GUID_SysKeyboard;
extern const GUID GUID_ConstantForce;
extern const GUID GUID_Square;
extern const GUID GUID_Sine;
extern const GUID GUID_Triangle;
extern const GUID GUID_SawtoothUp;
extern const GUID GUID_SawtoothDown;
extern const GUID GUID_Spring;
extern const GUID GUID_Damper;
}

// Effects
#define DIEFF_OBJECTOFFSETS 0x00000002
#define DIEFF_CARTESIAN 0x00000010
#define DIEP_DIRECTION 0x00000040
#define DIEP_TYPESPECIFICPARAMS 0x00000100
#define DIEB_NOTRIGGER 0xFFFFFFFF
#define DI_FFNOMINALMAX 10000
#define DI_SECONDS 1000000

struct DICONSTANTFORCE {
	LONG lMagnitude;
};

struct DIPERIODIC {
	DWORD dwMagnitude;
	LONG lOffset;
	DWORD dwPhase;
	DWORD dwPeriod;
};

struct DICONDITION {
	LONG lOffset;
	LONG lPositiveCoefficient;
	LONG lNegativeCoefficient;
	DWORD dwPositiveSaturation;
	DWORD dwNegativeSaturation;
	LONG lDeadBand;
};

struct DIENVELOPE {
	DWORD dwSize;
	DWORD dwAttackLevel;
	DWORD dwAttackTime;
	DWORD dwFadeLevel;
	DWORD dwFadeTime;
};

struct DIEFFECT {
	DWORD dwSize;
	DWORD dwFlags;
	DWORD dwDuration;
	DWORD dwSamplePeriod;
	DWORD dwGain;
	DWORD dwTriggerButton;
	DWORD dwTriggerRepeatInterval;
	DWORD cAxes;
	LPDWORD rgdwAxes;
	LPLONG rglDirection;
	DIENVELOPE *lpEnvelope;
	DWORD cbTypeSpecificParams;
	LPVOID lpvTypeSpecificParams;
	DWORD dwStartDelay;
};

struct DIEFFESCAPE;

struct IDirectInputEffect : public IUnknown {
	STDMETHOD(Initialize)(HINSTANCE, DWORD, REFGUID) = 0;
	STDMETHOD(GetEffectGuid)(GUID *) = 0;
	STDMETHOD(GetParameters)(DIEFFECT *, DWORD) = 0;
	STDMETHOD(SetParameters)(const DIEFFECT *, DWORD) = 0;
	STDMETHOD(Start)(DWORD, DWORD) = 0;
	STDMETHOD(Stop)() = 0;
	STDMETHOD(GetEffectStatus)(LPDWORD) = 0;
	STDMETHOD(Download)() = 0;
	STDMETHOD(Unload)() = 0;
	STDMETHOD(Escape)(DIEFFESCAPE *) = 0;
};

// Devices
#define DI8DEVCLASS_GAMECTRL 4
#define DI8DEVTYPE_JOYSTICK 0x14
#define DI8DEVTYPE_GAMEPAD 0x15
#define DI8DEVTYPE_DRIVING 0x16
#define GET_DIDEVICE_TYPE(dwDevType) LOBYTE(dwDevType)

#define DIEDFL_ATTACHEDONLY 0x00000001
#define DIENUM_STOP 0
#define DIENUM_CONTINUE 1

#define DISCL_EXCLUSIVE 0x00000001
#define DISCL_NONEXCLUSIVE 0x00000002
#define DISCL_FOREGROUND 0x00000004

#define DIDC_ATTACHED 0x00000001

#define DIDFT_ALL 0x00000000
#define DIDFT_AXIS 0x00000003
#define DIDOI_FFACTUATOR 0x00000001

#define DIPH_DEVICE 0
#define DIPH_BYID 2
#define MAKEDIPROP(prop) (*(const GUID *)(prop))
#define DIPROP_BUFFERSIZE MAKEDIPROP(1)
#define DIPROP_RANGE MAKEDIPROP(4)
#define DIPROP_AUTOCENTER MAKEDIPROP(9)
#define DIPROPAUTOCENTER_OFF 0

struct DIOBJECTDATAFORMAT;

struct DIDATAFORMAT {
	DWORD dwSize;
	DWORD dwObjSize;
	DWORD dwFlags;
	DWORD dwDataSize;
	DWORD dwNumObjs;
	DIOBJECTDATAFORMAT *rgodf;
};

extern "C" {
extern const DIDATAFORMAT c_dfDIKeyboard;
extern const DIDATAFORMAT c_dfDIMouse2;
extern const DIDATAFORMAT c_dfDIJoystick2;
}

struct DIDEVCAPS_DX3 {
	DWORD dwSize;
	DWORD dwFlags;
	DWORD dwDevType;
	DWORD dwAxes;
	DWORD dwButtons;
	DWORD dwPOVs;
};

struct DIDEVCAPS {
	DWORD dwSize;
	DWORD dwFlags;
	DWORD dwDevType;
	DWORD dwAxes;
	DWORD dwButtons;
	DWORD dwPOVs;
	DWORD dwFFSamplePeriod;
	DWORD dwFFMinTimeResolution;
	DWORD dwFirmwareRevision;
	DWORD dwHardwareRevision;
	DWORD dwFFDriverVersion;
};

struct DIPROPHEADER {
	DWORD dwSize;
	DWORD dwHeaderSize;
	DWORD dwObj;
	DWORD dwHow;
};

struct DIPROPDWORD {
	DIPROPHEADER diph;
	DWORD dwData;
};

struct DIPROPRANGE {
	DIPROPHEADER diph;
	LONG lMin;
	LONG lMax;
};

struct DIDEVICEINSTANCEA {
	DWORD dwSize;
	GUID guidInstance;
	GUID guidProduct;
	DWORD dwDevType;
	CHAR tszInstanceName[MAX_PATH];
	CHAR tszProductName[MAX_PATH];
	GUID guidFFDriver;
	WORD wUsagePage;
	WORD wUsage;
};

struct DIDEVICEINSTANCEW {
	DWORD dwSize;
	GUID guidInstance;
	GUID guidProduct;
	DWORD dwDevType;
	WCHAR tszInstanceName[MAX_PATH];
	WCHAR tszProductName[MAX_PATH];
	GUID guidFFDriver;
	WORD wUsagePage;
	WORD wUsage;
};

struct DIDEVICEOBJECTINSTANCEA {
	DWORD dwSize;
	GUID guidType;
	DWORD dwOfs;
	DWORD dwType;
	DWORD dwFlags;
	CHAR tszName[MAX_PATH];
	DWORD dwFFMaxForce;
	DWORD dwFFForceResolution;
	WORD wCollectionNumber;
	WORD wDesignatorIndex;
	WORD wUsagePage;
	WORD wUsage;
	DWORD dwDimension;
	WORD wExponent;
	WORD wReportId;
};

struct DIDEVICEOBJECTINSTANCEW;
struct DIEFFECTINFOA;
struct DIEFFECTINFOW;

struct DIDEVICEOBJECTDATA {
	DWORD dwOfs;
	DWORD dwData;
	DWORD dwTimeStamp;
	DWORD dwSequence;
	UINT uAppData;
};

struct DIMOUSESTATE2 {
	LONG lX;
	LONG lY;
	LONG lZ;
	BYTE rgbButtons[8];
};

struct DIJOYSTATE2 {
	LONG lX;
	LONG lY;
	LONG lZ;
	LONG lRx;
	LONG lRy;
	LONG lRz;
	LONG rglSlider[2];
	DWORD rgdwPOV[4];
	BYTE rgbButtons[128];
	LONG lVX;
	LONG lVY;
	LONG lVZ;
	LONG lVRx;
	LONG lVRy;
	LONG lVRz;
	LONG rglVSlider[2];
	LONG lAX;
	LONG lAY;
	LONG lAZ;
	LONG lARx;
	LONG lARy;
	LONG lARz;
	LONG rglASlider[2];
	LONG lFX;
	LONG lFY;
	LONG lFZ;
	LONG lFRx;
	LONG lFRy;
	LONG lFRz;
	LONG rglFSlider[2];
};

#define DIJOFS_X FIELD_OFFSET(DIJOYSTATE2, lX)
#define DIJOFS_Y FIELD_OFFSET(DIJOYSTATE2, lY)

typedef BOOL (CALLBACK *LPDIENUMDEVICEOBJECTSCALLBACKA)(const DIDEVICEOBJECTINSTANCEA *, LPVOID);
typedef BOOL (CALLBACK *LPDIENUMDEVICEOBJECTSCALLBACKW)(const DIDEVICEOBJECTINSTANCEW *, LPVOID);
typedef BOOL (CALLBACK *LPDIENUMDEVICESCALLBACKA)(const DIDEVICEINSTANCEA *, LPVOID);
typedef BOOL (CALLBACK *LPDIENUMDEVICESCALLBACKW)(const DIDEVICEINSTANCEW *, LPVOID);
typedef BOOL (CALLBACK *LPDIENUMEFFECTSCALLBACKA)(const DIEFFECTINFOA *, LPVOID);
typedef BOOL (CALLBACK *LPDIENUMEFFECTSCALLBACKW)(const DIEFFECTINFOW *, LPVOID);
typedef BOOL (CALLBACK *LPDIENUMCREATEDEFFECTOBJECTSCALLBACK)(IDirectInputEffect *, LPVOID);

// The interfaces end here at the last method that the game calls.
struct IDirectInputDevice8A : public IUnknown {
	STDMETHOD(GetCapabilities)(DIDEVCAPS *) = 0;
	STDMETHOD(EnumObjects)(LPDIENUMDEVICEOBJECTSCALLBACKA, LPVOID, DWORD) = 0;
	STDMETHOD(GetProperty)(REFGUID, DIPROPHEADER *) = 0;
	STDMETHOD(SetProperty)(REFGUID, const DIPROPHEADER *) = 0;
	STDMETHOD(Acquire)() = 0;
	STDMETHOD(Unacquire)() = 0;
	STDMETHOD(GetDeviceState)(DWORD, LPVOID) = 0;
	STDMETHOD(GetDeviceData)(DWORD, DIDEVICEOBJECTDATA *, LPDWORD, DWORD) = 0;
	STDMETHOD(SetDataFormat)(const DIDATAFORMAT *) = 0;
	STDMETHOD(SetEventNotification)(HANDLE) = 0;
	STDMETHOD(SetCooperativeLevel)(HWND, DWORD) = 0;
	STDMETHOD(GetObjectInfo)(DIDEVICEOBJECTINSTANCEA *, DWORD, DWORD) = 0;
	STDMETHOD(GetDeviceInfo)(DIDEVICEINSTANCEA *) = 0;
	STDMETHOD(RunControlPanel)(HWND, DWORD) = 0;
	STDMETHOD(Initialize)(HINSTANCE, DWORD, REFGUID) = 0;
	STDMETHOD(CreateEffect)(REFGUID, const DIEFFECT *, IDirectInputEffect **, IUnknown *) = 0;
};

struct IDirectInputDevice8W : public IUnknown {
	STDMETHOD(GetCapabilities)(DIDEVCAPS *) = 0;
	STDMETHOD(EnumObjects)(LPDIENUMDEVICEOBJECTSCALLBACKW, LPVOID, DWORD) = 0;
	STDMETHOD(GetProperty)(REFGUID, DIPROPHEADER *) = 0;
	STDMETHOD(SetProperty)(REFGUID, const DIPROPHEADER *) = 0;
	STDMETHOD(Acquire)() = 0;
	STDMETHOD(Unacquire)() = 0;
	STDMETHOD(GetDeviceState)(DWORD, LPVOID) = 0;
	STDMETHOD(GetDeviceData)(DWORD, DIDEVICEOBJECTDATA *, LPDWORD, DWORD) = 0;
	STDMETHOD(SetDataFormat)(const DIDATAFORMAT *) = 0;
	STDMETHOD(SetEventNotification)(HANDLE) = 0;
	STDMETHOD(SetCooperativeLevel)(HWND, DWORD) = 0;
	STDMETHOD(GetObjectInfo)(DIDEVICEOBJECTINSTANCEW *, DWORD, DWORD) = 0;
	STDMETHOD(GetDeviceInfo)(DIDEVICEINSTANCEW *) = 0;
	STDMETHOD(RunControlPanel)(HWND, DWORD) = 0;
	STDMETHOD(Initialize)(HINSTANCE, DWORD, REFGUID) = 0;
	STDMETHOD(CreateEffect)(REFGUID, const DIEFFECT *, IDirectInputEffect **, IUnknown *) = 0;
	STDMETHOD(EnumEffects)(LPDIENUMEFFECTSCALLBACKW, LPVOID, DWORD) = 0;
	STDMETHOD(GetEffectInfo)(DIEFFECTINFOW *, REFGUID) = 0;
	STDMETHOD(GetForceFeedbackState)(LPDWORD) = 0;
	STDMETHOD(SendForceFeedbackCommand)(DWORD) = 0;
	STDMETHOD(EnumCreatedEffectObjects)(LPDIENUMCREATEDEFFECTOBJECTSCALLBACK, LPVOID, DWORD) = 0;
	STDMETHOD(Escape)(DIEFFESCAPE *) = 0;
	STDMETHOD(Poll)() = 0;
};

struct IDirectInput8A : public IUnknown {
	STDMETHOD(CreateDevice)(REFGUID, IDirectInputDevice8A **, IUnknown *) = 0;
	STDMETHOD(EnumDevices)(DWORD, LPDIENUMDEVICESCALLBACKA, LPVOID, DWORD) = 0;
};

struct IDirectInput8W : public IUnknown {
	STDMETHOD(CreateDevice)(REFGUID, IDirectInputDevice8W **, IUnknown *) = 0;
	STDMETHOD(EnumDevices)(DWORD, LPDIENUMDEVICESCALLBACKW, LPVOID, DWORD) = 0;
};

extern "C" HRESULT WINAPI DirectInput8Create(HINSTANCE hinst, DWORD dwVersion, REFIID riidltf, LPVOID *ppvOut, IUnknown *punkOuter);

// Keys, with the scan codes of the keyboard

#endif
