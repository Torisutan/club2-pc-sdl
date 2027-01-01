// atString and atArray are names from the community's symbol list and the exe's file names. The members' names are ours.
#ifndef ATL_STRING_H
#define ATL_STRING_H

#include "core/new.h"

#include <string.h>

// A string that grows as needed.
class atString {
public:
	atString() { Data = 0; Length = 0; Size = 0; }
	atString(const char *string) { Data = 0; Length = 0; Size = 0; Append(string, strlen(string)); }
	atString(const atString &string) { Data = 0; Length = 0; Size = 0; Append(string.Data, string.Length); }
	~atString() { delete[] Data; }

	atString &operator=(const char *string) { Length = 0; Append(string, strlen(string)); return *this; }
	atString &operator=(const atString &string) { Length = 0; Append(string.Data, string.Length); return *this; }
	bool operator==(const atString &string) const { return Length == string.Length && !strcmp(*this, string); }
	operator const char *() const { return Length ? Data : ""; }

	void Append(const char *string, int length);
	int GetLength() const { return Length; }

private:
	char *Data;                          // +0x00
	unsigned short Length;               // +0x04
	unsigned short Size;                 // +0x06
};

#endif
