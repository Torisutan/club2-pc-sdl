#ifndef CORE_OUTPUT_H
#define CORE_OUTPUT_H

#include <math.h>

[[gnu::format(printf, 1, 2)]] void Printf(const char *format, ...);
[[gnu::format(printf, 1, 2)]] void Messagef(const char *format, ...);
[[gnu::format(printf, 1, 2)]] void Displayf(const char *format, ...);
[[gnu::format(printf, 1, 2)]] void Warningf(const char *format, ...);
[[gnu::format(printf, 1, 2)]] void Errorf(const char *format, ...);
[[gnu::format(printf, 1, 2)]] void Quitf(const char *format, ...);
[[gnu::format(printf, 1, 2)]] void Abortf(const char *format, ...);

[[gnu::format(printf, 3, 4)]] char *formatf(char *buffer, int size, const char *format, ...);

// For a number that is printed: what lies exactly between two decimals goes away from zero, as in the C library of the original. Others
// take the even one. The smallest step of a double is enough, and no other float is so near to the middle. Our name.
inline double HalfAwayFromZero(float value) { return nextafter((double)value, value < 0 ? -HUGE_VAL : HUGE_VAL); }

// Where a finished line goes. coreRemoteInstall sends it to another computer.
extern void (*PrintString)(const char *string);

// Called with the message of Quitf and Abortf.
extern void (*gFatalMessageHandler)(const char *message);
extern void (*ageExternalDebugHandler)();

class datOutput {
public:
	static void CallBeforeMsgBoxFunction();
	static void CallAfterMsgBoxFunction();
	static void SetOutputMask(unsigned int mask);

	static bool OutputSent;
};

#endif
