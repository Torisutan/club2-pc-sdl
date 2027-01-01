// The file name (usernames.c) and the class name are in the exe. The other names are ours.
#ifndef MCFE_USERNAMES_H
#define MCFE_USERNAMES_H

#include "mcfe/hub.h"
#include "mcui/group.h"

class mcFeUserNamesWidgets;

// Asks for the name to log in with.
class mcFeUserNames : public mcUiGroup {
public:
	mcFeUserNames(const char *name, int priority);
	~mcFeUserNames();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeUserNames"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeUserNames", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();
	virtual bool Unknown44() { return false; }
	virtual bool AcceptsInput();

	unsigned int GetNameIndex() const { return NameIndex; }

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum { StateKeyboard, StateDone, StateSaving };

	void UpdatePerimeter();

	datRef<mcFeUserNamesWidgets> Items;                  // +0x60
	bool ActivatesKeyboard;                              // +0x64, as soon as the heading stands still
	bool Visible;                                        // +0x65
	unsigned int NameIndex;                              // +0x68, a guess: of the name for mcFeInternet, but nothing sets it
	int State;                                           // +0x6C
};

inline uiRef<mcFeUserNames> mcFEHub::GetUserNames() const { return Widgets->UserNames; }

#endif
