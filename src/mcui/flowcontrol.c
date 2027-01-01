// The file name is in the exe, next to the allocations.
#include <new>
#include "mcui/flowcontrol.h"
#include "core/new.h"
#include "core/output.h"
#include "data/string.h"
#include "data/unicode.h"
#include "gfx/texture.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "ui/base.h"

#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

// 0x0044BD20
mcUiFlowControl::mcUiFlowControl() : CurrentPath(0), LastPath(0), Depth(0)
{
#line 19
	CurrentPath = NEW Path;
	LastPath = NEW Path;
}

// 0x0044BF60
mcUiFlowControl::~mcUiFlowControl()
{
	delete CurrentPath;
	delete LastPath;
}

// 0x0044BDC0
void mcUiFlowControl::SetFirstGroup(datRef<SelectionGroup> group)
{
	FirstGroup = group;
	Depth = 0;
	CurrentGroup = group;
}

// 0x0044CAE0
void mcUiFlowControl::Reset()
{
	CurrentGroup = FirstGroup;
	Depth = 0;
	CurrentGroup->SkipDisabled();
	SkipDisabledAfter(FirstGroup);
	UpdatePath(CurrentPath);
}

// 0x0044C650
void mcUiFlowControl::SkipDisabledAfter(const datRef<SelectionGroup> &group)
{
	if (group->GetSelectedItem().Option->Disabled == true)
		return;
	SelectionGroup *next = group->GetNextGroup();
	while (next) {
		next->SkipDisabled();
		next->UpdateVariable();
		next = next->GetNextGroup();
	}
}

// 0x0044C6C0
bool mcUiFlowControl::GetTarget(int direction, int count, datRef<SelectionGroup> &group, int &depth, int &selected)
{
	bool moved = false;
	depth = Depth;
	group = CurrentGroup;
	selected = group->Selected;
	for (int i = 0; i < count; i++) {
		switch (direction) {
		case Back:
			if (--depth < 0) {
				group = FirstGroup;
				depth = 0;
				while (group->GetNextGroup()) {
					group = group->GetNextGroup();
					depth++;
				}
			} else {
				int j = 0;
				group = FirstGroup;
				while (j != depth) {
					group = group->GetNextGroup();
					j++;
				}
			}
			selected = group->Selected;
			moved = true;
			break;
		case Forward:
			if (CurrentGroup->GetNextGroup()) {
				group = group->GetNextGroup();
				depth++;
			} else {
				group = FirstGroup;
				depth = 0;
			}
			selected = group->Selected;
			moved = true;
			break;
		case Previous:
			if (group->GetCount() > 1) {
				if (--selected < 0)
					selected = group->GetCount() - 1;
				moved = true;
			}
			break;
		case Next:
			if (group->GetCount() > 1) {
				if (++selected >= group->GetCount())
					selected = 0;
				moved = true;
			}
			break;
		}
	}
	return moved;
}

// 0x0044CE30
void mcUiFlowControl::Move(int direction, int count)
{
	datRef<SelectionGroup> last;
	int lastSelected = -1;
	last = CurrentGroup;
	if (last)
		lastSelected = last->Selected;
	int selected;
	GetTarget(direction, count, CurrentGroup, Depth, selected);
	CurrentGroup->Select(selected);
	if (last == CurrentGroup && lastSelected != selected) {
		SelectionGroup::SelectMethod method;
		datBase *object;
		CurrentGroup->GetSelectingMethod(method, object);
		if (method && object)
			(object->*method)(CurrentGroup, selected, lastSelected);
	}
	SkipDisabledAfter(CurrentGroup);
	Path *path = CurrentPath;
	CurrentPath = LastPath;
	LastPath = path;
	UpdatePath(CurrentPath);
	UpdateVariables(false);
	if (last != CurrentGroup) {
		SelectionGroup::EnterMethod method;
		datBase *object;
		last->GetEnterMethod(method, object);
		if (method && object)
			(object->*method)(last, false, CurrentGroup);
		CurrentGroup->GetEnterMethod(method, object);
		if (method && object)
			(object->*method)(CurrentGroup, true, last);
	} else if (lastSelected != selected) {
		SelectionGroup::SelectMethod method;
		datBase *object;
		CurrentGroup->GetSelectedMethod(method, object);
		if (method && object)
			(object->*method)(CurrentGroup, selected, lastSelected);
	}
}

