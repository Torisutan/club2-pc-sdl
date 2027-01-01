// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/raceoptions.h"
#include "mcfe/heading.h"
#include "mcfe/helppopup.h"
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcfe/keyboard.h"
#include "mcfe/mainmenu.h"
#include "mcfe/menus.h"
#include "mcfe/names.h"
#include "mcfe/vehicle3d.h"
#include "core/output.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/progressmanager.h"
#include "mcraceed/raceeditor.h"
#include "mcui/navigator.h"
#include "text/stringtable.h"
#include "data/unicode.h"
#include "ui/base.h"


// #line gives an allocation its original line number, which the exe holds.

// Values of the variables. The names are ours.
enum { ENTRY_PUBLIC = 1, ENTRY_PRIVATE = 2 };
enum { TEAM_MODE_MELEE, TEAM_MODE_COOPERATIVE, TEAM_MODE_OPPOSING, TEAM_MODE_UNBALANCED };

// The sets of pictures, by the numbers of the big icons. The names are ours.
enum {
	PicturesCars = 2,
	PicturesAllowedCars = 23,
	PicturesEntryType = 25,
	PicturesSettings = 30,
	PicturesTimeOfDay = 31,
	PicturesWeather = 32,
	PicturesTraffic = 33,
	PicturesPedestrians = 34,
	PicturesCops = 35,
	PicturesPowerUps = 36,
	PicturesAIOpponents = 37,
	PicturesAIPlayers = 38,
	PicturesPlayersPerTeam = 39,
	PicturesHeavyFlag = 40,
	PicturesTeamMode = 41,
	PicturesCaptureLimit = 42,
	PicturesTimeLimit = 43
};

class mcFeRaceOptionsWidgets : public datRefCount {
public:
	typedef mcUiFlowControl::SelectionGroup Group;

	uiRef<mcUiNavigator> Navigator;                      // +0x08
	uiRef<mcFeCentralMenu> Menu;                         // +0x0C
	uiRef<mcFeIconMenu> IconMenu;                        // +0x10
	uiRef<mcFeBigIcons> BigIcons;                        // +0x14
	uiRef<mcFeVehicle3d> Vehicles;                       // +0x18
	datRef<mcUiFlowControl> FlowControl;                 // +0x1C
	uiRef<uiInput> KeyboardInput;                        // +0x20
	uiRef<mcFeKeyboard> Keyboard;                        // +0x24, for the password of a network game
	uiRef<mcFeHeading> PasswordHeading;                  // +0x28
	datRef<Group> Settings;                              // +0x2C, the general ones or those of a battle
	datRef<Group> EntryType;                             // +0x30
	datRef<Group> TimeOfDay;                             // +0x34
	datRef<Group> Weather;                               // +0x38
	datRef<Group> Traffic;                               // +0x3C
	datRef<Group> Pedestrians;                           // +0x40
	datRef<Group> Cops;                                  // +0x44
	datRef<Group> PowerUps;                              // +0x48
	datRef<Group> AIOpponents;                           // +0x4C, whether there are any
	datRef<Group> HeavyFlag;                             // +0x50, for the capture the flag race
	datRef<Group> HeavyDetonator;                        // +0x54, for the detonate race
	datRef<Group> TeamMode;                              // +0x58
	datRef<Group> SplitScreenTeamMode;                   // +0x5C, for two players
	datRef<Group> NetworkTeamMode;                       // +0x60
	datRef<Group> PlayersPerTeam;                        // +0x64
	datRef<Group> AIPlayers;                             // +0x68
	datRef<Group> TeamACars;                             // +0x6C
	datRef<Group> TeamBCars;                             // +0x70
	datRef<Group> AICars1;                               // +0x74
	datRef<Group> AICars2;                               // +0x78
	datRef<Group> CaptureLimit;                          // +0x7C
	datRef<Group> TimeLimit;                             // +0x80
	datRef<Group> AllowedCars;                           // +0x84, in a network game
};

// 0x00431CB0
mcFeRaceSettings::mcFeRaceSettings()
{
	Network = false;
	Lan = false;
	RaceType = mcFEHub::ARCADE_ROAM;
	NumPlayers = 1;
	City = 0;
	Race = -1;
	EditorRace = -1;
}

// 0x0042F230, the same code as in other screens
void mcFeRaceOptions::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
}

// 0x00431CE0
mcFeRaceOptions::mcFeRaceOptions(const char *name, int priority) : mcUiGroup(name, priority, 0)
{
	Unknown84 = -1;
	Unknown88 = -1;
	Unknown8C = -1;
	Unknown90 = -1;
	NeedsReset = true;
	Unknown94 = 0;
}

// 0x00431DC0
void mcFeRaceOptions::Hide()
{
	Items->Menu->Hide();
	Items->IconMenu->Hide();
	Items->BigIcons->Hide();
	Items->Vehicles->Hide();
}

// 0x00431E00
bool mcFeRaceOptions::IsMoving()
{
	return Items->Menu->IsSliding() || Items->IconMenu->IsSliding() || Items->BigIcons->Unknown36() || Items->Vehicles->Unknown36();
}

// 0x004272A0, the same code as in other screens
bool mcFeRaceOptions::AcceptsInput()
{
	return Items->Navigator->IsIdle(false);
}

// 0x00431E50
void mcFeRaceOptions::UpdateVehicleLocks(datRef<Group> vehicles)
{
	int count = vehicles->GetCount();
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	for (int i = 0; i < count; i++) {
		datRef<mcUiFlowControl::SelectionOption> option = vehicles->GetItem(i).Option;
		int car = option->Value;
		option->Disabled = !progress->IsCarUnlocked(car);
	}
}

