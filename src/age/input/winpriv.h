// What the files of the input library share. File and names as in the Midtown Madness 2 linker map (winpriv.obj); CHECK is ours.
#ifndef INPUT_WINPRIV_H
#define INPUT_WINPRIV_H

#include "core/output.h"
#include "dinput8.h"

extern IDirectInput8W *lpDI;
extern struct SDL_Window *gfxWindow;
extern HWND hwndMain;                                    // the same for DirectInput
extern IDirectInputDevice8W *g_keybDev;

void diInit();

// Ends the program with the text of the call if it fails.
#define CHECK(call) { \
	HRESULT result = call; \
	if (result != DI_OK) \
		Abortf("%s failed, code=%08x (%d)", #call, result, result & 0xFFFF); \
}

#endif
