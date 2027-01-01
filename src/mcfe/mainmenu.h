// The file name (mainmenu.c), the class name, UpdateDescriptionTexts, CreateBattleModeGroups, CitySelectSuccessorCallback and
// RaceEditorRacesSuccessorCallback are in the exe. The other names are ours.
#ifndef MCFE_MAINMENU_H
#define MCFE_MAINMENU_H

#include "mcfe/hub.h"
#include "mcgame/const.h"
#include "mcui/flowcontrol.h"
#include "mcui/group.h"

#include <list>

class mcFeBigIcons;
class mcFeCarStats;
class mcFeCentralMenu;
class mcFeController;
class mcFeHeading;
class mcFeIconMenu;
class mcFeKeyboard;
class mcFeMsgBox;
class mcFeVehicle3d;
class mcSirenSound;
class mcUiNavigator;
class sndControl;

// What the player can do on the internet, the values of the variable InternetRole. The names are ours.
enum { INTERNET_LOGIN, INTERNET_LOGOUT, INTERNET_HOST, INTERNET_JOIN, INTERNET_QUICK_MATCH, INTERNET_JOIN_BY_NAME };

class mcFeMainMenuWidgets : public datRefCount {
public:
	typedef mcUiFlowControl::SelectionGroup Group;
	typedef mcUiFlowControl::SelectionOption Option;

	enum { NumCities = 14, NumEditorCities = 3, MaxProfiles = 1 };

	uiRef<mcUiNavigator> Navigator;                      // +0x08
	uiRef<mcFeCentralMenu> Menu;                         // +0x0C
	uiRef<mcFeIconMenu> IconMenu;                        // +0x10
	uiRef<mcFeBigIcons> BigIcons;                        // +0x14
	uiRef<mcFeVehicle3d> Vehicles;                       // +0x18
	uiRef<mcFeCarStats> CarStats;                        // +0x1C
	datRef<mcUiFlowControl> FlowControl;                 // +0x20
	uiRef<uiInput> KeyboardInput;                        // +0x24
	uiRef<mcFeKeyboard> Keyboard;                        // +0x28, for the name of a network game
	uiRef<mcFeHeading> KeyboardHeading;                  // +0x2C
	uiRef<mcFeMsgBox> MissingDeviceMsgBox;               // +0x30
	uiRef<mcFeController> ControllerConfig;              // +0x34
	datRef<Group> MainSelection;                         // +0x38
	datRef<Group> NumberOfPlayers;                       // +0x3C
	datRef<Group> City;                                  // +0x40
	datRef<Group> CareerCars;                            // +0x44
	datRef<Group> Cars;                                  // +0x48, for one player
	datRef<Group> Player1Cars;                           // +0x4C
	datRef<Group> Player2Cars;                           // +0x50
	datRef<Group> BattleModes[NumCities];                // +0x54
	datRef<Group> FlagRaces[NumCities];                  // +0x8C
	datRef<Group> DetonateRaces[NumCities];              // +0xC4
	datRef<Group> RaceOptions;                           // +0xFC, whether there are other options than those of the race
	datRef<Group> Unknown100;
	datRef<Group> Unknown104;
	datRef<Group> Unknown108;
	datRef<Group> Unknown10C;
	datRef<Group> Unknown110[NumEditorCities];
	datRef<Group> Unknown11C[36];
	datRef<Group> SearchFilter;                          // +0x1AC
	datRef<Group> Unknown1B0;
	datRef<Group> Hookmen[NumCities];                    // +0x1B4
	datRef<Group> HookmanRaces[NumCities][mcCityData::MaxHookmen];	// +0x1EC
	datRef<Group> Races[NumCities];                      // +0x454, of the arcade mode
	datRef<Group> RaceTypes[NumCities];                  // +0x48C
	datRef<Group> EditorRaces[NumEditorCities];          // +0x4C4
	datRef<Option> CruiseOptions[NumCities];             // +0x4D0
	std::list< datRef<Option> > OnlineOptions;           // +0x508, these need an open network
	std::list< datRef<Option> > OfflineOptions;          // +0x514, and these a closed one
	datRef<Group> NetworkType;                           // +0x520
	datRef<Group> LANRole;                               // +0x524
	datRef<Group> InternetRole;                          // +0x528, while the player is logged in
	datRef<Group> LoginRole;                             // +0x52C, while he is not
	datRef<Group> NetworkNumberOfPlayers;                // +0x530
	datRef<Group> Options;                               // +0x534
	datRef<Group> Resolution;                            // +0x538
	datRef<Group> EnvironmentMapping;                    // +0x53C
	datRef<Group> Reflections;                           // +0x540
	datRef<Group> Shadows;                               // +0x544
	datRef<Group> FullScreenEffects;                     // +0x548
	datRef<Group> Profile;                               // +0x54C
	datRef<Group> Transmission;                          // +0x550
	datRef<Group> InputDevice;                           // +0x554
	datRef<Group> Vibration[MaxProfiles];                // +0x558
	datRef<Group> CinematicCamera[MaxProfiles];          // +0x55C
	datRef<Group> Mirror[MaxProfiles];                   // +0x560
	datRef<Group> Camera[MaxProfiles];                   // +0x564
	datRef<Group> MapRotation[MaxProfiles];              // +0x568
	datRef<Group> IconTransparency[MaxProfiles];         // +0x56C
	datRef<Group> Speedometer[MaxProfiles];              // +0x570
	datRef<Group> Subtitles;                             // +0x574
	datRef<Group> SfxVolume;                             // +0x578
	datRef<Group> PlayerVehicleVolume;                   // +0x57C
	datRef<Group> VoiceVolume;                           // +0x580
	datRef<Group> MusicVolume;                           // +0x584
	datRef<Group> AudioDriver;                           // +0x588, 0 if there is no choice
};

