#include "data/wstring.h"
#include "core/new.h"
#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

wchar_t atWString::Empty[1];                             // 0x008600AC

// 0x006060D0
void atWString::Append(const char *string, int length)
{
	int size = Length + length + 1;
	if (size > Size) {
		size = (size + 7) & ~7;
#line 27
		wchar_t *grown = NEW wchar_t[size];
		if (String)
			memcpy(grown, String, Size * sizeof(wchar_t));
		Size = size;
		delete String;
		String = grown;
	}
	for (int i = 0; i < length; i++)
		String[Length + i] = string[i];
	String[Length + length] = 0;
	Length += length;
}

// 0x00606190
void atWString::Append(const wchar_t *string, int length)
{
	int size = Length + length + 1;
	if (size > Size) {
		size = (size + 7) & ~7;
#line 51
		wchar_t *grown = NEW wchar_t[size];
		if (String)
			memcpy(grown, String, Size * sizeof(wchar_t));
		Size = size;
		delete String;
		String = grown;
	}
	memcpy(String + Length, string, length * sizeof(wchar_t));
	String[Length + length] = 0;
	Length += length;
}
