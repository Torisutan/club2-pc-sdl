// Names: ExceptMain in the Midtown Madness 2 linker map. The file name is ours.
#ifdef _WIN32
#include "data/stack.h"
#include <windows.h>
#endif


int Main();

// 0x00618220
int ExceptMain()
{
#ifdef _WIN32
	SetUnhandledExceptionFilter(datStack::ExceptionFilter);
#endif
	return Main();
}
