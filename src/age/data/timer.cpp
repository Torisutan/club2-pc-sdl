// Names: Midtown Madness 2 linker map (timer.obj).
#include "data/timer.h"
#include "data/regress.h"
#include <windows.h>


float Timer::TicksToMilliseconds;
float Timer::TicksToSeconds;

// 0x00611C60
unsigned int Timer::QuickTicks()
{
	if (datRegress::IsActive())
		return datRegress::GetTicks();
	LARGE_INTEGER ticks;
	QueryPerformanceCounter(&ticks);
	return ticks.LowPart;
}

// 0x00611C70
unsigned int Timer::Ticks()
{
	return QuickTicks();
}

// 0x00611C80
void Timer::Sleep(int milliseconds)
{
	if (datRegress::IsActive())
		datRegress::Sleep(milliseconds);
	else
		::Sleep(milliseconds);
}

// 0x00611C90
Timer::Timer()
{
	if (TicksToSeconds == 0.0f) {
		LARGE_INTEGER frequency;
		if (datRegress::IsActive()) {
			frequency.QuadPart = 1000 * datRegress::TicksPerMillisecond;
			Sleep(100);                                  // as long as retail measures the processor here
		} else {
			QueryPerformanceFrequency(&frequency);
		}
		TicksToMilliseconds = 1000.0 / (double)frequency.QuadPart;
		TicksToSeconds = TicksToMilliseconds * 0.001f;
	}
	StartTime = Ticks();
}
