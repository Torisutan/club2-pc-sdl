#ifndef CORE_OUTPUT_H
#define CORE_OUTPUT_H

#include <math.h>

void Printf(const char *format, ...);
void Messagef(const char *format, ...);
void Displayf(const char *format, ...);
void Warningf(const char *format, ...);
void Errorf(const char *format, ...);
void Quitf(const char *format, ...);
void Abortf(const char *format, ...);

char *formatf(char *buffer, int size, const char *format, ...);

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
