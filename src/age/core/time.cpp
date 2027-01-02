// The file name is ours.
#include "core/time.h"
#include "data/regress.h"
#include <SDL3/SDL_timer.h>


// 0x00618780
unsigned int coreGetTime()
{
	if (datRegress::IsActive())
		return datRegress::GetMilliseconds();
	// Not SDL_GetTicks, which starts with the program: the keys of network games are made from this.
	return (unsigned int)(unsigned long long)(SDL_GetPerformanceCounter() * 1000.0 / SDL_GetPerformanceFrequency());
}
