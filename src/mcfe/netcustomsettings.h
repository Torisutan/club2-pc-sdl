// The file name (netcustomsettings.c) and the class name are in the exe. The other names are ours.
#ifndef MCFE_NETCUSTOMSETTINGS_H
#define MCFE_NETCUSTOMSETTINGS_H

#include "mcui/flowcontrol.h"
#include "mcui/group.h"

class mcFeNetCustomSettingsWidgets;

// What kind of network game the player looks for. Every list also has an item for any kind.
class mcFeNetCustomSettings : public mcUiGroup {
public:
	mcFeNetCustomSettings(const char *name, int priority);
	~mcFeNetCustomSettings();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeNetCustomSettings"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeNetCustomSettings", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool AcceptsInput();

	void SelectFromVariables();                          // every list shows what its uiVariable holds

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	typedef mcUiFlowControl::SelectionGroup Group;

	void CreateGroups(const datRef<mcUiFlowControl> &flowControl);
	void CreateRaceGroup(datRef<Group> &group, int city, int hookman, int level, int pictures);
	void UpdatePerimeter();
	void UpdateLocks();                                  // which cities and cars can be chosen
	void UpdateCarLocks(datRef<Group> cars);

	// The groups after some of the others.
	datRef<Group> GetGroupAfterRaceType(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterHookman(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterTimeOfDay(const datRef<Group> &group, int selected);

	datRef<mcFeNetCustomSettingsWidgets> Items;          // +0x60
};

#endif
