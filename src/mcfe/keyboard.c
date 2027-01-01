// The file name is ours.
#include "mcfe/keyboard.h"
#include "mcfe/colors.h"
#include "mcfe/names.h"
#include "ui/base.h"


// 0x00448300
mcFeKeyboard::mcFeKeyboard(const char *name, int priority) : mcUiKeyboard(name, priority)
{
	IgnoresMessageMode = true;
}

// 0x004483A0
mcFeKeyboard::~mcFeKeyboard()
{
}

// 0x004483D0
void mcFeKeyboard::Update()
{
	if (IsActive()) {
		uiRef<uiWidget> colors;
		if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors")) {
			SetColor(COLOR_KEY, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::KeyboardKey, IgnoresMessageMode));
			SetColor(COLOR_CHAR, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::KeyboardChar, IgnoresMessageMode));
			SetColor(COLOR_SELECT, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::KeyboardSelected, IgnoresMessageMode));
		}
	}
	mcUiKeyboard::Update();
}