// 0x00431ED0
void mcFeRaceOptions::SelectFromVariables()
{
	mcFeRaceOptionsWidgets *items = Items;
	items->EntryType->SetSelectedItemAccordingToVariable();
	items->TimeOfDay->SetSelectedItemAccordingToVariable();
	items->Weather->SetSelectedItemAccordingToVariable();
	items->Cops->SetSelectedItemAccordingToVariable();
	items->Pedestrians->SetSelectedItemAccordingToVariable();
	items->Traffic->SetSelectedItemAccordingToVariable();
	items->PowerUps->SetSelectedItemAccordingToVariable();
	items->AllowedCars->SetSelectedItemAccordingToVariable();
	items->AIOpponents->SetSelectedItemAccordingToVariable();
	items->PlayersPerTeam->SetSelectedItemAccordingToVariable();
	items->AIPlayers->SetSelectedItemAccordingToVariable();
	items->TeamMode->SetSelectedItemAccordingToVariable();
	items->SplitScreenTeamMode->SetSelectedItemAccordingToVariable();
	items->NetworkTeamMode->SetSelectedItemAccordingToVariable();
	items->TimeLimit->SetSelectedItemAccordingToVariable();
	items->CaptureLimit->SetSelectedItemAccordingToVariable();
	items->HeavyFlag->SetSelectedItemAccordingToVariable();
	items->HeavyDetonator->SetSelectedItemAccordingToVariable();
	items->TeamACars->SetSelectedItemAccordingToVariable();
	items->TeamBCars->SetSelectedItemAccordingToVariable();
	items->AICars1->SetSelectedItemAccordingToVariable();
	items->AICars2->SetSelectedItemAccordingToVariable();
}

// 0x00431F90
datRef<mcUiFlowControl::SelectionGroup> mcFeRaceOptions::GetGroupAfterSettings(const datRef<Group> &group, int selected)
{
	if (Items->Settings->Selected == 0) {
		if (Settings.Network && Settings.Lan != true)
			return Items->EntryType;
		return Items->Weather;
	}
	return Items->CaptureLimit;
}

// 0x00431FD0
datRef<mcUiFlowControl::SelectionGroup> mcFeRaceOptions::GetGroupAfterTimeOfDay(const datRef<Group> &group, int selected)
{
	if (Settings.Network && Settings.Lan != true)
		return Items->Pedestrians;
	return Items->Traffic;
}

// 0x00432010
datRef<mcUiFlowControl::SelectionGroup> mcFeRaceOptions::GetGroupAfterTraffic(const datRef<Group> &group, int selected)
{
	return Items->Pedestrians;
}

// 0x00432030
datRef<mcUiFlowControl::SelectionGroup> mcFeRaceOptions::GetGroupAfterPedestrians(const datRef<Group> &group, int selected)
{
	switch (Settings.RaceType) {
		case mcFEHub::ARCADE_BATTLE:
			return Items->PowerUps;
		case mcFEHub::ARCADE_ROAM:
			return 0;
		default:
			return Items->PowerUps;
	}
}

// 0x00432070
datRef<mcUiFlowControl::SelectionGroup> mcFeRaceOptions::GetGroupAfterHeavyFlag(const datRef<Group> &group, int selected)
{
	if (!Settings.Network && Settings.NumPlayers == 2)
		return Items->SplitScreenTeamMode;
	if (Settings.Network == true) {
		if (Settings.NumPlayers <= 2)
			return 0;
		return Items->NetworkTeamMode;
	}
	return Items->TeamMode;
}

// 0x004320D0
datRef<mcUiFlowControl::SelectionGroup> mcFeRaceOptions::GetGroupAfterTeamMode(const datRef<Group> &group, int selected)
{
	if (Settings.Network == true)
		return 0;
	int mode = group->GetItem(selected).Option->Value;
	if (mode == TEAM_MODE_MELEE) {
		// A player alone needs an opponent.
		datRef<mcUiFlowControl::SelectionOption> option = Items->AIPlayers->FindOption(0);
		if (Settings.NumPlayers == 1) {
			if (!option->Disabled) {
				option->Disabled = true;
				Items->AIPlayers->SkipDisabled();
			}
		} else {
			option->Disabled = false;
		}
		return Items->AIPlayers;
	} else {
		datRef<mcUiFlowControl::SelectionOption> option = Items->PlayersPerTeam->FindOption(1);
		if (mode == TEAM_MODE_COOPERATIVE) {
			if (!option->Disabled) {
				option->Disabled = true;
				Items->PlayersPerTeam->SkipDisabled();
			}
		} else {
			option->Disabled = false;
		}
		return Items->PlayersPerTeam;
	}
}

// 0x004321C0
datRef<mcUiFlowControl::SelectionGroup> mcFeRaceOptions::GetGroupAfterPlayersPerTeam(const datRef<Group> &group, int selected)
{
	int players = Items->PlayersPerTeam->Variable->GetInteger();
	int mode = Items->TeamMode->Variable->GetInteger();
	if (players == 1) {
		if (Settings.NumPlayers == 2)
			return 0;
		return Items->TeamBCars;
	}
	if (players == 2 && Settings.NumPlayers == 2 && !Settings.Network && mode == TEAM_MODE_COOPERATIVE)
		return Items->TeamBCars;
	return Items->TeamACars;
}

// 0x00432250
datRef<mcUiFlowControl::SelectionGroup> mcFeRaceOptions::GetGroupAfterAIPlayers(const datRef<Group> &group, int selected)
{
	if (Items->AIPlayers->Variable->GetInteger() == 0)
		return 0;
	return Items->AICars1;
}

// 0x00432290
datRef<mcUiFlowControl::SelectionGroup> mcFeRaceOptions::GetGroupAfterAICars1(const datRef<Group> &group, int selected)
{
	if (Items->AIPlayers->Variable->GetInteger() > 1)
		return Items->AICars2;
	return 0;
}

// 0x004322D0
datRef<mcUiFlowControl::SelectionGroup> mcFeRaceOptions::GetGroupAfterPowerUps(const datRef<Group> &group, int selected)
{
	if (Settings.Network == true) {
		if (!Settings.Lan)
			return Items->AllowedCars;
		else
			return 0;
	} else {
		if (Settings.RaceType == mcFEHub::ARCADE_BATTLE)
			return 0;
		else
			return Items->AIOpponents;
	}
}

// 0x00432320
mcFeRaceOptions::~mcFeRaceOptions()
{
	Items.Release();
}

