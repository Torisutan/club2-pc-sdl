// Only for Windows: what other systems say of a crash is enough.
#ifdef _WIN32
#include "data/stack.h"
#include "core/output.h"
#include <string.h>
#include <windows.h>


MapSymbol *datStack::MapSymbols;
int datStack::MapSymbolCount;
char datStack::MapTimestamp[128];
bool datStack::MapInitialized;

// Reads the map twice: first to count the symbols and the length of their names, then to store them.
// 0x00617470
void datStack::InitMap()
{
	if (MapInitialized)
		return;
	MapInitialized = true;

	char path[128];
	GetModuleFileName(0, path, sizeof(path));
	char *extension = strrchr(path, '.');
	if (!extension)
		extension = path + strlen(path);
	strcpy(extension, ".MAP");

	char *names = 0;
	strcpy(MapTimestamp, "NO TIMESTAMP");
	for (int pass = 1; pass <= 2; pass++) {
		FILE *file = fopen(path, "r");
		if (!file) {
			char message[512];
			sprintf(message, "Couldn't open '%s'", path);
			OutputDebugString(message);
			return;
		}
		BOOL inPublics = FALSE;
		int namesSize = 0;
		MapSymbolCount = 0;
		char buffer[256];
		char name[256];
		char line[512];
		fgets(buffer, sizeof(buffer), file);
		char *end;
		while ((end = strchr(buffer, '\n')) != 0) {
			int length = end - buffer;
			memcpy(line, buffer, length);
			line[length] = 0;
			if (strstr(line, "Timestamp is"))
				strcpy(MapTimestamp, line);
			if (strstr(line, "Publics by Value"))
				inPublics = TRUE;
			if (inPublics) {
				unsigned int address;
				if (!strncmp(line, " 0001:", 6) && sscanf(line, "%*s %s %x", name, &address) == 2) {
					int symbol = MapSymbolCount;
					if (pass == 2) {
						strcpy(names + namesSize, name);
						MapSymbol *symbols = MapSymbols;
						symbols[symbol].Name = names + namesSize;
						symbols[symbol].Address = address;
					}
					namesSize += strlen(name) + 1;
					MapSymbolCount = symbol + 1;
				} else if (!strncmp(line, " 0002:", 6)) {
					break;
				}
			}
			fgets(buffer, sizeof(buffer), file);
		}
		if (pass == 1) {
			MapSymbols = (MapSymbol *)GlobalAlloc(GPTR, MapSymbolCount * sizeof(MapSymbol));
			names = (char *)GlobalAlloc(GPTR, namesSize);
		}
		fclose(file);
	}
}

// 0x00617790
void datStack::LookupAddress(char *buffer, int address)
{
	InitMap();
	int low = 0;
	int high = MapSymbolCount - 1;
	while (low <= high) {
		int middle = (low + high) >> 1;
		if (address < MapSymbols[middle].Address) {
			high = middle - 1;
		} else if (address >= MapSymbols[middle + 1].Address) {
			low = middle + 1;
		} else {
			sprintf(buffer, "0x%x(%s+0x%x)", address, MapSymbols[middle].Name, address - MapSymbols[middle].Address);
			return;
		}
	}
	sprintf(buffer, "0x%x(Unknown)", address);
}

// 0x00617810
void datStack::DoTraceback(int length, StackFrame *frame, FILE *file, const char *separator)
{
	// After a crash the frames can lead anywhere: none outside the stack is read.
	const NT_TIB *thread = (const NT_TIB *)NtCurrentTeb();
	while (length-- && frame >= thread->StackLimit && frame + 1 <= thread->StackBase) {
		int address = frame->ReturnAddress;
		frame = frame->Previous;
		if (address < 0)
			return;
		char buffer[512];
		LookupAddress(buffer, address);
		if (file)
			fprintf(file, "%s,", buffer);
		else
			Displayf("%s", buffer);
	}
}

// 0x00617910
long __stdcall datStack::ExceptionFilter(_EXCEPTION_POINTERS *exception)
{
	CONTEXT *context = exception->ContextRecord;
	char buffer[512];
	LookupAddress(buffer, context->Eip);
	Displayf("EAX=%08lx EBX=%08lx ECX=%08lx EDX=%08lx\nESI=%08lx EDI=%08lx EBP=%08lx ESP=%08lx", context->Eax, context->Ebx, context->Ecx, context->Edx,
		context->Esi, context->Edi, context->Ebp, context->Esp);
	Displayf("Exception %lx at EIP=%s", exception->ExceptionRecord->ExceptionCode, buffer);
	DoTraceback(16, (StackFrame *)context->Ebp, 0, "\n");
	Displayf("ExceptMain: Abnormal exit.");
	return EXCEPTION_EXECUTE_HANDLER;
}
#endif
