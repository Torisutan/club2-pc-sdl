// Names: ioInput in mc2hook, mc2hook/age/input/input.h (MIT), and the Midtown Madness 2 linker map. UpdateCallbacks has our name.
#ifndef INPUT_INPUT_H
#define INPUT_INPUT_H

// All devices together.
class ioInput {
public:
	enum { MaxCallbacks = 4 };

	static void Begin(bool useWindow);
	static void End();
	static void Poll();
	static void Update();

	static bool bUseJoystick;
	static bool bUseKeyboard;
	static void (*UpdateCallbacks[MaxCallbacks])();
};

#endif
