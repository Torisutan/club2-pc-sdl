// The file name (raceoptions.c) and the class name are in the exe. The other names are ours.
#ifndef MCFE_RACEOPTIONS_H
#define MCFE_RACEOPTIONS_H

#include "mcfe/hub.h"
#include "mcui/flowcontrol.h"
#include "mcui/group.h"

class mcFeRaceOptionsWidgets;

// What is chosen in the main menu for the race.
struct mcFeRaceSettings {
	mcFeRaceSettings();

	void Read();                                         // from the variables of the menus

	bool Network;                                        // +0x00
	bool Lan;                                            // +0x01
	int RaceType;                                        // +0x04, mcFEHub::ARCADE_CIRCUIT and so on
	int NumPlayers;                                      // +0x08
	int City;                                            // +0x0C
	int Race;                                            // +0x10, or -1 for a race of the editor
	int EditorRace;                                      // +0x14, or -1
};

// The weather, the traffic, the opponents and so on for the next race.
class mcFeRaceOptions : public mcUiGroup {
public:
	mcFeRaceOptions(const char *name, int priority);
	~mcFeRaceOptions();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeRaceOptions"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeRaceOptions", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();
	virtual bool AcceptsInput();

	void UpdateLocks();                                  // which cars can be chosen
	void ResetSettings();                                // the options that belong to the chosen race

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	typedef mcUiFlowControl::SelectionGroup Group;

	enum { StateMenu, StatePassword };

	void UpdateVehicleLocks(datRef<Group> vehicles);
	void UpdateCarLocks(datRef<Group> cars);             // the same code as in mcFeNetCustomSettings
	void SelectFromVariables();                          // every list shows what its uiVariable holds
	void UpdatePerimeter();
	void AddVehicle(int car, const char *name, const char *icon, bool disabled, const char *prefix, datRef<Group> &group);
	void CreateVehicleGroups(int level);
	void CreateGroups(const datRef<mcUiFlowControl> &flowControl);
	void ApplySettings(const mcFeRaceSettings &settings);

	// The groups after some of the others.
	datRef<Group> GetGroupAfterSettings(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterTimeOfDay(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterTraffic(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterPedestrians(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterHeavyFlag(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterTeamMode(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterPlayersPerTeam(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterAIPlayers(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterAICars1(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterPowerUps(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterAIOpponents(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterTimeLimit(const datRef<Group> &group, int selected);

	datRef<mcFeRaceOptionsWidgets> Items;                // +0x60
	mcFeRaceSettings Settings;                           // +0x64
	bool NeedsReset;                                     // +0x7C, the screen has not been open yet
	int State;                                           // +0x80
	int Unknown84;
	int Unknown88;
	int Unknown8C;
	int Unknown90;
	int Unknown94;
};

inline uiRef<mcFeRaceOptions> mcFEHub::GetRaceOptions() const { return Widgets->RaceOptions; }

#endif
