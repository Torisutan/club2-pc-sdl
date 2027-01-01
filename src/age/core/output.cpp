// Names: Midtown Madness 2 linker map (output.obj) and age/core/output.h in mc2hook (MIT). The names of the static
// functions, of the levels and of the variables in front of them are ours, except for the ShowPopup switches.
#include "core/output.h"
#include "data/regress.h"
#include "data/stream.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>


enum { LEVEL_PRINT, LEVEL_MESSAGE, LEVEL_DISPLAY, LEVEL_WARNING, LEVEL_ERROR, LEVEL_FATAL };

const char ESCAPE = '\033';
enum { ColorLength = 5, HistoryLines = 20, HistoryWidth = 80 };

static void ConsolePrintString(const char *string);
static void DefaultPrinter(int level, const char *format, va_list args);

static bool ShowPopupQuits = true;
unsigned int sOutputMask = 0xE;
void (*PrintString)(const char *string) = ConsolePrintString;

// The colors are escape sequences, which ConsolePrintString understands.
static const char *Prefixes[] = { "", "", "", "\033[33mWarning: ", "\033[31mError: ", "\033[31mFatal Error: " };
static const char *Suffixes[] = { "", "\033[0m\n", "\033[0m\n", "\033[0m\n", "\033[0m\n", "\033[0m\n" };

void (*sDefaultPrinter)(int level, const char *format, va_list args) = DefaultPrinter;

static int HistoryFirst;
static int HistoryLast;
static char History[HistoryLines][HistoryWidth];
static bool FatalMessageSent;
void (*gFatalMessageHandler)(const char *message);
static bool ShowPopupErrors;
static Stream *LogFile;
static void (*BeforeMsgBoxFunction)();
static void (*AfterMsgBoxFunction)();
bool datOutput::OutputSent;
void (*ageExternalDebugHandler)();

// Remembers the last lines.
// 0x006182A0
static void AddToHistory(const char *string)
{
	HistoryLast = (HistoryLast + 1) % HistoryLines;
	if (HistoryLast == HistoryFirst)
		HistoryFirst = (HistoryFirst + 1) % HistoryLines;
	strncpy(History[HistoryLast], string, HistoryWidth - 1);
}

// 0x006182F0
static void ConsolePrintString(const char *string)
{
	enum { TEXT_PLAIN, TEXT_ESCAPE, TEXT_CODE };

	AddToHistory(string);
	int code = 0;
	int state = TEXT_PLAIN;
	while (*string) {
		int c = *string++;
		if (c == ESCAPE) {
			state = TEXT_ESCAPE;
		} else if (state == TEXT_ESCAPE) {
			if (c == '[') {
				state = TEXT_CODE;
				code = 0;
			} else {
				state = TEXT_PLAIN;
			}
		} else if (state == TEXT_CODE) {
			if (c == 'm') {
				fflush(stdout);
				int color = -1;
				switch (code) {
				case 0: color = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE; break;
				case 31: color = FOREGROUND_RED | FOREGROUND_INTENSITY; break;
				case 32: color = FOREGROUND_GREEN | FOREGROUND_INTENSITY; break;
				case 33: color = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY; break;
				case 34: color = FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
				case 35: color = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
				case 36: color = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
				case 37: color = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
				case 38: color = FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
				}
				if (color != -1)
					SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
				state = TEXT_PLAIN;
			} else {
				code = code * 10 + c - '0';
			}
		} else {
			fputc(c, stdout);
		}
	}
}

// 0x006184A0
void datOutput::CallBeforeMsgBoxFunction()
{
	if (BeforeMsgBoxFunction)
		BeforeMsgBoxFunction();
}

// 0x006184B0
void datOutput::CallAfterMsgBoxFunction()
{
	if (AfterMsgBoxFunction)
		AfterMsgBoxFunction();
}

// 0x006184C0
void datOutput::SetOutputMask(unsigned int mask)
{
	sOutputMask = mask;
}

// The state of the floating point unit is saved around the output with fnstcw and fldcw. The compiler has no intrinsics for
// them and never writes them by itself, so the original must have had inline asm here.
// 0x006184D0
static void DefaultPrinter(int level, const char *format, va_list args)
{
	char message[4096];
	char line[4096];
	unsigned short controlWord;

	vsprintf(message, format, args);
	__asm fnstcw controlWord
	if (((ShowPopupErrors && level == LEVEL_ERROR) || (ShowPopupQuits && level == LEVEL_FATAL)) && !datRegress::IsActive()) {
		datOutput::CallBeforeMsgBoxFunction();
		MessageBox(0, message, Prefixes[level] + ColorLength, MB_ICONHAND);
		if (level == LEVEL_ERROR)
			datOutput::CallAfterMsgBoxFunction();
	}
	sprintf(line, "%s%s%s", *Prefixes[level] == ESCAPE ? Prefixes[level] + ColorLength : Prefixes[level], message, level ? "\n" : "");
	OutputDebugString(line);
	sprintf(line, "%s%s%s", Prefixes[level], message, Suffixes[level]);
	PrintString(line);
	__asm fldcw controlWord
	if (LogFile) {
		fprintf(LogFile, "%s%s%s", Prefixes[level], message, Suffixes[level]);
		LogFile->Flush();
	}
	if (level == LEVEL_FATAL && gFatalMessageHandler) {
		FatalMessageSent = true;
		gFatalMessageHandler(message);
	}
	datOutput::OutputSent = true;
}

// 0x00618640
void Printf(const char *format, ...)
{
	if (sOutputMask & 2) {
		va_list args;
		va_start(args, format);
		sDefaultPrinter(LEVEL_PRINT, format, args);
	}
}

// 0x00618660
void Messagef(const char *format, ...)
{
	if (sOutputMask & 2) {
		va_list args;
		va_start(args, format);
		sDefaultPrinter(LEVEL_MESSAGE, format, args);
	}
}

// 0x00618680
void Displayf(const char *format, ...)
{
	if (sOutputMask & 2) {
		va_list args;
		va_start(args, format);
		sDefaultPrinter(LEVEL_DISPLAY, format, args);
	}
}

// 0x006186A0
void Warningf(const char *format, ...)
{
	if (sOutputMask & 4) {
		va_list args;
		va_start(args, format);
		sDefaultPrinter(LEVEL_WARNING, format, args);
	}
}

// 0x006186C0
void Errorf(const char *format, ...)
{
	if (sOutputMask & 8) {
		va_list args;
		va_start(args, format);
		sDefaultPrinter(LEVEL_ERROR, format, args);
	}
}

// 0x006186E0
void Quitf(const char *format, ...)
{
	if (!format)
		exit(0);
	static bool Quitting;
	if (!Quitting) {
		va_list args;
		va_start(args, format);
		Quitting = true;
		sDefaultPrinter(LEVEL_FATAL, format, args);
		if (ageExternalDebugHandler)
			ageExternalDebugHandler();
		DebugBreak();
		exit(1);
	}
}

// Like Quitf, but it ends in a crash, so that the exception handler lists the calls.
// 0x00618730
void Abortf(const char *format, ...)
{
	if (!format)
		exit(0);
	static bool Aborting;
	if (!Aborting) {
		va_list args;
		va_start(args, format);
		Aborting = true;
		sDefaultPrinter(LEVEL_FATAL, format, args);
		if (ageExternalDebugHandler)
			ageExternalDebugHandler();
		DebugBreak();
		*(volatile int *)0 = 0;    // without volatile, clang leaves it out
	}
}
