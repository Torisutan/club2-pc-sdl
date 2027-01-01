// Names: txtStringTable in mc2hook, mc2hook/age/text/stringtable.h (MIT). Init is in a message of the exe. MissingMode is ours.
#ifndef TEXT_STRINGTABLE_H
#define TEXT_STRINGTABLE_H

#include "text/language.h"

class txtHashTable;
struct txtStringData;

// The texts of the game in one language.
class txtStringTable {
public:
	txtStringTable();

	void Init();
	bool Load(const char *name, int language, int flagsMask, bool readIdentifiers);
	txtStringData *Get(const char *identifier);
	bool Exists(const char *identifier);
	void Kill();
	bool IsInitialized() const { return Table != 0; }    // our name

	// What Get does if there is no such text. In every case it adds a new one with the identifier as text.
	enum { MISSING_SILENT, MISSING_WARN, MISSING_MARK, MISSING_ABORT };
	static int MissingMode;

private:
	txtHashTable *Table;                                 // +0x00
	char **Identifiers;                                  // +0x04
	int NumIdentifiers;                                  // +0x08
};

extern txtStringTable STRINGTABLE;

// Our name. The font for texts whose language has none of its own.
extern const char *DefaultFontName;

#endif
