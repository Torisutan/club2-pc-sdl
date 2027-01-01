// The file name is in the exe, next to the allocations.
#include "ui/string.h"
#include "core/new.h"
#include "core/output.h"
#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

// 0x00566E50
uiString::uiString(int length)
{
	Owned = false;
	Size = 0;
	if (length) {
		int size = length + 1;
#line 18
		String = NEW char[size];
		Size = size;
		Owned = true;
		String[0] = 0;
	}
}

// 0x00566EA0
uiString::~uiString()
{
	if (Owned)
		delete String;
}

// 0x00566ED0
void uiString::Assign(const char *string, int length)
{
	if (string == String)
		return;

	if (length) {
		if (Owned)
			delete String;
		int size = length + 1;
#line 123
		String = NEW char[size];
		Size = size;
		Owned = true;
	}

	if (Size == 0) {
		if (Owned == true)
			delete String;
		if (string && *string) {
#line 135
			String = NEW char[strlen(string) + 1];
			strcpy(String, string);
			Owned = true;
		} else {
			String = "";
			Owned = false;
		}
	} else if (string)
		formatf(String, Size - 1, string);
	else
		String[0] = 0;
}

// 0x00566FB0
void uiString::Take(char *string)
{
	if (Owned == true)
		delete String;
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
