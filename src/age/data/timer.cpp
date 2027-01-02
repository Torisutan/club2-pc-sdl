// Names: Midtown Madness 2 linker map (timer.obj).
#include "data/timer.h"
#include "data/regress.h"
#include <SDL3/SDL_timer.h>


float Timer::TicksToMilliseconds;
float Timer::TicksToSeconds;

// 0x00611C60
unsigned long long Timer::QuickTicks()
{
	if (datRegress::IsActive())
		return datRegress::GetTicks();
	return SDL_GetPerformanceCounter();
}

// 0x00611C70
unsigned long long Timer::Ticks()
{
	return QuickTicks();
}

// 0x00611C80
void Timer::Sleep(int milliseconds)
{
	if (datRegress::IsActive())
		datRegress::Sleep(milliseconds);
	else
		SDL_Delay(milliseconds);
}

// 0x00611C90
Timer::Timer()
{
	if (TicksToSeconds == 0.0f) {
		unsigned long long frequency;
		if (datRegress::IsActive()) {
			frequency = 1000 * datRegress::TicksPerMillisecond;
			Sleep(100);                                  // as long as retail measures the processor here
		} else {
			frequency = SDL_GetPerformanceFrequency();
		}
		TicksToMilliseconds = (float)(1000.0 / (double)frequency);
		TicksToSeconds = TicksToMilliseconds * 0.001f;
	}
	StartTime = Ticks();
}
