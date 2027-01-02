// Names: ioJoystick in the community list (from Midtown Madness 2); m_Device is in the exe's messages. The other members and IsWheel
// have our names.
#ifndef INPUT_JOYSTICK_H
#define INPUT_JOYSTICK_H

struct SDL_Gamepad;
struct SDL_Joystick;

// A wheel, a joystick or a gamepad. SDL knows which buttons of a gamepad are where, so all of them get the order of those pads of the
// PlayStation 2 that the controls are made for: triangle, circle, cross, square, L2, R2, L1, R1, select, none, L3, R3, start. Their
// axes are 0 and 1 for the left stick, 2 and 5 for the right one, 6 and 7 for the triggers, which go from 0 to -1.
class ioJoystick {
public:
	enum { MaxSticks = 4, MaxButtons = 32 };

	static void BeginAll();
	static void UpdateAll();
	static void EndAll();

	bool IsWheel() const;
	bool IsGamepad() const { return Gamepad != 0; }      // our name
	const char *GetName() const;                         // our name
	bool HasDevice() const { return m_Device != 0; }     // our name
	static ioJoystick &GetStick(int index) { return STICKS[index]; }                // our name

	// Our names. The axes go from -1 to 1.
	float GetAxis(int axis) const { return (Axes[axis] - 0x8000) * (1 / 32768.0f); }
	bool IsButtonPressed(int button) const { return ButtonStates[button] && !LastButtonStates[button]; }
	int GetPovCount() const { return PovCount; }
	int GetPov(int pov) const { return Povs[pov]; }

private:
	friend class ioForceFeedback;
	friend class ioPad;
	friend class ioMapper;

	void Begin(unsigned int id);
	void Update();
	void End();

	static int StickCount;
	static ioJoystick STICKS[MaxSticks];

	int AxisCount;                              // +0x00
	int ButtonCount;                            // +0x04
	int PovCount;                               // +0x08
	int Axes[8];                                // +0x0C, 0 to 65535, in the middle those that the device does not have
	unsigned char ButtonStates[MaxButtons];     // +0x2C
	unsigned char LastButtonStates[MaxButtons]; // +0x4C
	unsigned int Buttons;                       // +0x6C, a bit for each
	unsigned int LastButtons;                   // +0x70
	short Povs[4];                              // +0x74, in hundredths of a degree, -1 in the middle
	SDL_Joystick *m_Device;                     // +0x90
	SDL_Gamepad *Gamepad;                       // the same device, if it is one
};

#endif
