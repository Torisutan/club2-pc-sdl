// All names here are ours, also that of the file. The code is at 0x005E26A0-0x005E275F, before hashtable.c.
#ifndef TEXT_STRING_H
#define TEXT_STRING_H

#include "text/stringdata.h"

struct txtFormat;
class txtFontTex;

// A text of the string table.
class txtString {
public:
	txtString();

	void Set(const char *identifier);
	void Draw(float x, float y, txtFormat *format, bool measureOnly);
	void Measure(int &width, int &height, const txtFormat *format);
	txtFontTex *GetFont() { return Data->GetFont(); }

private:
	txtStringData *Data;
};

#endif
