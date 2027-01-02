// The file name is in the exe, next to its allocation.
#include "data/unicode.h"
#include <stdarg.h>
#include <stdio.h>
#include "core/new.h"
#include <string.h>


// 0x00616480
wchar_t *WStringDuplicate(const wchar_t *string)
{
	if (!string)
		return 0;
	int length = WStringLength(string) + 1;
	return (wchar_t *)memcpy(NEW wchar_t[length], string, length * sizeof(wchar_t));
}

int WStringLength(const wchar_t *string)
{
	int length = 0;
	while (string[length])
		length++;
	return length;
}

void WStringCopy(wchar_t *dest, const wchar_t *src)
{
	while ((*dest++ = *src++) != 0)
		;
}

void WStringCopy(wchar_t *dest, const wchar_t *src, int size)
{
	for (int i = 0; i < size; i++) {
		dest[i] = *src;
		if (*src)
			src++;
	}
}

void WStringAppend(wchar_t *dest, const wchar_t *src)
{
	WStringCopy(dest + WStringLength(dest), src);
}

int WStringCompare(const wchar_t *a, const wchar_t *b)
{
	while (*a && *a == *b) {
		a++;
		b++;
	}
	return *a - *b;
}

const wchar_t *WStringFind(const wchar_t *string, wchar_t character)
{
	while (*string != character) {
		if (!*string++)
			return 0;
	}
	return string;
}

void WStringFormat(wchar_t *dest, const wchar_t *format, ...)
{
	va_list args;
	va_start(args, format);
	while (*format) {
		if (*format != '%') {
			*dest++ = *format++;
			continue;
		}
		format++;
		if (*format == 's') {
			const wchar_t *string = va_arg(args, const wchar_t *);
			if (!string)
				string = L"(null)";                         // as the C library of Windows
			WStringCopy(dest, string);
			dest += WStringLength(string);
		} else if (*format == 'd') {
			char number[16];
			sprintf(number, "%d", va_arg(args, int));
			for (int i = 0; number[i]; i++)
				*dest++ = number[i];
		} else if (*format) {
			*dest++ = *format;
		}
		if (*format)
			format++;
	}
	*dest = 0;
	va_end(args);
}
