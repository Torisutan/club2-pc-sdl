#ifndef CORE_OUTPUT_H
#define CORE_OUTPUT_H

void Printf(const char *format, ...);
void Messagef(const char *format, ...);
void Displayf(const char *format, ...);
void Warningf(const char *format, ...);
void Errorf(const char *format, ...);
void Quitf(const char *format, ...);
void Abortf(const char *format, ...);

char *formatf(char *buffer, int size, const char *format, ...);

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
