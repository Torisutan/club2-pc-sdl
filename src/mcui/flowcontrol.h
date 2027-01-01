// The file name (flowcontrol.c), mcUiFlowControl::SelectionGroup and its method SetSelectedItemAccordingToVariable are in the exe.
// SelectionOption and the names of its methods that set something are from mc2hook, mc2hook/age/ui/flowctrl.h (MIT). The other names are ours.
#ifndef MCUI_FLOWCONTROL_H
#define MCUI_FLOWCONTROL_H

#include "data/base.h"
#include "data/refcount.h"
#include "ui/variable.h"

#include <vector>
#include <wchar.h>

class gfxTexture;

// Menus that lead to each other. The groups from the first one on, through what is selected in each, are the path. The player is in
// one of them, the current group.
class mcUiFlowControl : public datRefCount {
public:
	class SelectionGroup;

	// What can be chosen in a group.
	class SelectionOption : public datRefCount {
	public:
		// A method that is called for the extra key, with the group and its selected item.
		typedef void (datBase::*ActionMethod)(const datRef<SelectionGroup> &group, int selected);

		SelectionOption(const char *text);
		~SelectionOption();

		void SetText(const wchar_t *text, bool copy);
		void SetTextFromStringtable(const char *identifier);
		void SetHelpTextFromStringtable(const char *identifier);
		const wchar_t *GetHelpText();
		const wchar_t *GetText();
		void SetIcon(const char *name);
		void SetValue(int value);
		void SetPicture(int picture);
		void CallAction(const datRef<SelectionGroup> &group, int selected);

		bool OwnsText;                                       // +0x08
		const wchar_t *Text;                                 // +0x0C
		const wchar_t *HelpText;                             // +0x10
		gfxTexture *Icon;                                    // +0x14
		bool HasValue;                                       // +0x18, or else it has a StringValue
		int Value;                                           // +0x1C
		const char *StringValue;                             // +0x20
		int Picture;                                         // +0x24, the number of the one for this option among those of the group
		bool Disabled;                                       // +0x28
		ActionMethod Action;                                 // +0x2C
		datBase *ActionObject;                               // +0x30
	};

	// A menu. If it has a variable, that gets the value of the selected option.
	class SelectionGroup : public datRefCount {
	public:
		// A method that returns the group after this one.
		typedef datRef<SelectionGroup> (datBase::*NextMethod)(const datRef<SelectionGroup> &group, int selected);
		// Called for the group that is left, and then for the one that is entered. other is the other one of the two.
		typedef void (datBase::*EnterMethod)(const datRef<SelectionGroup> &group, bool entered, const datRef<SelectionGroup> &other);
		typedef void (datBase::*SelectMethod)(const datRef<SelectionGroup> &group, int selected, int lastSelected);

		// An option, and where it leads to: a group, or what a method returns, or else the next group of the whole menu.
		struct Item {
			Item(datRef<SelectionOption> option, datRef<SelectionGroup> group) : Option(option), Group(group), GetNext(0), NextObject(0) {}

			datRef<SelectionOption> Option;                  // +0x00
			datRef<SelectionGroup> Group;                    // +0x04
			NextMethod GetNext;                              // +0x08
			datBase *NextObject;                             // +0x0C
		};

		SelectionGroup(int level, int pictures, const char *helpText = 0);

		int GetCount() const { return Items.size(); }
		Item &GetItem(int index);
		Item &GetSelectedItem();
		int GetSelectedValue();
		const wchar_t *GetHelpText();
		datRef<SelectionOption> FindOption(int value);
		datRef<SelectionGroup> GetNextGroup();
		datRef<SelectionGroup> GetNextGroup(int index);
		datRef<SelectionGroup> GetDefaultNextGroup(int index);	// without the methods

		void AddOption(datRef<SelectionOption> option, datRef<SelectionGroup> group);
		void AddOption(datRef<SelectionOption> option, NextMethod method, datBase *object);
		// These copy the text, which is one of the string table if it is not wide. help: also takes the text with "_Help" after its name.
		Item &AddOption(const char *text, const char *icon, int value, datRef<SelectionGroup> group, int picture, bool help);
		Item &AddOption(const wchar_t *text, const char *icon, int value, datRef<SelectionGroup> group, int picture, const char *help);
		void SetNext(datRef<SelectionGroup> next);
		void SetNextMethod(NextMethod method, datBase *object);	// in place of Next
		void SetEnterMethod(EnterMethod method, datBase *object);
		void GetEnterMethod(EnterMethod &method, datBase *&object);
		void SetSelectedMethod(SelectMethod method, datBase *object);	// after another item is selected
		void GetSelectedMethod(SelectMethod &method, datBase *&object);
		void SetSelectingMethod(SelectMethod method, datBase *object);	// before the path follows
		void GetSelectingMethod(SelectMethod &method, datBase *&object);
		void SetHelpText(const char *identifier);

		void SelectValue(int value);
		void SelectValue(const char *value);
		void Select(int index);
		void SkipDisabled();                                 // goes on to the next option that can be chosen
		void SetVariable(const uiRef<uiWidget> &variable, bool select);	// select: takes the selected item from it
		void SetVariable(const char *name, bool select);
		void SetSelectedItemAccordingToVariable();
		void UpdateVariable();

		int Level;                                           // +0x08: 200, 300, 400... The menu indents a line with a higher one
		int Pictures;                                        // +0x0C, the number of the set of pictures, or -1
		int Selected;                                        // +0x10
		std::vector<Item> Items;                             // +0x14
		datRef<SelectionGroup> Next;                         // +0x24
		NextMethod GetNext;                                  // +0x28
		datBase *NextObject;                                 // +0x2C
		EnterMethod Entered;                                 // +0x30
		datBase *EnteredObject;                              // +0x34
		SelectMethod ItemSelected;                           // +0x38
		datBase *ItemSelectedObject;                         // +0x3C
		SelectMethod ItemSelecting;                          // +0x40
		datBase *ItemSelectingObject;                        // +0x44
		uiRef<uiVariable> Variable;                          // +0x48
		const wchar_t *HelpText;                             // +0x4C, for the options that have none
		bool FastArrows;                                     // +0x50, the arrows of the menu beside it pulse faster
	};

	// The groups from the first one on, and what was selected in them.
	struct Path {
		enum { MaxGroups = 12 };

		Path() { Count = 0; Depth = -1; }

		datRef<SelectionGroup> Groups[MaxGroups];            // +0x00
		int Selected[MaxGroups];                             // +0x30
		int Count;                                           // +0x60
		int Depth;                                           // +0x64, of the current group
	};

	enum Direction { Back, Forward, Previous, Next };

	mcUiFlowControl();
	~mcUiFlowControl();

	void SetFirstGroup(datRef<SelectionGroup> group);
	void Reset();                                            // goes back to the first group
	// Where a move would lead to. Returns whether it leads anywhere.
	bool GetTarget(int direction, int count, datRef<SelectionGroup> &group, int &depth, int &selected);
	void Move(int direction, int count);
	void UpdateVariables(bool updatePath);
	void SkipDisabledAfter(const datRef<SelectionGroup> &group);

	Path *CurrentPath;                                       // +0x08
	Path *LastPath;                                          // +0x0C, before the last move
	datRef<SelectionGroup> FirstGroup;                       // +0x10
	datRef<SelectionGroup> CurrentGroup;                     // +0x14
	int Depth;                                               // +0x18

private:
	void UpdatePath(Path *path);
};

#endif
