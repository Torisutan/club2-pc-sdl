// The file name is in the exe, next to its allocation.
#include "data/unicode.h"
#include "core/new.h"
#include <string.h>


// 0x00616480
wchar_t *WStringDuplicate(const wchar_t *string)
{
	if (!string)
		return 0;
	int length = wcslen(string) + 1;
#line 15
	return (wchar_t *)memcpy(NEW wchar_t[length], string, length * sizeof(wchar_t));
}
