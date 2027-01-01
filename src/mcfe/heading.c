// The file name is ours.
#include "mcfe/heading.h"
#include "mcfe/colors.h"
#include "mcfe/names.h"
#include "ui/base.h"


// 0x00448140
mcFeHeading::mcFeHeading(const char *name, const char *text, int priority) : mcUiHeading(name, text, priority)
{
	IgnoresMessageMode = false;
}

// 0x00448210
mcFeHeading::~mcFeHeading()
{
}

// 0x00448240
void mcFeHeading::Update()
{
	if (IsActive()) {
		uiRef<uiWidget> colors;
		if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors")) {
			SetTextColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::HeadingTextRegular, IgnoresMessageMode));
			SetShadowColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::HeadingTextShadow, IgnoresMessageMode));
		}
	}
	mcUiHeading::Update();
}
