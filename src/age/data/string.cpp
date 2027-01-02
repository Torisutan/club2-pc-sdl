// StringDuplicate and formatf: Midtown Madness 2 linker map (string.obj).
#include "data/string.h"
#include "core/new.h"
#include "core/output.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>


// Copies a path in lower case and with backslashes.
// 0x006149C0
void FUN_006149c0(char *dest, const char *src)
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
void FUN_006149f0(char *dest, const char *src, int size)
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

// True for a string that never needs a copy. No string is one in this build, and LINK merged the function with others at 0x004BD000.
bool FUN_004bd000(const char *string)
{
	return false;
}

// 0x00614A90
const char *FUN_00614a90(const char *string, const char *file, int line)
{
	if (FUN_004bd000(string))
		return string;
	return StringDuplicate(string, file, line);
}

// Frees what FUN_00614a90 returned.
// 0x00614AB0
void FUN_00614ab0(const char *string)
{
	if (!FUN_004bd000(string))
		delete[] (char *)string;
}
