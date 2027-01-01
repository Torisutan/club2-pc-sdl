// What the files of the input library share. File and names as in the Midtown Madness 2 linker map (winpriv.obj); CHECK is ours.
#ifndef INPUT_WINPRIV_H
#define INPUT_WINPRIV_H

#include "core/output.h"
#include "dinput8.h"

extern IDirectInput8W *lpDI;
extern HWND hwndMain;
extern IDirectInputDevice8W *g_keybDev;

void diInit();

// Takes the messages of the window.
LRESULT CALLBACK InputWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

// Something else that wants a message of the window. MM2 has the class; WindowProc has our name.
class winDispatchable {
public:
	enum { MaxDispatchables = 4 };

	virtual ~winDispatchable();
	virtual void WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) = 0;

	static winDispatchable *Dispatchables[MaxDispatchables];	// our name
	static UINT Messages[MaxDispatchables];				// our name
	static int Count;						// our name
};

// Ends the program with the text of the call if it fails.
#define CHECK(call) { \
	HRESULT result = call; \
	if (result != DI_OK) \
		Abortf("%s failed, code=%08x (%d)", #call, result, result & 0xFFFF); \
}

#endif
