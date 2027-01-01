// mcFeColors is in the exe, and so are the names of the colors, which are those of the tuning file. The other names are ours.
#ifndef MCFE_COLORS_H
#define MCFE_COLORS_H

#include "ui/widget.h"
#include "vector/vector4.h"

// The colors of the front end. They change from one set to the other as the player goes through the menus. In the message mode, which is
// on while a message covers the screen, everything else is darker.
class mcFeColors : public uiWidget {
public:
	enum Color {
		Background, WindowBorder, TitleUpperLeft, TitleUpperRight, TitleLowerLeft, TitleLowerRight,
		Perimeter, PerimeterBars, PerimeterGlow, PerimeterButtonTexts,
		Smoke, SmokeBackground,
		CentralMenuRestOfText, CentralMenuCursor, CentralMenuNextToCursor, CentralMenuSecondNextToCursor, CentralMenuShadow,
		CentralMenuArrow, CentralMenuHighlightedArrow, CentralMenuMessageModeMultiplier,
		IconMenuRegular, IconMenuCursor, IconMenuMessageModeMultiplier,
		ListMenuRegular, ListMenuCursor, ListMenuMessageModeMultiplier,
		BigIconsRegular, BigIconsController, BigIconsMessageModeMultiplier,
		MessageTextRegular, MessageTextShadow, MessageBoxTextRegular, MessageBoxTextShadow,
		VehicleAmbient, VehicleLight0, VehicleLight1, VehicleLight2, VehicleSmoke,
		HeadingTextRegular, HeadingTextShadow, HeadingMessageModeMultiplier,
		KeyboardKey, KeyboardChar, KeyboardSelected, KeyboardMessageModeMultiplier,
		GenericMessageModeMultiplier,
		ColorCount
	};
	enum Set { Career, CareerHard, Arcade, Network, RaceEditor, Options, SetCount };

	mcFeColors(const char *name, int priority);
	~mcFeColors();

	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeColors"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeColors", name)) return true; return uiWidget::IsClass(name); }

	void SetColors(int set, bool animate);
	void SetMessageMode(bool on, bool animate);          // counts how often it was turned on
	bool IsMessageModeChanging();
	Vector4 GetColor(int color, bool ignoreMessageMode);

private:
	Vector4 Colors[SetCount][ColorCount];                // +0x48, of the tuning file
	Vector4 CurrentColors[ColorCount];                   // +0x1188
	Vector4 LastColors[ColorCount];                      // +0x1468
	int CurrentSet;                                      // +0x1748
	float ColorTransitionDuration;                       // +0x174C
	float ColorTransitionEnd;                            // +0x1750
	float MsgModeTransitionDuration;                     // +0x1754
	float MsgModeTransitionEnd;                          // +0x1758
	float MessageMode;                                   // +0x175C, 0 to 1
	int MessageModeCount;                                // +0x1760
};

#endif
