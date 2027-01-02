// Names: ExceptMain in the Midtown Madness 2 linker map. The file name is ours.
#include "data/stack.h"
#include <windows.h>


int Main();

// 0x00618220
int ExceptMain()
{
	SetUnhandledExceptionFilter(datStack::ExceptionFilter);
	return Main();
}
