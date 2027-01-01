#ifndef DATA_TIMER_H
#define DATA_TIMER_H

// Names: Midtown Madness 2 linker map (timer.obj).
class Timer {
public:
	Timer();
	void Reset() { StartTime = Ticks(); }
	float Time() const { return (Ticks() - StartTime) * TicksToSeconds; }

	float GetMilliseconds() const { return (Ticks() - StartTime) * TicksToMilliseconds; }

	static float ToMilliseconds(unsigned int ticks) { return ticks * TicksToMilliseconds; }	// our name

	static unsigned int QuickTicks();
	static unsigned int Ticks();
	static void Sleep(int milliseconds);

	static float TicksToSeconds;

private:
	static float TicksToMilliseconds;

	unsigned int StartTime;
};

#endif
