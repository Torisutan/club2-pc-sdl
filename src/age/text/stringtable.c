// The file name is in the exe, next to its allocations.
#include "text/stringtable.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "text/hashtable.h"
#include "text/stringdata.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/unicode.h"
#include <malloc.h>
#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

int txtStringTable::MissingMode = MISSING_WARN;
const char *DefaultFontName;
txtStringTable STRINGTABLE;                              // 0x008582C8

// 0x005E1370
txtStringData::txtStringData()
{
	Hash = 0;
	Font = 0;
	Text = 0;
	Scale[0] = 1.0f;
	Scale[1] = 1.0f;
	OffsetX = OffsetY = 0;
	Flags = 1;
}

// 0x005E13A0
txtStringData::~txtStringData()
{
	if (Text)
		delete[] Text;
	if (Font) {
		if (FontName & 1)
			delete[] (char *)(FontName & ~1);
		else
			txtFreeFontTex(Font);
	}
}

// Returns false if no flag of the string is in flagsMask.
// 0x005E13E0
bool txtStringData::Load(Stream *stream, int flagsMask)
{
	stream->ReadInt((int *)&Hash, 1);
	stream->ReadShort(&Flags, 1);

	int length = 0;
	stream->ReadInt(&length, 1);
	char *fontName = 0;
	if (length) {
		fontName = (char *)_alloca(length + 1);
		stream->Read(fontName, length);
		fontName[length] = 0;
	}

	int textLength = 0;
	stream->ReadInt(&textLength, 1);
	wchar_t *text = (wchar_t *)_alloca((textLength + 1) * sizeof(wchar_t));
	stream->ReadShort(text, textLength);

	stream->ReadFloat(Scale, 2);
	stream->ReadByte(&OffsetX, 1);
	stream->ReadByte(&OffsetY, 1);
	if (Flags & flagsMask) {
		Font = txtGetFontTex(fontName, false);
		Text = WStringDuplicate(text);
		return true;
	}
	return false;
}

// 0x005E14E0
txtFontTex *txtStringData::GetFont()
{
	if (!Font || FontName & 1)
		return 0;
	return Font;
}

// 0x005E14F0
txtStringTable::txtStringTable()
{
	Table = 0;
	Identifiers = 0;
	NumIdentifiers = 0;
}

// 0x005E1500
void txtStringTable::Init()
{
#line 199
	Table = NEW txtHashTable(100);
}

// 0x005E1530
bool txtStringTable::Load(const char *name, int language, int flagsMask, bool readIdentifiers)
{
#line 269
	Table = NEW txtHashTable(100);

	Stream *file = Stream::Open(name, true);
	if (!file) {
		char path[256];
		ASSETP->FullPath(path, sizeof(path), "fonts", name, "strtbl");
		file = Stream::Open(path, true);
		if (!file) {
			Errorf("Failed to load stringtable %s", name);
			return false;
		}
	}
	Stream *stream = Stream::PreLoad(file);

	int numLanguages = 0;
	stream->ReadInt(&numLanguages, 1);
	int start = 0;
	for (int i = 0; i < numLanguages; i++) {
		int offset;
		stream->ReadInt(&offset, 1);
		if (i == language)
			start = offset;
	}

	int unused;
	stream->ReadInt(&unused, 1);
	if (readIdentifiers) {
		stream->ReadInt(&NumIdentifiers, 1);
#line 319
		Identifiers = NEW char *[NumIdentifiers];
		for (int i = 0; i < NumIdentifiers; i++) {
			int length;
			stream->ReadInt(&length, 1);
#line 324
			Identifiers[i] = NEW char[length + 1];
			stream->Read(Identifiers[i], length + 1);
			Identifiers[i][length] = 0;
		}
	}

	if (!start) {
		Errorf("No data for language %d", language);
		stream->Close();
		return false;
	}

	stream->Seek(start);
	int count = 0;
	stream->ReadInt(&count, 1);
	for (int j = 0; j < count; j++) {
		txtStringData data;
		if (data.Load(stream, flagsMask)) {
#line 347
			txtStringData *string = NEW txtStringData;
			*string = data;
			Table->Insert(string->Hash, string);
		}
		data.Font = 0;
		data.Text = 0;
	}
	stream->Close();
	if (!count) {
		Errorf("No translations available for %s", txtLanguage::GetCode(language));
		return false;
	}
	return true;
}

