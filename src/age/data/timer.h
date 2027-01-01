#ifndef DATA_TIMER_H
#define DATA_TIMER_H

// Names: Midtown Madness 2 linker map (timer.obj).
class Timer {
public:
	Timer();
	void Reset() { StartTime = Ticks(); }
	float Time() const { return (Ticks() - StartTime) * TicksToSeconds; }

	float GetMilliseconds() const { return (Ticks() - StartTime) * QuickTicksToMilliseconds; }

	static float ToMilliseconds(unsigned int ticks) { return ticks * QuickTicksToMilliseconds; }	// our name

	static unsigned int QuickTicks();
	static unsigned int Ticks();
	static void Sleep(int milliseconds);

	static float TicksToSeconds;

private:
	static float CpuSpeed;                               // in MHz
	static float TicksToMilliseconds;
	static float QuickTicksToMilliseconds;
	static float QuickTicksToMicroseconds;               // our name

	unsigned int StartTime;
};

#endif
