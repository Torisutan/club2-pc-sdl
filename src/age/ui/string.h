// The file name string.c is in the exe, next to its allocations. All names here are ours.
#ifndef UI_STRING_H
#define UI_STRING_H

#include <string.h>

// A string that a widget or a table of widgets is known by.
class uiStringBase {
public:
	uiStringBase() { String = ""; }
	virtual ~uiStringBase() {}
	virtual void Set(const char *string) = 0;

	const char *Get() const { return String; }

protected:
	char *String;                 // +0x04
};

// Points to a string that somebody else owns.
class uiStringPointer : public uiStringBase {
public:
	uiStringPointer(const char *string) { Set(string); }
	uiStringPointer(const uiStringPointer &other) { Set(other.String); }
	virtual void Set(const char *string)
	{
		if (string)
			String = (char *)string;
		else
			String = "";
	}

	bool operator<(const uiStringPointer &other) const { return strcmp(String, other.String) < 0 ? true : false; }
};

// Holds a copy of a string, either in a buffer of a fixed size or in one that is as long as the string.
class uiString : public uiStringBase {
public:
	uiString(int length = 0);
	uiString(char *string, bool takeOwnership);
	~uiString();

	uiString &operator=(const char *string);
	virtual void Set(const char *string);

private:
	void Assign(const char *string, int length);
	void Take(char *string);

	bool Owned;                          // +0x08
	int Size;                            // +0x0C, 0 without a fixed size
};

#endif