class mcFeMainMenu : public mcUiGroup {
public:
	typedef mcUiFlowControl::SelectionGroup Group;

	mcFeMainMenu(const char *name, int priority);
	~mcFeMainMenu();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual const char *GetClassName() { return "mcFeMainMenu"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeMainMenu", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();
	virtual bool AcceptsInput();
	virtual bool Unknown44();

	void SelectFromVariables();                          // every list shows what its uiVariable holds
	void UpdateLocks();                                  // which cities and cars can be chosen

	int GetInputDevice() const
	{
		datRef<Group> group = Items->InputDevice;
		return group->GetSelectedItem().Option->Picture;
	}

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

public:
	enum { MaxCars = 32 };

	void ClearPaints();
	int FindBattleMap(const char *race);                 // -1 if there is no picture of it
	bool IsSelectionEnabled();
	void UpdateColors(bool atOnce);
	void UpdateDescriptionTexts();
	void UpdateRaceLocks();
	void UpdateNetworkOptions();
	void SelectAfterLogin();
	void SelectAfterLogout();
	void CreateHookmanGroups(int level, int raceLevel);
	void CreateRaceGroups(int level);
	void CreateBattleModeGroups(int level, int raceLevel);
	void UpdateEditorRaces();
	void AddVehicle(int car, const char *name, const char *icon, bool disabled);
	void StorePaint(int player);
	Group *CreateCityGroup(int level, int pictures);
	void CreateRaceEditorGroups(int level);
	void CreateVehicleGroups(int level);
	void CreateRaceTypeGroups(int level, int hookmanLevel, int raceLevel);
	void ShowControllerConfig();
	void HideControllerConfig();
	// Only these cheats help in a race. The others open cars and races; true if there is one of them.
	void DisableRaceCheats();
	bool EnableCheats();
	bool DisableCheats();
	void MainSelectionChanged(int selection);
	void CreateGroups(const datRef<mcUiFlowControl> &flowControl);

	// The groups after some of the others.
	datRef<Group> GetCarGroup(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterRace(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterProfile(const datRef<Group> &group, int selected);
	datRef<Group> GetRaceTypeGroup(const datRef<Group> &group, int selected);
	datRef<Group> CitySelectSuccessorCallback(const datRef<Group> &group, int selected);
	datRef<Group> RaceEditorRacesSuccessorCallback(const datRef<Group> &group, int selected);
	datRef<Group> GetGroupAfterNetworkType(const datRef<Group> &group, int selected);

	// After another item is selected.
	void TransmissionSelected(const datRef<Group> &group, int selected, int lastSelected);
	void DeviceSelected(const datRef<Group> &group, int selected, int lastSelected);
	void MainSelectionSelecting(const datRef<Group> &group, int selected, int lastSelected);
	void CitySelecting(const datRef<Group> &group, int selected, int lastSelected);
	void GraphicsOptionSelected(const datRef<Group> &group, int selected, int lastSelected);
	void GameplayOptionSelected(const datRef<Group> &group, int selected, int lastSelected);
	void AudioDriverSelected(const datRef<Group> &group, int selected, int lastSelected);
	void VoiceVolumeSelected(const datRef<Group> &group, int selected, int lastSelected);
	void SfxVolumeSelected(const datRef<Group> &group, int selected, int lastSelected);
	void PlayerVehicleVolumeSelected(const datRef<Group> &group, int selected, int lastSelected);
	void MusicVolumeSelected(const datRef<Group> &group, int selected, int lastSelected);
	void NumberOfPlayersSelecting(const datRef<Group> &group, int selected, int lastSelected);
	void MainSelectionSelected(const datRef<Group> &group, int selected, int lastSelected);

	// When the player goes to the group or leaves it.
	void ResolutionEntered(const datRef<Group> &group, bool entered, const datRef<Group> &other);
	void VolumeEntered(const datRef<Group> &group, bool entered, const datRef<Group> &other);
	void OptionEntered(const datRef<Group> &group, bool entered, const datRef<Group> &other);
	void MainSelectionEntered(const datRef<Group> &group, bool entered, const datRef<Group> &other);

	datRef<mcFeMainMenuWidgets> Items;                   // +0x60
	sndControl *PlayerVehicleSound;                      // +0x64, these play when their volume is changed
	sndControl *SfxSound;                                // +0x68
	sndControl *VoiceSound;                              // +0x6C
	sndControl *ColorSound;                              // +0x70
	mcSirenSound *Siren;                                 // +0x74, plays when the audio driver is changed
	bool StartsSiren;                                    // +0x78
	float SirenTime;                                     // +0x7C
	int State;                                           // +0x80
	int RoamRaces[mcFeMainMenuWidgets::NumCities];       // +0x84, by the city, for the arcade mode without a race
	int LastSelection;                                   // +0xBC, of the first group
	bool Visible;                                        // +0xC0
	int Paints[MaxCars];                                 // +0xC4, of each car
	int Player2Paints[MaxCars];                          // +0x144
};

inline uiRef<mcFeMainMenu> mcFEHub::GetMainMenu() const { return Widgets->MainMenu; }

#endif