// 0x00432350
void mcFeRaceOptions::UpdatePerimeter()
{
	if (HUB->GetCurrentScreen() == mcFEHub::ScreenRaceOptions && !HUB->IsChanging()) {
		mcFeRaceOptionsWidgets *items = Items;
		mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
		const char *accept = "";
		const char *cancel = "";
		const char *help = "";
		if (State == StateMenu) {
			int selection = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::MainSelectionVar, "uiVariable"))->GetInteger();
			accept = selection == mcFEHub::SELECTION_NETWORK ? "BT_ok_to_host_game" : "BT_ok_to_start_the_game";
			cancel = "BT_back_to_previous_screen";
			if (items->FlowControl->CurrentGroup->GetHelpText())
				help = "BT_help_button_for_help";
		} else if (State == StatePassword) {
			cancel = "BT_back_cancel_keyboard_input";
			accept = "BT_ok_to_press_key";
		}
		perimeter->SetButton(mcUiPerimeter::ButtonAccept, accept, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::ButtonCancel, cancel, true, this, uiInputCancel, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button2, "", true, 0, 0, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button3, help, true, this, uiInputExtra2, &uiWidget::ReceiveEvent);
	}
}

// The same code as in mcFeNetCustomSettings.
// 0x004324E0
void mcFeRaceOptions::UpdateCarLocks(datRef<Group> cars)
{
	int car = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Player1Car, "uiVariable"))->GetInteger();
	bool cop, bike, la, paris, tokyo;
	if (IsCopCar(car)) {
		cop = true;
		bike = false;
		tokyo = false;
		paris = false;
		la = false;
	} else {
		cop = false;
		bike = IsBike(car);
		la = IsLACar(car);
		paris = IsParisCar(car);
		tokyo = IsTokyoCar(car);
	}
	cars->FindOption(mcFeInternet::CARS_ALL)->Disabled = false;
	cars->FindOption(mcFeInternet::CARS_LA)->Disabled = !la;
	cars->FindOption(mcFeInternet::CARS_PARIS)->Disabled = !paris;
	cars->FindOption(mcFeInternet::CARS_TOKYO)->Disabled = !tokyo;
	cars->FindOption(mcFeInternet::CARS_LA_PARIS)->Disabled = la || paris ? false : true;
	cars->FindOption(mcFeInternet::CARS_PARIS_TOKYO)->Disabled = paris || tokyo ? false : true;
	cars->FindOption(mcFeInternet::CARS_LA_PARIS_TOKYO)->Disabled = la || paris || tokyo ? false : true;
	cars->FindOption(mcFeInternet::CARS_BIKES)->Disabled = !bike;
	cars->FindOption(mcFeInternet::CARS_COPS)->Disabled = !cop;
}

// 0x00432730
void mcFeRaceOptions::AddVehicle(int car, const char *name, const char *icon, bool disabled, const char *prefix, datRef<Group> &group)
{
	USES_UNICODE;
	wchar_t text[80];
	datRef<mcUiFlowControl::SelectionOption> option;
	swprintf(text, UNICODE_COPY("%s%s"), STRINGTABLE.Get(prefix)->GetText(), STRINGTABLE.Get(name)->GetText());
#line 991
	option = NEW mcUiFlowControl::SelectionOption(0);
	option->SetValue(car);
	option->SetText(text, true);
	option->SetIcon(icon);
	option->Disabled = disabled;
	option->SetPicture(car);
	group->AddOption(option, 0);
}

// 0x00432830
datRef<mcUiFlowControl::SelectionGroup> mcFeRaceOptions::GetGroupAfterAIOpponents(const datRef<Group> &group, int selected)
{
	bool opponents = FindVariable(mcFeNames::AIOpponentsOnOffVar)->GetInteger() == 1;
	if (opponents && Settings.RaceType != mcFEHub::ARCADE_EDITOR_RACE)
		return Items->Cops;
	return 0;
}

// 0x004328A0
datRef<mcUiFlowControl::SelectionGroup> mcFeRaceOptions::GetGroupAfterTimeLimit(const datRef<Group> &group, int selected)
{
	int mode = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::BattleModeVar, "uiVariable"))->GetInteger();
	switch (mode) {
		case mcRaceConfig::TYPE_CTF:
			return Items->HeavyFlag;
		case mcRaceConfig::TYPE_DETONATE:
			return Items->HeavyDetonator;
	}
	return 0;
}

// 0x00432B80
void mcFeRaceOptions::Update()
{
	if (!IsActive()) {
		mcUiGroup::Update();
		return;
	}
	UpdatePerimeter();
	mcUiGroup::Update();
}

// 0x00432BA0
void mcFeRaceOptions::UpdateLocks()
{
	mcFeRaceOptionsWidgets *items = Items;
	UpdateVehicleLocks(items->TeamACars);
	UpdateVehicleLocks(items->TeamBCars);
	UpdateVehicleLocks(items->AICars1);
	UpdateVehicleLocks(items->AICars2);
	UpdateCarLocks(items->AllowedCars);
}

// 0x00432C30
void mcFeRaceOptions::CreateVehicleGroups(int level)
{
	mcFeRaceOptionsWidgets *items = Items;
	mcUnlocking *progress = &PROGRESSMGR->Progress;
#line 939
	items->TeamACars = NEW Group(level, PicturesCars);
#line 940
	items->TeamBCars = NEW Group(level, PicturesCars);
	items->TeamACars->SetNext(items->TeamBCars);
	items->TeamACars->SetVariable(mcFeNames::AIVehicle1Var, false);
	items->TeamBCars->SetVariable(mcFeNames::AIVehicle2Var, false);
	items->TeamACars->SetHelpText("RO_Team_A_Vehicles_Grp_Help");
	items->TeamBCars->SetHelpText("RO_Team_B_Vehicles_Grp_Help");
#line 948
	items->AICars1 = NEW Group(level, PicturesCars);
#line 949
	items->AICars2 = NEW Group(level, PicturesCars);
	items->AICars1->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterAICars1, this);
	items->AICars1->SetVariable(mcFeNames::AIVehicle1Var, false);
	items->AICars2->SetVariable(mcFeNames::AIVehicle2Var, false);
	items->AICars1->SetHelpText("RO_CPU_Vehicle_Type_1_Grp_Help");
	items->AICars2->SetHelpText("RO_CPU_Vehicle_Type_2_Grp_Help");
	for (int i = 0; i < 32; i++) {
		char text[80];
		char icon[80];
		bool disabled = !progress->IsCarUnlocked(i);
		const char *name = CarNames[i];
		formatf(text, sizeof(text), "CM_%s", name);
		formatf(icon, sizeof(icon), "ui_icon_%s", name);
		AddVehicle(i, text, icon, disabled, "RO_AI_Vehicle_Team_1_Prefix", items->TeamACars);
		AddVehicle(i, text, icon, disabled, "RO_AI_Vehicle_Team_2_Prefix", items->TeamBCars);
		AddVehicle(i, text, icon, disabled, "RO_AI_Vehicle_1_Prefix", items->AICars1);
		AddVehicle(i, text, icon, disabled, "RO_AI_Vehicle_2_Prefix", items->AICars2);
		items->Vehicles->AddVehicle(PicturesCars, name, 0, i);
	}
}

