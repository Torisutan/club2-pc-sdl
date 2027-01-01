// Names: Midtown Madness 2 linker map (timer.obj).
#include "data/timer.h"
#include "core/output.h"
#include "data/regress.h"
#include <windows.h>


float Timer::CpuSpeed;
float Timer::TicksToMilliseconds;
float Timer::TicksToSeconds;
float Timer::QuickTicksToMilliseconds;
float Timer::QuickTicksToMicroseconds;

// The compiler has no intrinsic for rdtsc, so the original must have used inline asm too: nothing else gives push edx, rdtsc, pop edx.
// 0x00611C60
unsigned int Timer::QuickTicks()
{
	if (datRegress::IsActive())
		return datRegress::GetTicks();
	__asm {
		push edx
		rdtsc
		pop edx
	}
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

// The first timer measures the speed of the processor.
// 0x00611C90
Timer::Timer()
{
	if (TicksToSeconds == 0.0f) {
		__try {
			LARGE_INTEGER frequency, start, end;
			QueryPerformanceFrequency(&frequency);
			QueryPerformanceCounter(&start);
			unsigned int ticks = QuickTicks();
			Sleep(100);
			QueryPerformanceCounter(&end);
			ticks = QuickTicks() - ticks;
			double seconds = (double)end.QuadPart - (double)start.QuadPart;
			seconds /= (double)frequency.QuadPart;
			if (datRegress::IsActive()) {
				seconds = 0.1;
				ticks = 100 * datRegress::TicksPerMillisecond;
			}
			TicksToMilliseconds = seconds * 1000.0 / ticks;
			QuickTicksToMilliseconds = TicksToMilliseconds;
			QuickTicksToMicroseconds = TicksToMilliseconds * 1000.0f;
			TicksToSeconds = TicksToMilliseconds * 0.001f;
			CpuSpeed = 0.001f / TicksToMilliseconds;
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			Quitf("rdtsc instruction not supported on your CPU.");
		}
	}
	StartTime = Ticks();
}