// 0x0044C9B0
void mcUiFlowControl::UpdatePath(Path *path)
{
	int count = 0;
	for (datRef<SelectionGroup> group = FirstGroup; group; count++) {
		path->Groups[count] = group;
		path->Selected[count] = group->Selected;
		group = group->GetNextGroup();
	}
	path->Count = count;
	path->Depth = Depth;
}

// 0x0044CAA0
void mcUiFlowControl::UpdateVariables(bool updatePath)
{
	if (updatePath)
		UpdatePath(CurrentPath);
	for (int i = 0; i < CurrentPath->Count; i++)
		CurrentPath->Groups[i]->UpdateVariable();
}

// 0x0044BE20
mcUiFlowControl::SelectionOption::SelectionOption(const char *text) : OwnsText(false), Text(0), HelpText(0), Icon(0), HasValue(true), Value(-1),
	StringValue(0), Picture(-1), Disabled(false), Action(0), ActionObject(0)
{
	if (text)
		SetTextFromStringtable(text);
}

// 0x0044B8F0
mcUiFlowControl::SelectionOption::~SelectionOption()
{
	if (Icon)
		gfxReleaseTexture(Icon);
	if (OwnsText)
		delete[] Text;
}

// 0x0044B930
void mcUiFlowControl::SelectionOption::SetText(const wchar_t *text, bool copy)
{
	if (OwnsText)
		delete[] Text;
	if (copy) {
		Text = WStringDuplicate(text);
		OwnsText = true;
	} else {
		Text = text;
		OwnsText = false;
	}
}

// 0x0044BC20
void mcUiFlowControl::SelectionOption::SetTextFromStringtable(const char *identifier)
{
	SetText(STRINGTABLE.Get(identifier)->GetText(), false);
}

// 0x0044B980
void mcUiFlowControl::SelectionOption::SetHelpTextFromStringtable(const char *identifier)
{
	if (identifier && *identifier)
		HelpText = STRINGTABLE.Get(identifier)->Text;
	else
		HelpText = 0;
}

// 0x0044B9B0
const wchar_t *mcUiFlowControl::SelectionOption::GetHelpText()
{
	return HelpText;
}

// The PC has icons of its own.
// 0x0044B9C0
void mcUiFlowControl::SelectionOption::SetIcon(const char *name)
{
	if (Icon)
		gfxReleaseTexture(Icon);
	char pcName[256];
	if (!strstr(name, "ui_icon")) {
		strncpy(pcName, name, sizeof(pcName));
	} else {
		strcpy(pcName, "ui_pc");
		strcat(pcName, name + 2);
	}
	Icon = gfxGetTexture(pcName, false, false);
}

// 0x0044BA70
void mcUiFlowControl::SelectionOption::SetValue(int value)
{
	Value = value;
	HasValue = true;
}

// 0x004B2AD0
const wchar_t *mcUiFlowControl::SelectionOption::GetText()
{
	return Text;
}

// 0x004B28C0
void mcUiFlowControl::SelectionOption::SetPicture(int picture)
{
	Picture = picture;
}

// 0x0044BA80
void mcUiFlowControl::SelectionOption::CallAction(const datRef<SelectionGroup> &group, int selected)
{
	(ActionObject->*Action)(group, selected);
}

// 0x0044CFF0
mcUiFlowControl::SelectionGroup::SelectionGroup(int level, int pictures, const char *helpText) : Level(level), Pictures(pictures), Selected(0),
	GetNext(0), NextObject(0), Entered(0), EnteredObject(0), ItemSelected(0), ItemSelectedObject(0), ItemSelecting(0), ItemSelectingObject(0),
	HelpText(0), FastArrows(false)
{
	if (helpText)
		SetHelpText(helpText);
}

