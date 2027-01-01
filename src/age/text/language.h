// Names: txtLanguage in mc2hook, mc2hook/age/text/language.h (MIT). The two functions have our names.
#ifndef TEXT_LANGUAGE_H
#define TEXT_LANGUAGE_H

class txtLanguage {
public:
	enum eLanguage { ENGLISH, SPANISH, FRENCH, GERMAN, ITALIAN, PORTUGUESE, JAPANESE, CHINESE, KOREAN, NORWEGIAN, COUNT };

	static const char *GetCode(int language);     // "en"
	static int Find(const char *code);           // -1 if there is no such language
};

extern const char *LanguageCodes[txtLanguage::COUNT];

#endif