// 0x00432F10
void mcFeRaceOptions::CreateGroups(const datRef<mcUiFlowControl> &flowControl)
{
	mcFeRaceOptionsWidgets *items = Items;
	datRef<mcUiFlowControl::SelectionOption> option;

#line 693
	items->PowerUps = NEW Group(200, PicturesPowerUps);
	items->PowerUps->SetVariable(mcFeNames::PowerUpsModeVar, false);
	items->PowerUps->SetHelpText("RO_PowerUps_Grp_Help");
	items->PowerUps->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterPowerUps, this);
	items->PowerUps->AddOption("RO_PowerUpsMode_None", "ui_icon_none", 0, 0, 0, false);
	items->PowerUps->AddOption("RO_PowerUpsAct_Player_Activated", "ui_icon_playeractivated", 1, 0, 1, false);
	items->BigIcons->AddPicture(PicturesPowerUps, "ui_img_powerups", 0, -1);
#line 703
	items->Cops = NEW Group(250, PicturesCops);
	items->Cops->SetVariable(mcFeNames::CopsVar, false);
	items->Cops->AddOption("RO_Cops_On", "ui_icon_on", 1, 0, 1, true);
	items->Cops->AddOption("RO_Cops_Off", "ui_icon_off", 0, 0, 0, true);
	items->BigIcons->AddPicture(PicturesCops, "ui_img_cops", 0, -1);
#line 711
	items->Pedestrians = NEW Group(200, PicturesPedestrians);
	items->Pedestrians->SetVariable(mcFeNames::PedestriansVar, false);
	items->Pedestrians->SetHelpText("RO_Peds_Grp_Help");
	items->Pedestrians->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterPedestrians, this);
	items->Pedestrians->AddOption("RO_Pedestrian_Density_None", "ui_icon_off", 0, 0, 0, false);
	items->Pedestrians->AddOption("RO_Pedestrian_Density_On", "ui_icon_on", 3, 0, 3, false);
	items->BigIcons->AddPicture(PicturesPedestrians, "ui_img_peds", 0, -1);
#line 723
	items->Traffic = NEW Group(200, PicturesTraffic);
	items->Traffic->SetVariable(mcFeNames::TrafficVar, false);
	items->Traffic->SetHelpText("RO_Traffic_Grp_Help");
	items->Traffic->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterTraffic, this);
	items->Traffic->AddOption("RO_Traffic_Density_None", "ui_icon_none", 0, 0, 0, false);
	items->Traffic->AddOption("RO_Traffic_Density_Low", "ui_icon_adj_low", 1, 0, 1, false);
	items->Traffic->AddOption("RO_Traffic_Density_Medium", "ui_icon_adj_med", 2, 0, 2, false);
	items->Traffic->AddOption("RO_Traffic_Density_High", "ui_icon_adj_high", 3, 0, 3, false);
	items->BigIcons->AddPicture(PicturesTraffic, "ui_img_traffic", 0, -1);
#line 733
	items->TimeOfDay = NEW Group(200, PicturesTimeOfDay);
	items->TimeOfDay->SetVariable(mcFeNames::TimeOfDayVar, false);
	items->TimeOfDay->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterTimeOfDay, this);
	items->TimeOfDay->AddOption("RO_Dusk", "ui_icon_time_dusk", 2, 0, 2, true);
	items->TimeOfDay->AddOption("RO_Midnight", "ui_icon_time_midnight", 1, 0, 1, true);
	items->TimeOfDay->AddOption("RO_Dawn", "ui_icon_time_dawn", 0, 0, 0, true);
	items->BigIcons->AddPicture(PicturesTimeOfDay, "ui_img_dusk", 0, 2);
	items->BigIcons->AddPicture(PicturesTimeOfDay, "ui_img_midnight", 0, 1);
	items->BigIcons->AddPicture(PicturesTimeOfDay, "ui_img_dawn", 0, 0);
#line 755
	items->AllowedCars = NEW Group(200, PicturesAllowedCars);
	items->AllowedCars->SetVariable(mcFeNames::AllowedCarsVar, false);
	items->AllowedCars->AddOption("CM_Net_Cars_All", "ui_icon_cruise", mcFeInternet::CARS_ALL, 0, mcFeInternet::CARS_ALL, true);
	items->AllowedCars->AddOption("CM_Net_Cars_LA", "ui_icon_losangeles", mcFeInternet::CARS_LA, 0, mcFeInternet::CARS_LA, true);
	option = items->AllowedCars->AddOption("CM_Net_Cars_LA_Paris", "ui_icon_vehicles_la_paris", mcFeInternet::CARS_LA_PARIS, 0,
		mcFeInternet::CARS_LA_PARIS, true).Option;
	option = items->AllowedCars->AddOption("CM_Net_Cars_LA_Paris_Tokyo", "ui_icon_vehicles_la_paris_tokyo", mcFeInternet::CARS_LA_PARIS_TOKYO, 0,
		mcFeInternet::CARS_LA_PARIS_TOKYO, true).Option;
	option = items->AllowedCars->AddOption("CM_Net_Cars_Paris", "ui_icon_paris", mcFeInternet::CARS_PARIS, 0, mcFeInternet::CARS_PARIS, true).Option;
	option = items->AllowedCars->AddOption("CM_Net_Cars_Paris_Tokyo", "ui_icon_vehicles_paris_tokyo", mcFeInternet::CARS_PARIS_TOKYO, 0,
		mcFeInternet::CARS_PARIS_TOKYO, true).Option;
	option = items->AllowedCars->AddOption("CM_Net_Cars_Tokyo", "ui_icon_tokyo", mcFeInternet::CARS_TOKYO, 0, mcFeInternet::CARS_TOKYO, true).Option;
	option = items->AllowedCars->AddOption("CM_Net_Cars_Motorcycles", "ui_icon_vehicles_motorcycles", mcFeInternet::CARS_BIKES, 0,
		mcFeInternet::CARS_BIKES, true).Option;
	option = items->AllowedCars->AddOption("CM_Net_Cars_Police", "ui_icon_vp_cop_l", mcFeInternet::CARS_COPS, 0, mcFeInternet::CARS_COPS, true).Option;
	items->BigIcons->AddPicture(PicturesAllowedCars, "ui_img_filter_anyvehicle", 0, mcFeInternet::CARS_ALL);
	items->BigIcons->AddPicture(PicturesAllowedCars, "ui_img_filter_lavehicles", 0, mcFeInternet::CARS_LA);
	items->BigIcons->AddPicture(PicturesAllowedCars, "ui_img_filter_lpvehicle", 0, mcFeInternet::CARS_LA_PARIS);
	items->BigIcons->AddPicture(PicturesAllowedCars, "ui_img_filter_lptvehicle", 0, mcFeInternet::CARS_LA_PARIS_TOKYO);
	items->BigIcons->AddPicture(PicturesAllowedCars, "ui_img_filter_parisvehicles", 0, mcFeInternet::CARS_PARIS);
	items->BigIcons->AddPicture(PicturesAllowedCars, "ui_img_filter_ptvehicle", 0, mcFeInternet::CARS_PARIS_TOKYO);
	items->BigIcons->AddPicture(PicturesAllowedCars, "ui_img_filter_tokyovehicles", 0, mcFeInternet::CARS_TOKYO);
	items->BigIcons->AddPicture(PicturesAllowedCars, "ui_img_filter_motorcycles", 0, mcFeInternet::CARS_BIKES);
	items->BigIcons->AddPicture(PicturesAllowedCars, "ui_img_filter_cops", 0, mcFeInternet::CARS_COPS);