// The same hash as in HashTable.
// 0x005E17E0
unsigned int txtHash(const char *string)
{
	unsigned int hash = 0;
	for (const char *s = string; *s; s++) {
		hash = (hash << 4) + *s;
		unsigned int high = hash & 0xF0000000;
		if (high)
			hash ^= high ^ (high >> 24);
	}
	return hash;
}

// 0x005E1820
txtStringData *txtStringTable::Get(const char *identifier)
{
	if (!Table) {
		Errorf("Must call STRINGTABLE.Init() or STRINGTABLE.Load() before txtStringTable::Get()");
		return 0;
	}

	txtStringData *string = Table->Access(txtHash(identifier));
	if (!string) {
		if (MissingMode == MISSING_WARN || MissingMode == MISSING_MARK)
			Warningf("String '%s' not in stringtable (creating temporary entry).", identifier);
		else if (MissingMode == MISSING_ABORT)
			Quitf("String '%s' not in stringtable", identifier);

		USES_UNICODE;
		wchar_t *text;
		if (MissingMode == MISSING_MARK) {
			char *marked = (char *)_alloca(strlen(identifier) + 5);
			strcpy(marked, "!!");
			strcat(marked, identifier);
			strcat(marked, "!!");
			text = UNICODE_COPY(marked);
		} else {
			text = UNICODE_COPY(identifier);
		}

#line 426
		string = NEW txtStringData;
		string->Text = WStringDuplicate(text);
		string->Hash = txtHash(identifier);
		string->Font = txtGetFontTex(DefaultFontName, false);
		Table->Insert(string->Hash, string);
	}
	return string;
}

// 0x005E1A00
bool txtStringTable::Exists(const char *identifier)
{
	if (!Table) {
		Errorf("Must call STRINGTABLE.Init() or STRINGTABLE.Load() before txtStringTable::Exists()");
		return false;
	}
	return Table->Access(txtHash(identifier)) ? true : false;
}

// Empties the table and deletes the strings in it.
// 0x005E1A40
void txtHashTable::DeleteStrings()
{
	for (int i = 0; i < Size; i++)
		while (Entries[i]) {
			txtHashEntry *next = Entries[i]->Next;
			delete Entries[i]->Data;
			delete Entries[i];
			Entries[i] = next;
		}
}

// 0x005E1AB0
void txtStringTable::Kill()
{
	Table->DeleteStrings();
	delete Table;
	Table = 0;
	for (int i = 0; i < NumIdentifiers; i++)
		delete[] Identifiers[i];
	delete[] Identifiers;
	NumIdentifiers = 0;
	Identifiers = 0;
}

// 0x005E1B20
txtFormat::txtFormat()
{
	Flags = 0x702;
	X = 0;
	Y = 0;
	Top = 0;
	Bottom = 9999;
	Left = 0;
	Right = 9999;
	First = 0;
	Last = 9999;
	FixedWidth = 0;
	Width = Height = 0;
	ScaleX = ScaleY = 1.0f;
	Color = 0xFFFFFFFF;
	BlendSet = 4;
}

const char *LanguageCodes[txtLanguage::COUNT] = { "en", "es", "fr", "de", "it", "pt", "jp", "ch", "ko", "no" };

// 0x005E1B70
const char *txtLanguage::GetCode(int language)
{
	return LanguageCodes[language];
}

// 0x005E1B80
int txtLanguage::Find(const char *code)
{
	for (int i = 0; i < COUNT; i++)
		if (!stricmp(code, LanguageCodes[i]))
			return i;
	return -1;
}
