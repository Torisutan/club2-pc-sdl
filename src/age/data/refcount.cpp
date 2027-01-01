// Names: see refcount.h. The file lies before wstring.cpp in the exe.
#include "refcount.h"


// 0x006060B0
datRefCount::~datRefCount()
{
}

// 0x006060C0
datRefCount::datRefCount()
{
	RefCount = 0;
}
