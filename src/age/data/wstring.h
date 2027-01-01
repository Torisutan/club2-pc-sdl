// The file name wstring.cpp is in the exe, next to its allocations. All names here are ours.
#ifndef DATA_WSTRING_H
#define DATA_WSTRING_H

#include <string.h>
#include <wchar.h>

// A string of wide characters that grows.
class atWString {
public:
	atWString() { String = 0; Length = Size = 0; }
	atWString(const char *string) { String = 0; Length = 0; Size = 0; Append(string, strlen(string)); }
	atWString(const atWString &string) { String = 0; Length = 0; Size = 0; Append(string.String, string.Length); }
	~atWString() { delete String; }

	atWString &operator=(const atWString &string) { Length = 0; Append(string.String, string.Length); return *this; }
	operator const wchar_t *() const { return Length ? String : Empty; }
	int GetLength() const { return Length; }

	void Append(const char *string, int length);
	void Append(const wchar_t *string, int length);

private:
	wchar_t *String;                     // +0x00
	unsigned short Length;               // +0x04
	unsigned short Size;                 // +0x06, in characters, a multiple of 8

	static wchar_t Empty[1];
};

#endif
