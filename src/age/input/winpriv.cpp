// Names: the Midtown Madness 2 linker map (winpriv.obj).
#include "winpriv.h"


IDirectInput8W *lpDI;

// 0x00605FE0
void diInit()
{
	if (!lpDI)
		CHECK(DirectInput8Create(GetModuleHandle(0),DIRECTINPUT_VERSION,IID_IDirectInput8W,(void**)&lpDI,NULL));
}
