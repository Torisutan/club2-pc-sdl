// The class name is in the exe. The file name and the other names are ours.
#ifndef MCUI_NAVIGATOR_H
#define MCUI_NAVIGATOR_H

#include "mcui/centralmenu.h"
#include "mcui/flowcontrol.h"
#include "mcui/iconbase.h"
#include "mcui/iconmenu.h"
#include "ui/input.h"
#include "ui/widget.h"

// Moves through the options of a flow control with the keys of an input, and tells the widgets that show them.
class mcUiNavigator : public uiWidget {
public:
	mcUiNavigator(const char *name, const datRef<mcUiFlowControl> &flowControl, const uiRef<mcUiCentralMenu> &menu,
		const uiRef<mcUiIconMenu> &iconMenu = 0, const uiRef<mcUiIconBase> &icons = 0);

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual const char *GetClassName() { return "mcUiNavigator"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiNavigator", name)) return true; return uiWidget::IsClass(name); }

	virtual bool IsIdle(bool repeating);                 // none of the widgets moves

	void Move(int direction, int count);
	void HandleInput();

	void SetMenu(const uiRef<mcUiCentralMenu> &menu);
	void SetIconMenu(const uiRef<mcUiIconMenu> &iconMenu);
	void SetIcons(const uiRef<mcUiIconBase> &icons);
	void SetVehicles(const uiRef<mcUiIconBase> &vehicles);
	void SetFlowControl(const datRef<mcUiFlowControl> &flowControl);
	void SetInput(const uiRef<uiInput> &input);

private:
	uiRef<mcUiCentralMenu> Menu;         // +0x48
	uiRef<mcUiIconMenu> IconMenu;        // +0x4C
	uiRef<mcUiIconBase> Icons;           // +0x50
	uiRef<mcUiIconBase> Vehicles;        // +0x54
	datRef<mcUiFlowControl> FlowControl; // +0x58
	uiRef<uiInput> Input;                // +0x5C
	int LastDirection;                   // +0x60
	bool SkipsDisabled;                  // +0x64, it is on an option that can not be chosen
	int MovesLeft;                       // +0x68, of a move over several groups
};

#endif