#line 782
	items->Weather = NEW Group(200, PicturesWeather);
	items->Weather->SetVariable(mcFeNames::WeatherVar, false);
	items->Weather->SetNext(items->TimeOfDay);
	items->Weather->AddOption("RO_Clear", "ui_icon_weather_clear", 0, 0, 0, true);
	items->Weather->AddOption("RO_Rain", "ui_icon_weather_rain", 2, 0, 2, true);
	items->Weather->AddOption("RO_Fog", "ui_icon_weather_fog", 1, 0, 1, true);
	items->BigIcons->AddPicture(PicturesWeather, "ui_img_clear", 0, 0);
	items->BigIcons->AddPicture(PicturesWeather, "ui_img_rain", 0, 2);
	items->BigIcons->AddPicture(PicturesWeather, "ui_img_fog", 0, 1);
#line 797
	items->AIOpponents = NEW Group(200, PicturesAIOpponents);
	items->AIOpponents->SetVariable(mcFeNames::AIOpponentsOnOffVar, false);
	items->AIOpponents->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterAIOpponents, this);
	items->AIOpponents->AddOption("RO_AIOpponents_On", "ui_icon_on", 1, 0, -1, true);
	items->AIOpponents->AddOption("RO_AIOpponents_Off", "ui_icon_off", 0, 0, -1, true);
	items->BigIcons->AddPicture(PicturesAIOpponents, "ui_img_ai", 0, -1);
	CreateVehicleGroups(500);
#line 810
	items->PlayersPerTeam = NEW Group(300, PicturesPlayersPerTeam);
	items->PlayersPerTeam->SetVariable(mcFeNames::NumPlayersPerTeamVar, false);
	items->PlayersPerTeam->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterPlayersPerTeam, this);
	items->PlayersPerTeam->SetHelpText("RO_Vehicles_Per_Team_Grp_Help");
	items->PlayersPerTeam->AddOption("RO_TeamPlayers_1", "ui_icon_race1", 1, 0, 1, false);
	items->PlayersPerTeam->AddOption("RO_TeamPlayers_2", "ui_icon_race2", 2, 0, 2, false);
	items->PlayersPerTeam->AddOption("RO_TeamPlayers_3", "ui_icon_race3", 3, 0, 3, false);
	items->PlayersPerTeam->AddOption("RO_TeamPlayers_4", "ui_icon_race4", 4, 0, 4, false);
	items->BigIcons->AddPicture(PicturesPlayersPerTeam, "ui_img_carsperteam", 0, -1);
#line 820
	items->AIPlayers = NEW Group(300, PicturesAIPlayers);
	items->AIPlayers->SetVariable(mcFeNames::NumAIPlayersVar, false);
	items->AIPlayers->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterAIPlayers, this);
	items->AIPlayers->SetHelpText("RO_Num_CPU_Players_Grp_Help");
	items->AIPlayers->AddOption("RO_AIPlayers_0", "ui_icon_race0", 0, 0, 0, false);
	items->AIPlayers->AddOption("RO_AIPlayers_1", "ui_icon_race1", 1, 0, 1, false);
	items->AIPlayers->AddOption("RO_AIPlayers_2", "ui_icon_race2", 2, 0, 2, false);
	items->AIPlayers->AddOption("RO_AIPlayers_3", "ui_icon_race3", 3, 0, 3, false);
	items->AIPlayers->AddOption("RO_AIPlayers_4", "ui_icon_race4", 4, 0, 4, false);
	items->AIPlayers->AddOption("RO_AIPlayers_5", "ui_icon_race5", 5, 0, 5, false);
	items->AIPlayers->AddOption("RO_AIPlayers_6", "ui_icon_race6", 6, 0, 6, false);
	items->AIPlayers->AddOption("RO_AIPlayers_7", "ui_icon_race7", 7, 0, 7, false);
	items->BigIcons->AddPicture(PicturesAIPlayers, "ui_img_cpuplayers", 0, -1);
#line 835
	items->TeamMode = NEW Group(200, PicturesTeamMode);
	items->TeamMode->SetVariable(mcFeNames::TeamModeVar, false);
	items->TeamMode->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterTeamMode, this);
	items->TeamMode->AddOption("RO_Team_Mode_Melee", "ui_icon_noteams", 0, 0, -1, true);
	items->TeamMode->AddOption("RO_Team_Mode_Yes", "ui_icon_differentteams", 2, 0, -1, true);
	items->BigIcons->AddPicture(PicturesTeamMode, "ui_img_teams", 0, -1);
