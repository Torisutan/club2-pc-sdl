// Names: ExceptMain in the Midtown Madness 2 linker map. The file name is ours.
#include "core/output.h"
#include "data/stack.h"
#include <windows.h>


int Main();

// 0x00618220
int ExceptMain()
{
	int result = 1;
	__try {
		result = Main();
	} __except (datStack::ExceptionFilter(GetExceptionInformation())) {
		Displayf("ExceptMain: Abnormal exit.");
	}
	return result;
}