// 0x0044C030
mcUiFlowControl::SelectionGroup::Item &mcUiFlowControl::SelectionGroup::GetItem(int index)
{
	return Items[index];
}

// 0x0044C050
mcUiFlowControl::SelectionGroup::Item &mcUiFlowControl::SelectionGroup::GetSelectedItem()
{
	return Items[Selected];
}

// 0x0044C040
int mcUiFlowControl::SelectionGroup::GetSelectedValue()
{
	return Items[Selected].Option->Value;
}

// 0x0044C230
const wchar_t *mcUiFlowControl::SelectionGroup::GetHelpText()
{
	if (GetSelectedItem().Option->GetHelpText())
		return GetSelectedItem().Option->GetHelpText();
	return HelpText;
}

// 0x0044C060
datRef<mcUiFlowControl::SelectionOption> mcUiFlowControl::SelectionGroup::FindOption(int value)
{
	for (int i = 0; i < GetCount(); i++) {
		if (Items[i].Option->HasValue && Items[i].Option->Value == value)
			return Items[i].Option;
	}
	return 0;
}

// 0x0044BFF0
datRef<mcUiFlowControl::SelectionGroup> mcUiFlowControl::SelectionGroup::GetDefaultNextGroup(int index)
{
	if (Items[index].Group)
		return Items[index].Group;
	return Next;
}

// 0x0044C330
datRef<mcUiFlowControl::SelectionGroup> mcUiFlowControl::SelectionGroup::GetNextGroup(int index)
{
	if (Items[index].GetNext)
		return (Items[index].NextObject->*Items[index].GetNext)(this, index);
	if (GetNext)
		return (NextObject->*GetNext)(this, index);
	return GetDefaultNextGroup(index);
}

// 0x0044C600
datRef<mcUiFlowControl::SelectionGroup> mcUiFlowControl::SelectionGroup::GetNextGroup()
{
	return GetNextGroup(Selected);
}

// 0x0044BE70
void mcUiFlowControl::SelectionGroup::SetNext(datRef<SelectionGroup> next)
{
	Next = next;
}

// 0x0044BA90
void mcUiFlowControl::SelectionGroup::SetNextMethod(NextMethod method, datBase *object)
{
	GetNext = method;
	NextObject = object;
}

// 0x0044BAB0
void mcUiFlowControl::SelectionGroup::SetEnterMethod(EnterMethod method, datBase *object)
{
	Entered = method;
	EnteredObject = object;
}

// 0x0044BAD0
void mcUiFlowControl::SelectionGroup::GetEnterMethod(EnterMethod &method, datBase *&object)
{
	method = Entered;
	object = EnteredObject;
}

// 0x0044BAF0
void mcUiFlowControl::SelectionGroup::SetSelectedMethod(SelectMethod method, datBase *object)
{
	ItemSelected = method;
	ItemSelectedObject = object;
}

// 0x0044BB10
void mcUiFlowControl::SelectionGroup::GetSelectedMethod(SelectMethod &method, datBase *&object)
{
	method = ItemSelected;
	object = ItemSelectedObject;
}

// 0x0044BB30
void mcUiFlowControl::SelectionGroup::SetSelectingMethod(SelectMethod method, datBase *object)
{
	ItemSelecting = method;
	ItemSelectingObject = object;
}

// 0x0044BB50
void mcUiFlowControl::SelectionGroup::GetSelectingMethod(SelectMethod &method, datBase *&object)
{
	method = ItemSelecting;
	object = ItemSelectingObject;
}

// 0x0044BB70
void mcUiFlowControl::SelectionGroup::SetHelpText(const char *identifier)
{
	if (identifier && *identifier)
		HelpText = STRINGTABLE.Get(identifier)->Text;
	else
		HelpText = 0;
}

// 0x0044C110
void mcUiFlowControl::SelectionGroup::SelectValue(int value)
{
	for (int i = 0; i < GetCount(); i++) {
		if (Items[i].Option->Value == value) {
			Selected = i;
			break;
		}
	}
}

