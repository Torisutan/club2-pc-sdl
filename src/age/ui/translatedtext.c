// The file name is in the exe, next to the allocations. The names of the methods are ours.
#include "ui/text.h"
#include "gfx/color.h"


// #line gives an allocation its original line number, which the exe holds.

// 0x00563EC0
void uiTranslatedText::Draw()
{
	uiWidget::Draw();
	if (IsActive() && Visible && Identifier[0]) {
		if (Shadow) {
			unsigned int color = Format.Color;
			Format.Color = PackColor(ShadowColor);
			String.Draw(X + ShadowOffsetX, Y + ShadowOffsetY, &Format, 0);
			Format.Color = color;
			Format.SetPosition(0, 0);
		}
		String.Draw(X, Y, &Format, 0);
	}
}

// 0x00563F90
void uiTranslatedText::Refresh(int what)
{
	if (what & 1)
		String.Set(Identifier);
}

// 0x00563FB0
void uiTranslatedText::GetTextSize(int &width, int &height)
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
	String.Measure(width, height, &format);
}

// 0x00564080
uiTranslatedText::~uiTranslatedText()
{
}

// 0x00564100
void uiTranslatedText::SetText(const char *identifier)
{
	TextData->Identifier = identifier;
	SetText(datRef<uiEventData>(TextData));
}

// 0x00564150
void uiTranslatedText::SetText(const datRef<uiEventData> &data)
{
	if (strcmp(Identifier, static_cast<uiTranslatedTextEventData &>(*data).Identifier)) {
		strcpy(Identifier, static_cast<uiTranslatedTextEventData &>(*data).Identifier);
		String.Set(Identifier);
		SendEvent(uiTranslatedTextChanged, data);
	}
}

// 0x00564200
void uiTranslatedText::Create(const char *identifier)
{
	RefCount++;
#line 56
	TextData = NEW uiTranslatedTextEventData;
	Identifier[0] = 0;
	if (identifier)
		SetText(identifier);
	else
		Identifier[0] = 0;
	RefCount--;
}

// 0x005642A0
void uiTranslatedText::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (IsActive()) {
		uiEventData *object = data;
		switch (event) {
		case uiTranslatedTextSet:
			if (object)
				SetText(object);
			break;
		case uiTranslatedTextReload:
			String.Set(Identifier);
			break;
		default:
			uiText::HandleEvent(sender, event, data);
			break;
		}
	} else
		uiText::HandleEvent(sender, event, data);
}

// 0x00564330
uiTranslatedText::uiTranslatedText(const char *name, const char *identifier, int x, int y, int priority, const uiRef<uiMaster> &master)
	: uiText(name, x, y, priority, master)
{
	Create(identifier);
}
