#ifndef DATA_TIMER_H
#define DATA_TIMER_H

// Names: Midtown Madness 2 linker map (timer.obj).
class Timer {
public:
	Timer();
	void Reset() { StartTime = Ticks(); }
	float Time() const { return (Ticks() - StartTime) * TicksToSeconds; }

	float GetMilliseconds() const { return (Ticks() - StartTime) * TicksToMilliseconds; }

	static float ToMilliseconds(unsigned long long ticks) { return ticks * TicksToMilliseconds; }	// our name

	static unsigned long long QuickTicks();
	static unsigned long long Ticks();
	static void Sleep(int milliseconds);

	static float TicksToSeconds;

private:
	static float TicksToMilliseconds;

	unsigned long long StartTime;
};

#endif
