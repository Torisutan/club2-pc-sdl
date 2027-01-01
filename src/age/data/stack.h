// Names: Midtown Madness 2 linker map (stack.obj) and age/data/stack.h in mc2hook (MIT). InitMap and the members of
// StackFrame are ours.
#ifndef DATA_STACK_H
#define DATA_STACK_H

#include <stdio.h>

struct _EXCEPTION_POINTERS;

struct MapSymbol {
	const char *Name;
	int Address;
};

// What push ebp, mov ebp, esp leaves at ebp.
struct StackFrame {
	StackFrame *Previous;
	int ReturnAddress;
};

// Shows which functions were running when the program stopped. The names come from the linker map next to the exe.
class datStack {
public:
	static void LookupAddress(char *buffer, int address);
	static void DoTraceback(int length, StackFrame *frame, FILE *file, const char *separator);
	static void Traceback(int length, FILE *file);
	static int ExceptionFilter(_EXCEPTION_POINTERS *exception);

private:
	static void InitMap();

	static MapSymbol *MapSymbols;
	static int MapSymbolCount;
	static char MapTimestamp[128];
	static bool MapInitialized;
};

#endif
