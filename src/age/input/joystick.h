// Names: ioJoystick in the community list (from Midtown Madness 2); m_Guid and m_Device are in the exe's messages. The other members,
// GetDeviceInfo and IsWheel have our names.
#ifndef INPUT_JOYSTICK_H
#define INPUT_JOYSTICK_H

#include <windows.h>
#undef GetClassName	// it would rename the virtual functions of the classes that follow

struct IDirectInputDevice8W;
struct DIDEVICEINSTANCEW;
struct DIDEVICEOBJECTINSTANCEW;

class ioJoystick {
public:
	enum { MaxSticks = 4, MaxButtons = 32 };

	// The layout of the buttons and axes. The environment variable JOYSTICK_TYPE can force one.
	enum {
		TYPE_UNKNOWN,
		TYPE_DIRECTPAD_PRO,
		TYPE_SMART_JOY_PAD,
		TYPE_SIDEWINDER,
		TYPE_XK_PC200X,
		TYPE_MP_8866,
		TYPE_6,
		TYPE_PSX_USB_ADAPTOR,
		TYPE_WINGMAN_CORDLESS
	};

	static void BeginAll();
	static void PollAll();
	static void UpdateAll();
	static void EndAll();

	void GetDeviceInfo(DIDEVICEINSTANCEW *info);
	bool IsWheel();
	bool HasDevice() const { return m_Device != 0; }     // our name
	static ioJoystick &GetStick(int index) { return STICKS[index]; }                // our name

	// Our names. The axes go from -1 to 1.
	float GetAxis(int axis) const { return (Axes[axis] - 0x8000) * (1 / 32768.0f); }
	bool IsButtonPressed(int button) const { return ButtonStates[button] && !LastButtonStates[button]; }
	DWORD GetPovCount() const { return PovCount; }
	int GetPov(int pov) const { return Povs[pov]; }

private:
	friend class ioPad;
	friend class ioMapper;

	void Begin();
	void Poll();
	void Update();
	void End();

	static BOOL CALLBACK EnumDeviceProc(const DIDEVICEINSTANCEW *instance, void *context);
	static BOOL CALLBACK EnumObjectProc(const DIDEVICEOBJECTINSTANCEW *object, void *context);

	static int StickCount;
	static ioJoystick STICKS[MaxSticks];

	DWORD AxisCount;                            // +0x00
	DWORD ButtonCount;                          // +0x04
	DWORD PovCount;                             // +0x08
	int Axes[8];                                // +0x0C, x, y, z, their rotations and two sliders, 0 to 65535
	unsigned char ButtonStates[MaxButtons];     // +0x2C
	unsigned char LastButtonStates[MaxButtons]; // +0x4C
	unsigned int Buttons;                       // +0x6C, a bit for each
	unsigned int LastButtons;                   // +0x70
	short Povs[4];                              // +0x74, in hundredths of a degree, -1 in the middle
	int Type;                                   // +0x7C
	GUID m_Guid;                                // +0x80
	IDirectInputDevice8W *m_Device;             // +0x90
};

#endif
