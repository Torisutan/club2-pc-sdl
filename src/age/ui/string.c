// The file name is in the exe, next to the allocations.
#include "ui/string.h"
#include "core/new.h"
#include "core/output.h"
#include <string.h>



// 0x00566E50
uiString::uiString(int length)
{
	Owned = false;
	Size = 0;
	if (length) {
		int size = length + 1;
		char *copy = NEW char[size];
		copy[0] = 0;
		String = copy;
		Size = size;
		Owned = true;
	}
}

// 0x00566EA0
uiString::~uiString()
{
	if (Owned)
		delete[] String;
}

// 0x00566ED0
void uiString::Assign(const char *string, int length)
{
	if (string == String)
		return;

	if (length) {
		if (Owned)
			delete[] String;
		int size = length + 1;
		String = NEW char[size];
		Size = size;
		Owned = true;
	}

	if (Size == 0) {
		if (Owned == true)
			delete[] String;
		if (string && *string) {
			char *copy = NEW char[strlen(string) + 1];
			strcpy(copy, string);
			String = copy;
			Owned = true;
		} else {
			String = "";
			Owned = false;
		}
	} else if (string)
		formatf((char *)String, Size - 1, "%s", string);	// with a fixed size the string is ours
	else
		((char *)String)[0] = 0;
}

// 0x00566FB0
void uiString::Take(char *string)
{
	if (Owned == true)
		delete[] String;
	Size = 0;
	if (string) {
		String = string;
		Owned = true;
	} else {
		String = "";
		Owned = false;
	}
}

// 0x00567010
uiString::uiString(char *string, bool takeOwnership)
{
	Owned = false;
	Size = 0;
	if (!takeOwnership)
		Assign(string, 0);
	else
		Take(string);
}

// 0x00567060
uiString &uiString::operator=(const char *string)
{
	Assign(string, 0);
	return *this;
}

// 0x00567080
void uiString::Set(const char *string)
{
	Assign(string, 0);
}
