// The file name is ours.
#include "core/time.h"
#include <windows.h>
#include <mmsystem.h>


// 0x00618780
unsigned int coreGetTime()
{
	return timeGetTime();
}