#line 842
	items->SplitScreenTeamMode = NEW Group(200, PicturesTeamMode);
	items->SplitScreenTeamMode->SetVariable(mcFeNames::TeamModeVar, false);
	items->SplitScreenTeamMode->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterTeamMode, this);
	items->SplitScreenTeamMode->AddOption("RO_Team_Mode_Melee", "ui_icon_noteams", 0, 0, -1, true);
	items->SplitScreenTeamMode->AddOption("RO_Team_Mode_Opposing", "ui_icon_differentteams", 2, 0, -1, true);
	items->SplitScreenTeamMode->AddOption("RO_Team_Mode_Cooperative", "ui_icon_sameteam", 1, 0, -1, true);
#line 849
	items->NetworkTeamMode = NEW Group(200, PicturesTeamMode);
	items->NetworkTeamMode->SetVariable(mcFeNames::TeamModeVar, false);
	items->NetworkTeamMode->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterTeamMode, this);
	items->NetworkTeamMode->AddOption("RO_Team_Mode_Melee", "ui_icon_noteams", 0, 0, -1, true);
	items->NetworkTeamMode->AddOption("RO_Team_Mode_Unbalanced", "ui_icon_team_unbal", 3, 0, -1, true);
	items->NetworkTeamMode->AddOption("RO_Team_Mode_Balanced", "ui_icon_team_bal", 2, 0, -1, true);
	items->BigIcons->AddPicture(PicturesTeamMode, "ui_img_teams", 0, -1);
#line 857
	items->HeavyFlag = NEW Group(200, PicturesHeavyFlag);
	items->HeavyFlag->SetVariable(mcFeNames::HeavyFlagVar, false);
	items->HeavyFlag->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterHeavyFlag, this);
	items->HeavyFlag->AddOption("RO_HeavyFlag_On", "ui_icon_flagheavy", 1, 0, -1, true);
	items->HeavyFlag->AddOption("RO_HeavyFlag_Off", "ui_icon_flaglight", 0, 0, -1, true);
	items->BigIcons->AddPicture(PicturesHeavyFlag, "ui_img_flagweight", 0, -1);
#line 864
	items->HeavyDetonator = NEW Group(200, PicturesHeavyFlag);
	items->HeavyDetonator->SetVariable(mcFeNames::HeavyFlagVar, false);
	items->HeavyDetonator->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterHeavyFlag, this);
	items->HeavyDetonator->AddOption("RO_HeavyDetonator_On", "ui_icon_flagheavy", 1, 0, -1, true);
	items->HeavyDetonator->AddOption("RO_HeavyDetonator_Off", "ui_icon_flaglight", 0, 0, -1, true);
#line 870
	items->TimeLimit = NEW Group(200, PicturesTimeLimit);
	items->TimeLimit->SetVariable(mcFeNames::TimeLimitVar, false);
	items->TimeLimit->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterTimeLimit, this);
	items->TimeLimit->SetHelpText("RO_Time_Limit_Grp_Help");
	items->TimeLimit->AddOption("RO_Time_Limit_None", "ui_icon_none", 0, 0, -1, true);
	items->TimeLimit->AddOption("RO_Time_Limit_5", "ui_icon_race5", 5, 0, -1, true);
	items->TimeLimit->AddOption("RO_Time_Limit_10", "ui_icon_race10", 10, 0, -1, true);
	items->TimeLimit->AddOption("RO_Time_Limit_15", "ui_icon_race15", 15, 0, -1, true);
	items->TimeLimit->AddOption("RO_Time_Limit_20", "ui_icon_race20", 20, 0, -1, true);
	items->TimeLimit->AddOption("RO_Time_Limit_30", "ui_icon_race30", 30, 0, -1, true);
	items->BigIcons->AddPicture(PicturesTimeLimit, "ui_img_timelimit", 0, -1);
#line 882
	items->CaptureLimit = NEW Group(200, PicturesCaptureLimit);
	items->CaptureLimit->SetVariable(mcFeNames::CaptureLimitVar, false);
	items->CaptureLimit->SetNext(items->TimeLimit);
	items->CaptureLimit->SetHelpText("RO_Capture_Limitc_Grp_Help");
	items->CaptureLimit->AddOption("RO_Capture_Limit_None", "ui_icon_none", 0, 0, -1, true);
	items->CaptureLimit->AddOption("RO_Capture_Limit_1", "ui_icon_race1", 1, 0, -1, true);
	items->CaptureLimit->AddOption("RO_Capture_Limit_3", "ui_icon_race3", 3, 0, -1, true);
	items->CaptureLimit->AddOption("RO_Capture_Limit_5", "ui_icon_race5", 5, 0, -1, true);
	items->CaptureLimit->AddOption("RO_Capture_Limit_10", "ui_icon_race10", 10, 0, -1, true);
	items->BigIcons->AddPicture(PicturesCaptureLimit, "ui_img_capturelimit", 0, -1);
#line 893
	items->EntryType = NEW Group(200, PicturesEntryType);
	items->EntryType->SetVariable(mcFeNames::EntryTypeVar, false);
	items->EntryType->SetNext(items->Weather);
	items->EntryType->AddOption("RO_Entry_Type_Public", "ui_icon_public", 1, 0, 1, true);
	items->EntryType->AddOption("RO_Entry_Type_Private_Password", "ui_icon_private", 2, 0, 2, true);
	items->BigIcons->AddPicture(PicturesEntryType, "ui_img_private_public", 0, -1);
	items->EntryType->Variable->SetInteger(1);
#line 906
	items->Settings = NEW Group(100, PicturesSettings);
	items->Settings->SetNextMethod((Group::NextMethod)&mcFeRaceOptions::GetGroupAfterSettings, this);
	items->Settings->AddOption("RO_Settings_General", "ui_icon_generalsettings", 0, 0, 0, true);
	items->Settings->AddOption("RO_Settings_Battle", "ui_icon_battlesettings", 1, 0, 1, true);
	items->Settings->FastArrows = true;
	items->BigIcons->AddPicture(PicturesSettings, "ui_img_generalsettings", 0, 0);
	items->BigIcons->AddPicture(PicturesSettings, "ui_img_battlesettings", 0, 1);
	flowControl->SetFirstGroup(items->Settings);
	items->BigIcons->PrepareForUsage();
	items->Vehicles->PrepareForUsage();
}

