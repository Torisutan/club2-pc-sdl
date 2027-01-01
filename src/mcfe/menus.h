// The class name mcFeIconMenu is in the exe. The file name and the other names are ours: mcFeBigIcons and mcFeCentralMenu return the class
// name of their base.
#ifndef MCFE_MENUS_H
#define MCFE_MENUS_H

#include "mcfe/perimeter.h"
#include "mcui/bigicons.h"
#include "mcui/centralmenu.h"
#include "mcui/iconmenu.h"

// The three classes that show the options of a flow control, in the colors of the front end.

class mcFeBigIcons : public mcUiBigIcons {
public:
	mcFeBigIcons(const char *name, int priority);

	virtual void Update();

private:
	enum { StyleRegular, StyleController };
};

class mcFeIconMenu : public mcUiIconMenu {
public:
	mcFeIconMenu(const char *name, int priority);

	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeIconMenu"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeIconMenu", name)) return true; return mcUiIconMenu::IsClass(name); }

	void SetPerimeter(const uiRef<mcFePerimeter> &perimeter);
	void SetIgnoresMessageMode(bool on) { IgnoresMessageMode = on; }

private:
	uiRef<mcFePerimeter> Perimeter;      // +0x14C, the menu moves and fades with its lower bar
	int OffsetToIconBarY;                // +0x150
	bool IgnoresMessageMode;             // +0x154
};

class mcFeCentralMenu : public mcUiCentralMenu {
public:
	mcFeCentralMenu(const char *name, int priority);
	~mcFeCentralMenu();

	virtual void Update();

	void SetIgnoresMessageMode(bool on) { IgnoresMessageMode = on; }

private:
	bool IgnoresMessageMode;             // +0x238
};

#endif
