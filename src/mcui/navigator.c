// The file name is ours.
#include "mcui/navigator.h"


// 0x00459D90
void mcUiNavigator::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	uiWidget::HandleEvent(sender, event, data);
}

// 0x00459DA0
bool mcUiNavigator::IsIdle(bool repeating)
{
	return ((!SkipsDisabled && !MovesLeft) || repeating == true) && (!Menu || Menu->IsIdle()) && (!IconMenu || IconMenu->IsIdle()) && (!Icons || Icons->IsIdle()) && (!Vehicles || Vehicles->IsIdle());
}

// 0x00459E10
void mcUiNavigator::Move(int direction, int count)
{
	if (IsIdle(true)) {
		datRef<mcUiFlowControl::SelectionGroup> group;
		int depth, selected;
		// One group at a time.
		int step = direction == mcUiFlowControl::Previous || direction == mcUiFlowControl::Next ? 1 : count;
		if (FlowControl->GetTarget(direction, step, group, depth, selected)) {
			if (direction == mcUiFlowControl::Previous || direction == mcUiFlowControl::Next)
				MovesLeft = count - 1;
			FlowControl->Move(direction, step);
			if (Menu)
				Menu->Move(direction, FlowControl->LastPath, FlowControl->CurrentPath);
			if (IconMenu)
				IconMenu->Move(direction, FlowControl->LastPath, FlowControl->CurrentPath);
			if (Icons)
				Icons->Move(direction, FlowControl->LastPath, FlowControl->CurrentPath);
			if (Vehicles)
				Vehicles->Move(direction, FlowControl->LastPath, FlowControl->CurrentPath);
		} else if (Menu) {
			Menu->Move(direction, FlowControl->CurrentPath, FlowControl->CurrentPath);
		}
		LastDirection = direction;
	}
}

// 0x00459F10
void mcUiNavigator::HandleInput()
{
	if (IsActive() && Input && Input->IsActive() && IsIdle(false) && !SkipsDisabled) {
		bool idle = true;
		if (IconMenu) {
			int count = IconMenu->GetInput();
			if (count < 0)
				Move(mcUiFlowControl::Previous, -count);
			else if (count > 0)
				Move(mcUiFlowControl::Next, count);
			idle = count == 0;
		}
		if (!idle)
			return;
		if (Menu) {
			int direction;
			int count = Menu->GetInput(direction);
			if (count) {
				Move(direction, count);
				return;
			}
		}
		if (Input->IsKeyDown(6)) {
			Move(mcUiFlowControl::Previous, 1);
		} else if (Input->IsKeyDown(7)) {
			Move(mcUiFlowControl::Next, 1);
		} else if (Input->IsKeyDown(4)) {
			Move(mcUiFlowControl::Back, 1);
		} else if (Input->IsKeyDown(5)) {
			Move(mcUiFlowControl::Forward, 1);
		} else if (Input->IsKeyDown(8)) {
			datRef<mcUiFlowControl::SelectionGroup> group;
			datRef<mcUiFlowControl::SelectionOption> option;
			group = FlowControl->CurrentGroup;
			option = group->GetSelectedItem().Option;
			if (option->Action)
				option->CallAction(group, group->Selected);
		}
	}
}

// 0x0045A0B0
void mcUiNavigator::SetMenu(const uiRef<mcUiCentralMenu> &menu)
{
	Menu = menu;
}

// 0x0045A0E0
void mcUiNavigator::SetIconMenu(const uiRef<mcUiIconMenu> &iconMenu)
{
	IconMenu = iconMenu;
}

// 0x0045A110
void mcUiNavigator::SetIcons(const uiRef<mcUiIconBase> &icons)
{
	Icons = icons;
}

// 0x0045A140
void mcUiNavigator::SetVehicles(const uiRef<mcUiIconBase> &vehicles)
{
	Vehicles = vehicles;
}

// 0x0045A170
void mcUiNavigator::SetFlowControl(const datRef<mcUiFlowControl> &flowControl)
{
	FlowControl = flowControl;
}

// 0x0045A1A0
void mcUiNavigator::SetInput(const uiRef<uiInput> &input)
{
	Input = input;
}

// 0x0045A1D0
void mcUiNavigator::Update()
{
	uiWidget::Update();
	mcUiFlowControl::Path *path = FlowControl->CurrentPath;
	if (path->Groups[path->Depth]->GetItem(path->Selected[path->Depth]).Option->Disabled) {
		SkipsDisabled = true;
		Move(LastDirection, 1);
	} else {
		SkipsDisabled = false;
		if (MovesLeft)
			Move(LastDirection, MovesLeft);
		else
			HandleInput();
	}
}

// 0x0045A230
mcUiNavigator::mcUiNavigator(const char *name, const datRef<mcUiFlowControl> &flowControl, const uiRef<mcUiCentralMenu> &menu,
	const uiRef<mcUiIconMenu> &iconMenu, const uiRef<mcUiIconBase> &icons) : uiWidget(name, 0, true, true)
{
	LastDirection = mcUiFlowControl::Previous;
	SkipsDisabled = false;
	MovesLeft = 0;
	SetFileFromMaster(false);
	AddToMaster(10000);
	SetMenu(menu);
	SetIconMenu(iconMenu);
	SetIcons(icons);
	SetFlowControl(flowControl);
}
