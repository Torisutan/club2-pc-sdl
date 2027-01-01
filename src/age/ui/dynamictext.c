// The file name is in the exe, next to the allocations. The names of the methods are ours.
#include "ui/text.h"
#include "core/output.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "text/fonttex.h"
#include "text/stringdata.h"
#include "text/stringtable.h"


// #line gives an allocation its original line number, which the exe holds.


template <class T> inline void CheckReferences(datRef<T> data) {}

// 0x00563720
void uiText::SetShadowColor(const Vector4 &color, int item)
{
	CheckReferences(BlendColorData);
	BlendColorData->Color = color;
	SetShadowColor(datRef<uiEventData>(BlendColorData), item);
	CheckReferences(BlendColorData);
}

// 0x005637B0
void uiDynamicText::Draw()
{
	uiWidget::Draw();
	if (!Font) {
		Warningf("uiDynamicText: font isn't set. Using default font.");
		Font = txtGetFontTex(0, false);
	}
	if (IsActive() && Visible) {
		if (Shadow) {
			unsigned int color = Format.Color;
			Format.Color = PackColor(ShadowColor);
			Font->Draw(X + ShadowOffsetX, Y + ShadowOffsetY, Text, 1.0f, 1.0f, &Format, false, 0);
			Format.Color = color;
			Format.SetPosition(0, 0);
		}
		Font->Draw(X, Y, Text, 1.0f, 1.0f, &Format, false, 0);
	}
}

// 0x005638C0
void uiDynamicText::SetTranslatedText(const char *identifier)
{
	txtStringData *string = STRINGTABLE.Get(identifier);
	SetText(string->Text);
}

// 0x005638F0
void uiDynamicText::SetMaxLength(int length)
{
#line 257
	wchar_t *text = NEW wchar_t[length + 1];
	if (MaxLength > length)
		Text[length] = 0;
	wcscpy(text, Text);
	delete[] Text;
	MaxLength = length;
	Text = text;
}

// 0x00563960
void uiDynamicText::SetFont(const char *name)
{
	txtFreeFontTex(Font);
	Font = txtGetFontTex(name, false);
}

// 0x00563990
void uiDynamicText::GetTextSize(int &width, int &height)
{
	txtFormat format;
	format.Top = 0;
	format.Bottom = Height - 1;
	format.Left = 0;
	format.Right = Width - 1;
	format.X = 0;
	format.Y = 0;
	format.SetScale(ScaleX, ScaleY);
	format.Flags = format.Flags & ~(txtFormat::CENTER | txtFormat::RIGHT) | txtFormat::LEFT;
	Font->Draw(0.0f, 0.0f, Text, 1.0f, 1.0f, &format, true, 0);
	width = format.Width;
	height = format.Height;
}

// 0x00563A80
uiDynamicText::~uiDynamicText()
{
	txtFreeFontTex(Font);
	delete[] Text;
}

// 0x00563B20
void uiDynamicText::SetText(const char *text)
{
	AsciiToUnicode(Text, text, strlen(text));
	Text[strlen(text)] = 0;
	TextData->Text = Text;
	SetText(datRef<uiEventData>(TextData));
}

// 0x00563BD0
void uiDynamicText::SetText(const wchar_t *text)
{
	TextData->Text = text;
	SetText(datRef<uiEventData>(TextData));
}

// 0x00563C20
void uiDynamicText::SetText(const datRef<uiEventData> &data)
{
	if (wcscmp(Text, static_cast<uiDynamicTextEventData &>(*data).Text)) {
		wcscpy(Text, static_cast<uiDynamicTextEventData &>(*data).Text);
		SendEvent(uiDynamicTextChanged, data);
	}
}

// 0x00563C90
void uiDynamicText::Create(const char *text)
{
#line 60
	TextData = NEW uiDynamicTextEventData;
	if (MaxLength == -1)
		MaxLength = strlen(text);
#line 69
	Text = NEW wchar_t[MaxLength + 1];
	AsciiToUnicode(Text, text, strlen(text));
	Text[strlen(text)] = 0;
}

// 0x00563D90
void uiDynamicText::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (IsActive()) {
		uiEventData *object = data;
		switch (event) {
		case uiDynamicTextSet:
			if (object)
				SetText(object);
			break;
		default:
			uiText::HandleEvent(sender, event, data);
			break;
		}
	} else
		uiText::HandleEvent(sender, event, data);
}

// 0x00563E00
uiDynamicText::uiDynamicText(const char *name, int x, int y, int priority, const char *text, int maxLength, const uiRef<uiMaster> &master)
	: uiText(name, x, y, priority, master), Text(0), Font(0), MaxLength(maxLength)
{
	Create(text);
}

// 0x00563E60
uiDynamicText::uiDynamicText(int x, int y, int priority, const char *text, int maxLength, const uiRef<uiMaster> &master)
	: uiText(0, x, y, priority, master), Text(0), Font(0), MaxLength(maxLength)
{
	Create(text);
}
