// The wheels and joysticks that forces are played on. It has its own list of devices, apart from ioJoystick. All names are ours.
#ifndef INPUT_FORCEDEVICES_H
#define INPUT_FORCEDEVICES_H

struct IDirectInput8A;
struct IDirectInputDevice8A;
struct DIDEVICEINSTANCEA;
struct DIDEVICEOBJECTINSTANCEA;
struct DIJOYSTATE2;
struct HWND__;

class ioForceDevices {
public:
	enum { MaxChannels = 2 };

	ioForceDevices();
	~ioForceDevices();

	static bool IsConnected(int channel);

	long SetWindow(HWND__ *window);
	long SetAxisRanges(int channel);

	// The callbacks of DirectInput. The first two (docs/wip/forcedevices.cpp) take the address of their context for the object, which works
	// because the methods do not use it.
	static int __stdcall EnumDeviceProc(const DIDEVICEINSTANCEA *instance, void *context);
	static int __stdcall EnumForceAxisProc(const DIDEVICEOBJECTINSTANCEA *object, void *context);
	static int __stdcall EnumAxisProc(const DIDEVICEOBJECTINSTANCEA *object, void *context);
	int EnumDevice(const DIDEVICEINSTANCEA *instance);
	int EnumForceAxis(const DIDEVICEOBJECTINSTANCEA *object, unsigned long *count);
	int EnumAxis(const DIDEVICEOBJECTINSTANCEA *object, IDirectInputDevice8A *device);

	static unsigned long ForceAxes[MaxChannels];            // how many axes of a device can play forces, 2 at most
	static IDirectInputDevice8A *Devices[MaxChannels];

private:
	void Clear();
	long CreateDirectInput();
	long Begin();
	long FindDevices();
	void End();

	static unsigned long AxesFound[MaxChannels];
	static bool FoundWheel[MaxChannels];
	static bool FoundGamepad[MaxChannels];
	static DIJOYSTATE2 LastStates[MaxChannels];
	static IDirectInputDevice8A *FoundDevices[MaxChannels];
	static bool FoundJoystick[MaxChannels];
	static DIJOYSTATE2 States[MaxChannels];
	static bool Unknown0085F878[MaxChannels];
	static IDirectInput8A *DirectInput;

	char Unknown0000[0x2000];       // +0x0000, only cleared
	bool IsJoystick[MaxChannels];   // +0x2000
	bool IsWheel[MaxChannels];      // +0x2002
	bool IsGamepad[MaxChannels];    // +0x2004
};

#endif