// 0x0044C150
void mcUiFlowControl::SelectionGroup::SelectValue(const char *value)
{
	for (int i = 0; i < GetCount(); i++) {
		if (Items[i].Option->StringValue && !strcmp(Items[i].Option->StringValue, value)) {
			Selected = i;
			break;
		}
	}
}

// 0x0044C410
void mcUiFlowControl::SelectionGroup::Select(int index)
{
	Selected = index;
	UpdateVariable();
}

// 0x0044C4D0
void mcUiFlowControl::SelectionGroup::SkipDisabled()
{
	int index = Selected;
	while (GetItem(index).Option->Disabled == true) {
		if (++index == GetCount())
			index = 0;
	}
	if (index != Selected)
		Select(index);
}

// 0x0044C420
void mcUiFlowControl::SelectionGroup::SetVariable(const uiRef<uiWidget> &variable, bool select)
{
	Variable = static_cast<uiVariable *>((uiWidget *)variable);
	if (select)
		SetSelectedItemAccordingToVariable();
}

// 0x0044C460
void mcUiFlowControl::SelectionGroup::SetVariable(const char *name, bool select)
{
	uiRef<uiWidget> variable;
	uiBase::Get()->Find(name, variable, "uiVariable");
	SetVariable(variable, select);
}

// 0x0044C1D0
void mcUiFlowControl::SelectionGroup::SetSelectedItemAccordingToVariable()
{
	if (Variable) {
		switch (Variable->GetType()) {
		case uiVariable::Integer:
			SelectValue(Variable->GetInteger());
			break;
		case uiVariable::String:
			SelectValue(Variable->GetString());
			break;
		default:
			Errorf("mcUiFlowControl::SelectionGroup::SetSelectedItemAccordingToVariable: Variable (%s) is of unsupported type: %d.",
				Variable->GetName(), Variable->GetType());
			break;
		}
	}
}

// 0x0044C0D0
void mcUiFlowControl::SelectionGroup::UpdateVariable()
{
	if (Variable) {
		if (GetSelectedItem().Option->HasValue)
			Variable->SetInteger(GetSelectedItem().Option->Value);
		else
			Variable->SetString(GetSelectedItem().Option->StringValue);
	}
}

// 0x0044D0F0
void mcUiFlowControl::SelectionGroup::AddOption(datRef<SelectionOption> option, datRef<SelectionGroup> group)
{
	Items.push_back(Item(option, group));
}

// 0x0044D170
void mcUiFlowControl::SelectionGroup::AddOption(datRef<SelectionOption> option, NextMethod method, datBase *object)
{
	Items.push_back(Item(option, 0));
	Items.back().GetNext = method;
	Items.back().NextObject = object;
}

// 0x0044D1F0
mcUiFlowControl::SelectionGroup::Item &mcUiFlowControl::SelectionGroup::AddOption(const char *text, const char *icon, int value,
	datRef<SelectionGroup> group, int picture, bool help)
{
	datRef<SelectionOption> option;
#line 603
	option = NEW SelectionOption(text);
	if (icon)
		option->SetIcon(icon);
	option->SetValue(value);
	option->SetPicture(picture);
	char helpText[100];
	formatf(helpText, sizeof(helpText), "%s_Help", text);
	if (help && STRINGTABLE.Exists(helpText))
		option->SetHelpTextFromStringtable(helpText);
	AddOption(option, group);
	return Items.back();
}

// 0x0044D300
mcUiFlowControl::SelectionGroup::Item &mcUiFlowControl::SelectionGroup::AddOption(const wchar_t *text, const char *icon, int value,
	datRef<SelectionGroup> group, int picture, const char *help)
{
	datRef<SelectionOption> option;
#line 639
	option = NEW SelectionOption(0);
	option->SetText(text, true);
	if (icon)
		option->SetIcon(icon);
	option->SetValue(value);
	option->SetPicture(picture);
	if (help) {
		char helpText[100];
		formatf(helpText, sizeof(helpText), "%s_Help", help);
		if (STRINGTABLE.Exists(helpText))
			option->SetHelpTextFromStringtable(helpText);
	}
	AddOption(option, group);
	return Items.back();
}
