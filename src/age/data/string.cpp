// StringDuplicate and formatf: Midtown Madness 2 linker map (string.obj).
#include "data/string.h"
#include "core/new.h"
#include "core/output.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>


// Copies a path in lower case and with backslashes.
// 0x006149C0
void NormalizePath(char *dest, const char *src)
{
	int c;
	do {
		c = *src++;
		if (c >= 'A' && c <= 'Z')
			c += 'a' - 'A';
		else if (c == '/')
			c = '\\';
		*dest++ = (char)c;
	} while (c);
}

// strncpy, but always terminated.
// 0x006149F0
void StringCopy(char *dest, const char *src, int size)
{
	dest[--size] = 0;
	strncpy(dest, src, size);
}

// 0x00614A10
char *formatf(char *buffer, int size, const char *format, ...)
{
	va_list args;
	va_start(args, format);
	buffer[size - 1] = 0;
	vsprintf(buffer, format, args);
	va_end(args);
	return buffer;
}

// 0x00614A40
char *StringDuplicate(const char *string, const char *file, int line)
{
	if (!string)
		return 0;
	int size = strlen(string) + 1;
	return (char *)memcpy(new(file, line) char[size], string, size);
}