// 0x00434380
void mcFeRaceSettings::Read()
{
	mcFEHub *hub = HUB;
	uiRef<uiVariable> selection = hub->FindVariable(mcFeNames::MainSelectionVar);
	uiRef<uiVariable> networkType = hub->FindVariable(mcFeNames::NetworkTypeVar);
	uiRef<uiVariable> city = hub->FindVariable(mcFeNames::CityVar);
	uiRef<uiVariable> raceType = hub->FindVariable(mcFeNames::ArcadeRaceTypeVar);
	uiRef<uiVariable> race = hub->FindVariable(mcFeNames::RaceVar);
	uiRef<uiVariable> editorRace = hub->FindVariable(mcFeNames::RaceEditorRaceVar);
	Network = selection->GetInteger() == mcFEHub::SELECTION_NETWORK;
	Lan = networkType->GetInteger() == mcFEHub::NETWORK_LAN && Network == true;
	RaceType = raceType->GetInteger();
	uiRef<uiVariable> players;
	if (Network)
		players = hub->FindVariable(mcFeNames::NetworkNumberOfPlayersVar);
	else
		players = hub->FindVariable(mcFeNames::NumberOfPlayersVar);
	NumPlayers = players->GetInteger();
	City = city->GetInteger();
	if (RaceType == mcFEHub::ARCADE_ROAM) {
		uiRef<mcFeMainMenu> menu = static_cast<mcFeMainMenu *>((uiWidget *)uiBase::Get()->Find(mcFeNames::MainMenu, "mcFeMainMenu"));
		Race = menu->RoamRaces[City];
		EditorRace = -1;
	} else if (RaceType == mcFEHub::ARCADE_EDITOR_RACE) {
		Race = -1;
		EditorRace = editorRace->GetInteger();
	} else {
		Race = race->GetInteger();
		EditorRace = -1;
	}
}

// 0x004345B0
void mcFeRaceOptions::CreateWidgets()
{
#line 68
	mcFeRaceOptionsWidgets *items = Items = NEW mcFeRaceOptionsWidgets;
	mcUiGroup::CreateWidgets();
	Input->AddReceiver(this, uiInputExtra2, &uiWidget::ReceiveEvent);
#line 74
	items->FlowControl = NEW mcUiFlowControl;
#line 76
	items->Menu = NEW mcFeCentralMenu(mcFeNames::RaceOptionsMenu, 10);
	items->Menu->SetFlowControl(items->FlowControl);
#line 79
	items->IconMenu = NEW mcFeIconMenu(mcFeNames::RaceOptionsIconMenu, 0);
	items->IconMenu->SetFlowControl(items->FlowControl);
	items->IconMenu->SetPerimeter(HUB->GetPerimeter());
#line 83
	items->BigIcons = NEW mcFeBigIcons(mcFeNames::RaceOptionsBigIcons, 30);
	items->BigIcons->SetFlowControl(items->FlowControl);
#line 86
	items->Vehicles = NEW mcFeVehicle3d(mcFeNames::RaceOptionsVehicles, 20);
	items->Vehicles->SetFlowControl(items->FlowControl);
	items->Vehicles->SmokeName = mcFeNames::Smoke;
#line 90
	items->Navigator = NEW mcUiNavigator(mcFeNames::RaceOptionsNavigator, items->FlowControl, (const uiRef<mcUiCentralMenu> &)items->Menu,
		(const uiRef<mcUiIconMenu> &)items->IconMenu, (const uiRef<mcUiIconBase> &)items->BigIcons);
	items->Navigator->SetInput(Input);
	items->Navigator->SetVehicles((const uiRef<mcUiIconBase> &)items->Vehicles);
#line 95
	items->PasswordHeading = NEW mcFeHeading("ROInsertPassword", "RO_Insert_Password_Heading", 10);
	items->PasswordHeading->SetIgnoresMessageMode(true);
#line 97
	items->Keyboard = NEW mcFeKeyboard("RaceOptionsKeyboard", 0);
	items->Keyboard->Hide(false);
	items->Keyboard->Create(7, 10, 32, "", mcUiKeyboard::KEYS_DIGITS | mcUiKeyboard::KEYS_LETTERS);
#line 100
	items->KeyboardInput = NEW uiInput("RaceOptionsKeyboardInput", 0);
	items->KeyboardInput->SetActive(false);
	items->KeyboardInput->AddReceiver(items->Keyboard, uiInputAny, &uiWidget::ReceiveEvent);
	items->Keyboard->AddReceiver(this, mcUiKeyboardAccepted, &uiWidget::ReceiveEvent);
	items->Keyboard->AddReceiver(this, mcUiKeyboardCancelled, &uiWidget::ReceiveEvent);
	CreateGroups(items->FlowControl);
	items->FlowControl->Reset();
}

// 0x004235F0, the same code as in other screens
void mcFeRaceOptions::DeleteWidgets()
{
	Items.Release();
	mcUiGroup::DeleteWidgets();
}


