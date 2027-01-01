// Names: txtStringData in mc2hook, mc2hook/age/text/stringdata.h (MIT). GetFont and NameTag are ours.
#ifndef TEXT_STRINGDATA_H
#define TEXT_STRINGDATA_H

#include <wchar.h>

class Stream;
class txtFontTex;

// One text of the string table and how to draw it.
struct txtStringData {
	txtStringData();
	~txtStringData();

	bool Load(Stream *stream, int flagsMask);
	txtFontTex *GetFont();
	const wchar_t *GetText() const { return Text; }      // our name

	unsigned int Hash;                                   // +0x00, of the identifier
	union {                                              // +0x04
		txtFontTex *Font;
		int FontName;                                    // the lowest bit is set: a string with the name of the font
	};
	wchar_t *Text;                                       // +0x08
	float Scale[2];                                      // +0x0C
	char OffsetX;                                        // +0x14
	char OffsetY;                                        // +0x15
	unsigned short Flags;                                // +0x16, a string is only loaded if the caller wants one of its flags
};

#endif
