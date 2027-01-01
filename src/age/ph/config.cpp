// The file name is that of the header, after the class.
#include "ph/config.h"


unsigned int phConfig::DebugFlags = 0xffffffff;          // 0x006741A0
bool phConfig::RefCountingEnabled;                       // 0x006CE210

// 0x005CDA90
void phConfig::EnableRefCounting()
{
	RefCountingEnabled = true;
}
