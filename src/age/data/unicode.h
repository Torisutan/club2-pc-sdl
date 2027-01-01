#ifndef DATA_UNICODE_H
#define DATA_UNICODE_H

#include <malloc.h>
#include <string.h>
#include <wchar.h>

// Name: age/string/unicode.h in mc2hook (MIT).
wchar_t *WStringDuplicate(const wchar_t *string);

// Widens size characters. Our name. The exe has a copy that is not inlined at 0x004056F0.
inline wchar_t *AsciiToUnicode(wchar_t *dest, const char *src, int size)
{
	for (int i = 0; i < size; i++)
		dest[i] = src[i] & 0xff;
	return dest;
}

// The other direction. Our name; not inlined at 0x00405730.
inline char *UnicodeToAscii(char *dest, const wchar_t *src, int size)
{
	for (int i = 0; i < size; i++)
		dest[i] = (char)src[i];
	return dest;
}

// A temporary wide copy of a string, on the stack of the caller, like A2W of ATL. Our names.
#define USES_UNICODE int unicodeSize
#define UNICODE_COPY(string) \
	(!(string) ? 0 : (unicodeSize = strlen(string) + 1, AsciiToUnicode((wchar_t *)_alloca(unicodeSize * sizeof(wchar_t)), string, unicodeSize)))
#define ASCII_COPY(string) \
	(!(string) ? 0 : (unicodeSize = wcslen(string) + 1, UnicodeToAscii((char *)_alloca(unicodeSize), string, unicodeSize)))

#endif
