// The file name is ours.
#include "mcfe/menus.h"
#include "mcfe/colors.h"
#include "mcfe/names.h"
#include "core/output.h"
#include "data/parser.h"
#include "ui/base.h"
#include "ui/string.h"


// 0x0044B200
mcFeBigIcons::mcFeBigIcons(const char *name, int priority) : mcUiBigIcons(name, priority)
{
	AddDisplayType("Regular", RENDER_ADDED);
	AddDisplayType("Controller", RENDER_BLENDED);
	Unknown78 = false;
}

// 0x0044B300
void mcFeBigIcons::Update()
{
	if (IsActive()) {
		uiRef<uiWidget> colors;
		if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors")) {
			SetColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::BigIconsRegular, false), StyleRegular);
			SetColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::BigIconsController, false), StyleController);
		}
	}
	mcUiBigIcons::Update();
}

// 0x0044B3B0
void mcFeIconMenu::FileIO(datParser &parser)
{
	mcUiIconMenu::FileIO(parser);
	char prefix[40];
	if (IsTuned())
		prefix[0] = 0;
	else
		formatf(prefix, sizeof(prefix), "%s.", Name->Get());
	char name[160];
	formatf(name, sizeof(name), "%sOffsetToIconBarY", prefix);
	parser.AddValue(name, &OffsetToIconBarY);
}

// 0x0044B440
void mcFeIconMenu::Update()
{
	if (IsActive()) {
		uiRef<uiWidget> colors;
		float alpha = 1.0f;
		if (Perimeter) {
			float y = Perimeter->BottomBarOffsetY;
			y += OffsetToIconBarY;
			SetPosition(X, (int)(y + Perimeter->BottomPosY));
			alpha = Perimeter->BottomBarOpacity;
		}
		if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors")) {
			Vector4 color;
			color = static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::IconMenuRegular, IgnoresMessageMode);
			color.w *= alpha;
			SetRegularColor(color);
			color = static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::IconMenuCursor, IgnoresMessageMode);
			color.w *= alpha;
			SetCursorColor(color);
		}
	}
	mcUiIconMenu::Update();
}

// 0x0044B590
void mcFeIconMenu::SetPerimeter(const uiRef<mcFePerimeter> &perimeter)
{
	Perimeter = perimeter;
}

// 0x0044B5D0
mcFeIconMenu::mcFeIconMenu(const char *name, int priority) : mcUiIconMenu(name, priority)
{
	OffsetToIconBarY = 0;
	IgnoresMessageMode = false;
}

// 0x0044B710
mcFeCentralMenu::mcFeCentralMenu(const char *name, int priority) : mcUiCentralMenu(name, priority)
{
	IgnoresMessageMode = false;
}

// 0x0044B780
mcFeCentralMenu::~mcFeCentralMenu()
{
}

// 0x0044B7B0
void mcFeCentralMenu::Update()
{
	if (IsActive()) {
		uiRef<uiWidget> colors;
		if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors")) {
			SetTextColors(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::CentralMenuRestOfText, IgnoresMessageMode),
				static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::CentralMenuShadow, IgnoresMessageMode));
			SetCursorColors(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::CentralMenuCursor, IgnoresMessageMode),
				static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::CentralMenuNextToCursor, IgnoresMessageMode),
				static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::CentralMenuSecondNextToCursor, IgnoresMessageMode));
			SetArrowColors(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::CentralMenuArrow, IgnoresMessageMode),
				static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::CentralMenuHighlightedArrow, IgnoresMessageMode));
		}
	}
	mcUiCentralMenu::Update();
}
