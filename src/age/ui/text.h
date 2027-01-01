// The file name, uiText, uiDynamicText and uiTranslatedText are in the exe. Every other name here is ours.
#ifndef UI_TEXT_H
#define UI_TEXT_H

#include "text/format.h"
#include "text/string.h"
#include "ui/visual.h"
#include <wchar.h>

class txtFontTex;

enum {
	uiDynamicTextSet = uiCommand | 5010,
	uiTranslatedTextSet = uiCommand | 5020,
	uiTranslatedTextReload = uiCommand | 6000,
	uiDynamicTextChanged = uiNotice | 5010,
	uiTranslatedTextChanged = uiNotice | 5020,
	uiTextShadowColorSet = uiNotice | 5050
};

class uiDynamicTextEventData : public uiEventData {
public:
	uiDynamicTextEventData() { Text = 0; }

#line 58 "..\\ui/text.h"
	virtual datRef<uiEventData> New() { return NEW uiDynamicTextEventData; }

	const wchar_t *Text;                 // +0x08
};

class uiTranslatedTextEventData : public uiEventData {
public:
	uiTranslatedTextEventData() { Identifier = ""; }

#line 78 "..\\ui/text.h"
	virtual datRef<uiEventData> New() { return NEW uiTranslatedTextEventData; }

	const char *Identifier;              // +0x08
};

// Text in a box, with or without a shadow.
class uiText : public uiVisualWithBlendColor {
public:
	enum { AlignCenter, AlignLeft, AlignRight };

	uiText(const char *name, int x, int y, int priority, const uiRef<uiMaster> &master);
	~uiText();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void AfterLoad();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "uiText"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiText", name)) return true; return uiVisualWithBlendColor::IsClass(name); }

	virtual void SetBox(int width, int height);
	virtual void SetBoxCorner(int right, int bottom);
	virtual void SetFixedWidth(bool on);
	virtual void SetCharacterWidth(int width);
	virtual void SetAlignment(int alignment);
	virtual void GetTextSize(int &width, int &height);
	virtual void SetShadow(bool on);
	virtual void SetShadowOffset(int x, int y);
	virtual void SetShadowColor(const Vector4 &color, int item);
	virtual void SetShadowColor(const datRef<uiEventData> &data, int item);

	void SetScale(float x, float y);
	int GetAlignment() const { return Alignment; }

protected:
	void Start(int priority);
	void UpdateFormat();

	txtFormat Format;                    // +0x6C
	int Width;                           // +0xAC, of the box
	int Height;                          // +0xB0
	int Alignment;                       // +0xB4
	bool Shadow;                         // +0xB8
	Vector4 ShadowColor;                 // +0xBC
	int ShadowOffsetX;                   // +0xCC
	int ShadowOffsetY;                   // +0xD0
	float ScaleX;                        // +0xD4
	float ScaleY;                        // +0xD8
};

// A text that the program sets, in any font.
class uiDynamicText : public uiText {
public:
	// A maxLength of -1 means the length of the first text.
	uiDynamicText(const char *name, int x, int y, int priority, const char *text, int maxLength, const uiRef<uiMaster> &master);
	uiDynamicText(int x, int y, int priority, const char *text, int maxLength, const uiRef<uiMaster> &master);
	~uiDynamicText();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Draw();
	virtual const char *GetClassName() { return "uiDynamicText"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiDynamicText", name)) return true; return uiText::IsClass(name); }
	virtual void GetTextSize(int &width, int &height);

	virtual void SetText(const char *text);
	virtual void SetText(const datRef<uiEventData> &data);
	virtual void SetText(const wchar_t *text);
	virtual void SetTranslatedText(const char *identifier);
	virtual void SetMaxLength(int length);
	virtual void SetFont(const char *name);

private:
	void Create(const char *text);

	wchar_t *Text;                       // +0xDC
	txtFontTex *Font;                    // +0xE0
	int MaxLength;                       // +0xE4
	datRef<uiDynamicTextEventData> TextData;               // +0xE8
};

// A text of the string table. It follows the language.
class uiTranslatedText : public uiText {
public:
	uiTranslatedText(const char *name, const char *identifier, int x, int y, int priority, const uiRef<uiMaster> &master);
	~uiTranslatedText();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Draw();
	virtual void Refresh(int what);
	virtual const char *GetClassName() { return "uiTranslatedText"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiTranslatedText", name)) return true; return uiText::IsClass(name); }
	virtual void GetTextSize(int &width, int &height);

	virtual void SetText(const char *identifier);
	virtual void SetText(const datRef<uiEventData> &data);

private:
	void Create(const char *identifier);

	char Identifier[52];                 // +0xDC
	txtString String;                    // +0x110
	datRef<uiTranslatedTextEventData> TextData;            // +0x114
};

#endif
