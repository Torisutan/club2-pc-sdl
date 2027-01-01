// The file name is ours.
#include "mcfe/background.h"
#include "mcfe/colors.h"
#include "mcfe/names.h"
#include "ui/base.h"


// 0x00445FF0
mcFeBackground::mcFeBackground(const char *name, int priority) : mcUiBackground(name, priority)
{
	ColorsTuned = false;
}

// 0x004460A0
void mcFeBackground::Update()
{
	if (IsActive()) {
		uiRef<uiWidget> colors;
		if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors")) {
			SetColor(ColorBackground, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::Background, false));
			SetColor(ColorWindowBorder, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::WindowBorder, false));
			SetColor(ColorTitleUpperLeft, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::TitleUpperLeft, false));
			SetColor(ColorTitleUpperRight, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::TitleUpperRight, false));
			SetColor(ColorTitleLowerLeft, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::TitleLowerLeft, false));
			SetColor(ColorTitleLowerRight, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::TitleLowerRight, false));
		}
	}
	mcUiBackground::Update();
}