// 0x00434A70
void mcFeRaceOptions::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcUiGroup::HandleEvent(sender, event, data);
	mcFEHub *hub = HUB;
	mcFeRaceOptionsWidgets *items = Items;
	switch (State) {
		case StatePassword:
			{
				if (event == uiInputAccept)
					event = mcUiKeyboardAccepted;
				else if (event == uiInputCancel)
					event = mcUiKeyboardCancelled;
				if (event == mcUiKeyboardAccepted) {
					if (items->Keyboard->GetText()[0]) {
						items->KeyboardInput->SetActive(false);
						items->Keyboard->Hide(false);
						items->PasswordHeading->Hide(false);
						Input->Reset();
						Input->SetActive(true);
						Errorf("mcFeRaceOptions::StandardEventHandler() - must find another way to set password");
						NETMGR->SetPassword(items->Keyboard->GetText());
						hub->GetColors()->SetMessageMode(false, true);
						hub->Open(mcFEHub::ScreenWaitForPlayers);
					}
				} else if (event == mcUiKeyboardCancelled) {
					items->KeyboardInput->SetActive(false);
					items->Keyboard->Hide(false);
					items->PasswordHeading->Hide(false);
					Input->Reset();
					Input->SetActive(true);
					State = StateMenu;
					hub->GetColors()->SetMessageMode(false, true);
				}
			}
			break;
		case StateMenu:
			if (event == uiInputCancel) {
				if (AcceptsInput())
					hub->Back();
			} else if (event == uiInputAccept) {
				if (AcceptsInput()) {
					int selection = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::MainSelectionVar, "uiVariable"))->GetInteger();
					int networkType = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::NetworkTypeVar, "uiVariable"))->GetInteger();
					if (selection == mcFEHub::SELECTION_NETWORK) {
						if (networkType == mcFEHub::NETWORK_INTERNET && items->EntryType->Variable->GetInteger() == ENTRY_PRIVATE) {
							State = StatePassword;
							items->KeyboardInput->SetActive(true);
							items->Keyboard->Show(false);
							items->Keyboard->SetText("");
							items->Keyboard->ResetCursor();
							items->KeyboardInput->Reset();
							Input->SetActive(false);
							items->PasswordHeading->Show(false);
							hub->GetColors()->SetMessageMode(true, true);
						} else {
							hub->Open(mcFEHub::ScreenWaitForPlayers);
						}
					} else {
						hub->Open(mcFEHub::ScreenGame);
					}
				}
			} else if (event == uiInputExtra2) {
				if (AcceptsInput() && items->FlowControl->CurrentGroup->GetHelpText())
					HUB->GetHelpPopup()->Open(items->FlowControl->CurrentGroup->GetHelpText());
			}
			break;
	}
}

// 0x00434DB0
void mcFeRaceOptions::ApplySettings(const mcFeRaceSettings &settings)
{
	mcFeRaceOptionsWidgets *items = Items;
	mcFEHub *hub = HUB;
	// What is too much for the network or the split screen.
	bool noTraffic = false;
	bool noPedestrians = false;
	bool fewOpponents = false;
	Settings.Read();
	if (items) {
		hub->ResetBattleOptions();
		if (settings.Network) {
			if (settings.Lan) {
				noPedestrians = settings.NumPlayers > 2;
				noTraffic = settings.NumPlayers > 4;
			} else {
				noPedestrians = settings.NumPlayers > 4;
				noTraffic = settings.NumPlayers > 0;
			}
		} else if (settings.NumPlayers > 1) {
			fewOpponents = true;
		}
		items->PlayersPerTeam->FindOption(4)->Disabled = fewOpponents;
		for (int i = 5; i <= 7; i++)
			items->AIPlayers->FindOption(i)->Disabled = fewOpponents;
		items->Traffic->FindOption(1)->Disabled = noTraffic;
		items->Traffic->FindOption(2)->Disabled = noTraffic;
		items->Traffic->FindOption(3)->Disabled = noTraffic;
		items->Pedestrians->FindOption(3)->Disabled = noPedestrians;
		if (settings.RaceType == mcFEHub::ARCADE_BATTLE) {
			items->FlowControl->SetFirstGroup(items->Settings);
			items->Settings->Select(0);
			items->PowerUps->Variable->SetInteger(1);
			items->AIOpponents->Variable->SetInteger(0);
		} else {
			if (settings.Network && !settings.Lan)
				items->FlowControl->SetFirstGroup(items->EntryType);
			else
				items->FlowControl->SetFirstGroup(items->Weather);
			items->PowerUps->Variable->SetInteger(0);
			items->AIOpponents->Variable->SetInteger(1);
			items->TeamACars->Variable->SetInteger(5);
			items->AICars1->Variable->SetInteger(5);
			items->TeamBCars->Variable->SetInteger(5);
			items->AICars2->Variable->SetInteger(5);
		}
		if (settings.RaceType != mcFEHub::ARCADE_EDITOR_RACE) {
			mcRaceInfo &race = CityData[settings.City].RaceInfo[settings.Race];
			float pedestrians = race.PedestrianDensity;
			items->Pedestrians->Variable->SetInteger(GetPedestrianSetting(settings.City, pedestrians) ? 3 : 0);
			float traffic = race.AmbientDensity;
			items->Traffic->Variable->SetInteger(GetAmbientSetting(settings.City, traffic));
			items->TimeOfDay->Variable->SetInteger(race.TimeOfDay);
			items->Weather->Variable->SetInteger(race.Weather);
			items->EntryType->Variable->SetInteger(ENTRY_PUBLIC);
			items->Cops->Variable->SetInteger(1);
			if (race.Type == mcRaceConfig::TYPE_LOSE_COPS)
				items->Cops->FindOption(0)->Disabled = true;
			else
				items->Cops->FindOption(0)->Disabled = false;
			items->AIOpponents->Variable->SetInteger(1);
			if (race.Type != mcRaceConfig::TYPE_DESTROY && race.Type != mcRaceConfig::TYPE_LOSE_COPS)
				items->AIOpponents->FindOption(0)->Disabled = false;
			else
				items->AIOpponents->FindOption(0)->Disabled = true;
			items->PlayersPerTeam->FindOption(1)->Disabled = false;
		} else {
			SelectEditorRace(settings.City * mcEditorRaces::RacesPerCity + settings.EditorRace);
			items->Pedestrians->Variable->SetInteger(EditorRace.PedestrianDensity ? 3 : 0);
			items->Traffic->Variable->SetInteger(EditorRace.AmbientDensity);
			items->TimeOfDay->Variable->SetInteger(EditorRace.TimeOfDay);
			items->Weather->Variable->SetInteger(EditorRace.Weather);
			items->Cops->FindOption(1)->Disabled = true;
			items->Cops->Variable->SetInteger(0);
		}
		UpdateCarLocks(items->AllowedCars);
		items->AllowedCars->Variable->SetInteger(mcFeInternet::CARS_ALL);
		SelectFromVariables();
		items->FlowControl->Reset();
	}
}

// 0x00435210
void mcFeRaceOptions::ResetSettings()
{
	Settings.Read();
	ApplySettings(Settings);
}

// 0x00435230
void mcFeRaceOptions::Show()
{
	if (NeedsReset) {
		Settings.Read();
		ApplySettings(Settings);
		NeedsReset = false;
	}
	Items->PasswordHeading->Hide(true);
	Items->Menu->Show();
	Items->IconMenu->Show();
	Items->BigIcons->Show();
	Items->Vehicles->Show();
	State = StateMenu;
}
