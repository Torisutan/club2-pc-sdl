// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/netcustomsettings.h"
#include "mcfe/helppopup.h"
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcfe/menus.h"
#include "mcfe/names.h"
#include "core/output.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"
#include "mcgame/progressmanager.h"
#include "mcui/navigator.h"
#include "ui/base.h"


// #line gives an allocation its original line number, which the exe holds.

// The values that a player can look for. The names are ours. -1 is any.
enum { ANY = -1 };
enum { NUM_CITIES = 3 };
enum { FILTER_ARCADE, FILTER_CAREER, FILTER_EDITOR_RACE, FILTER_ROAM = 4, FILTER_CTF, FILTER_DETONATE };

// The sets of pictures, by the numbers of the big icons. The names are ours.
enum {
	PicturesCity = 17,
	PicturesRaceType = 18,
	PicturesHookmen = 20,
	PicturesRace = 21,
	PicturesCars = 23,
	PicturesTeamMode = 24,
	PicturesTimeOfDay = 31,
	PicturesWeather = 32,
	PicturesPowerUps = 36
};

class mcFeNetCustomSettingsWidgets : public datRefCount {
public:
	typedef mcUiFlowControl::SelectionGroup Group;

	uiRef<mcUiNavigator> Navigator;                      // +0x08
	uiRef<mcFeCentralMenu> Menu;                         // +0x0C
	uiRef<mcFeIconMenu> IconMenu;                        // +0x10
	uiRef<mcFeBigIcons> BigIcons;                        // +0x14
	datRef<mcUiFlowControl> FlowControl;                 // +0x18
	datRef<Group> City;                                  // +0x1C
	datRef<Group> RaceType;                              // +0x20
	datRef<Group> AllowedCars;                           // +0x24
	datRef<Group> TeamMode;                              // +0x28
	datRef<Group> TimeOfDay;                             // +0x2C
	datRef<Group> Weather;                               // +0x30
	datRef<Group> PowerUps;                              // +0x34
	datRef<Group> Hookmen[NUM_CITIES];                   // +0x38
	datRef<Group> Races[NUM_CITIES * mcCityData::MaxHookmen];	// +0x44, of each hookman of each city
};

// 0x0042F230, the same code as in other screens
void mcFeNetCustomSettings::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
}

// 0x00430290
mcFeNetCustomSettings::mcFeNetCustomSettings(const char *name, int priority) : mcUiGroup(name, priority, 0)
{
}

// 0x00430340
void mcFeNetCustomSettings::Hide()
{
	Items->Menu->Hide();
	Items->IconMenu->Hide();
	Items->BigIcons->Hide();
}

// 0x004272A0, the same code as in other screens
bool mcFeNetCustomSettings::AcceptsInput()
{
	return Items->Navigator->IsIdle(false);
}

// 0x00430370
datRef<mcUiFlowControl::SelectionGroup> mcFeNetCustomSettings::GetGroupAfterRaceType(const datRef<Group> &group, int selected)
{
	if (Items->RaceType->Variable->GetInteger() != FILTER_CAREER)
		return Items->AllowedCars;
	int city = Items->City->Variable->GetInteger();
	if (city != mcRaceConfig::CITY_LA && city != mcRaceConfig::CITY_PARIS && city != mcRaceConfig::CITY_TOKYO)
		return Items->AllowedCars;
	return Items->Hookmen[Items->City->Variable->GetInteger()];
}

// 0x004303F0
datRef<mcUiFlowControl::SelectionGroup> mcFeNetCustomSettings::GetGroupAfterHookman(const datRef<Group> &group, int selected)
{
	int city = Items->City->Variable->GetInteger();
	int hookman = Items->Hookmen[city]->Variable->GetInteger();
	if (hookman != ANY)
		return Items->Races[city * mcCityData::MaxHookmen + hookman];
	return Items->AllowedCars;
}

// 0x00430450
mcFeNetCustomSettings::~mcFeNetCustomSettings()
{
	Items.Release();
}

// 0x00430480
void mcFeNetCustomSettings::UpdatePerimeter()
{
	if (HUB->GetCurrentScreen() == mcFEHub::ScreenNetCustomSettings && !HUB->IsChanging()) {
		uiBase *base = uiBase::Get();
		mcFeNetCustomSettingsWidgets *items = Items;
		mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)base->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
		const char *help = "";
		uiRef<uiVariable> race = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::RaceVar, "uiVariable"));
		const char *accept = race->GetInteger() == 4 ? "BT_ok_for_quick_match_screen" : "BT_ok_for_host_select_screen";
		if (items->FlowControl->CurrentGroup->GetHelpText())
			help = "BT_help_button_for_help";
		perimeter->SetButton(mcUiPerimeter::ButtonAccept, accept, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::ButtonCancel, "BT_back_to_previous_screen", true, this, uiInputCancel, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button2, "", true, 0, 0, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button3, help, true, this, uiInputExtra2, &uiWidget::ReceiveEvent);
	}
}

// 0x004305F0
void mcFeNetCustomSettings::SelectFromVariables()
{
	mcFeNetCustomSettingsWidgets *items = Items;
	int hookman;
	for (int city = 0; city < NUM_CITIES; city++) {
		mcCityData &data = CityData[city];
		items->Hookmen[city]->SelectValue(ANY);
		for (hookman = 0; hookman < data.NumHookmen; hookman++)
			items->Races[city * mcCityData::MaxHookmen + hookman]->SelectValue(ANY);
	}
	items->City->SetSelectedItemAccordingToVariable();
	items->RaceType->SetSelectedItemAccordingToVariable();
	items->AllowedCars->SetSelectedItemAccordingToVariable();
	items->TeamMode->SetSelectedItemAccordingToVariable();
	items->TimeOfDay->SetSelectedItemAccordingToVariable();
	items->Weather->SetSelectedItemAccordingToVariable();
	items->PowerUps->SetSelectedItemAccordingToVariable();
	if (items->RaceType->Variable->GetInteger() == FILTER_CAREER) {
		int race = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::FilterRaceIndexVar, "uiVariable"))->GetInteger();
		int city = items->City->Variable->GetInteger();
		if (mcConfig::FindHookman(city, race, hookman)) {
			items->Hookmen[city]->SelectValue(hookman);
			items->Races[city * mcCityData::MaxHookmen + hookman]->SetSelectedItemAccordingToVariable();
		}
	}
}

// 0x00430720
void mcFeNetCustomSettings::CreateRaceGroup(datRef<Group> &group, int city, int hookman, int level, int pictures)
{
	mcCityData &data = CityData[city];
	mcRaceList &races = data.HookmanRaces[hookman];
	datRef<mcUiFlowControl::SelectionOption> option;
#line 537
	group = NEW Group(level, pictures);
	group->SetNext(Items->AllowedCars);
	group->SetVariable(mcFeNames::FilterRaceIndexVar, false);
	group->SetHelpText("Net_Filter_HookmenRace_Grp_Help");
	group->AddOption("CM_Net_ChkPt_Dont_Care", "ui_icon_dontcare", ANY, 0, ANY, true);
	if (races.NumRaces > 0) {
		for (int i = 0; i < races.NumRaces; i++) {
			char text[80];
			char icon[80];
			int race = races.Races[i];
			formatf(text, sizeof(text), "CM_%s", data.RaceNames[race]);
			formatf(icon, sizeof(icon), "ui_icon_race%d", i + 1);
#line 552
			option = NEW mcUiFlowControl::SelectionOption(0);
			option->SetValue(race);
			option->SetTextFromStringtable(text);
			option->SetIcon(icon);
			group->AddOption(option, 0);
		}
	}
}

// 0x00430930
datRef<mcUiFlowControl::SelectionGroup> mcFeNetCustomSettings::GetGroupAfterTimeOfDay(const datRef<Group> &group, int selected)
{
	uiBase *base = uiBase::Get();
	uiRef<uiVariable> race = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::RaceVar, "uiVariable"));
	if (race->GetInteger() == 4)
		return 0;
	return Items->PowerUps;
}

// 0x00430B20
void mcFeNetCustomSettings::CreateGroups(const datRef<mcUiFlowControl> &flowControl)
{
	mcFeNetCustomSettingsWidgets *items = Items;
	datRef<mcUiFlowControl::SelectionOption> option;

#line 77
	items->PowerUps = NEW Group(200, PicturesPowerUps);
	items->PowerUps->SetVariable(mcFeNames::FilterPowerUpsModeVar, false);
	items->PowerUps->SetHelpText("Net_Filter_PowerUps_Grp_Help");
	items->PowerUps->AddOption("RO_PowerUpsMode_Any", "ui_icon_dontcare", ANY, 0, ANY, false);
	items->PowerUps->AddOption("RO_PowerUpsMode_None", "ui_icon_none", 0, 0, 0, false);
	items->PowerUps->AddOption("RO_PowerUpsAct_Player_Activated", "ui_icon_playeractivated", 1, 0, 1, false);
	items->BigIcons->AddPicture(PicturesPowerUps, "ui_img_powerups", 0, ANY);
#line 86
	items->TimeOfDay = NEW Group(200, PicturesTimeOfDay);
	items->TimeOfDay->SetVariable(mcFeNames::FilterTimeOfDayVar, false);
	items->TimeOfDay->SetNextMethod((Group::NextMethod)&mcFeNetCustomSettings::GetGroupAfterTimeOfDay, this);
	items->TimeOfDay->SetHelpText("Net_Filter_TimeOfDay_Grp_Help");
	items->TimeOfDay->AddOption("RO_Time_Any", "ui_icon_dontcare", ANY, 0, ANY, false);
	items->TimeOfDay->AddOption("RO_Dusk", "ui_icon_time_dusk", 2, 0, 2, false);
	items->TimeOfDay->AddOption("RO_Midnight", "ui_icon_time_midnight", 1, 0, 1, false);
	items->TimeOfDay->AddOption("RO_Dawn", "ui_icon_time_dawn", 0, 0, 0, false);
	items->BigIcons->AddPicture(PicturesTimeOfDay, "ui_img_filter_anytime", 0, ANY);
	items->BigIcons->AddPicture(PicturesTimeOfDay, "ui_img_dusk", 0, 2);
	items->BigIcons->AddPicture(PicturesTimeOfDay, "ui_img_midnight", 0, 1);
	items->BigIcons->AddPicture(PicturesTimeOfDay, "ui_img_dawn", 0, 0);
#line 114
	items->Weather = NEW Group(200, PicturesWeather);
	items->Weather->SetVariable(mcFeNames::FilterWeatherVar, false);
	items->Weather->SetNext(items->TimeOfDay);
	items->Weather->SetHelpText("Net_Filter_Weather_Grp_Help");
	items->Weather->AddOption("RO_Weather_Any", "ui_icon_dontcare", ANY, 0, ANY, false);
	items->Weather->AddOption("RO_Clear", "ui_icon_weather_clear", 0, 0, 0, false);
	items->Weather->AddOption("RO_Rain", "ui_icon_weather_rain", mcRaceConfig::WEATHER_RAIN, 0, mcRaceConfig::WEATHER_RAIN, false);
	items->Weather->AddOption("RO_Fog", "ui_icon_weather_fog", 1, 0, 1, false);
	items->BigIcons->AddPicture(PicturesWeather, "ui_img_filter_anyweather", 0, ANY);
	items->BigIcons->AddPicture(PicturesWeather, "ui_img_clear", 0, 0);
	items->BigIcons->AddPicture(PicturesWeather, "ui_img_rain", 0, mcRaceConfig::WEATHER_RAIN);
	items->BigIcons->AddPicture(PicturesWeather, "ui_img_fog", 0, 1);
#line 136
	items->TeamMode = NEW Group(200, PicturesTeamMode);
	items->TeamMode->SetVariable(mcFeNames::FilterTeamModeVar, false);
	items->TeamMode->SetNext(items->Weather);
	items->TeamMode->SetHelpText("Net_Filter_Teams_Grp_Help");
	items->TeamMode->AddOption("RO_Team_Mode_Any", "ui_icon_dontcare", ANY, 0, ANY, false);
	items->TeamMode->AddOption("RO_Team_Mode_Melee", "ui_icon_noteams", 0, 0, 0, false);
	items->TeamMode->AddOption("RO_Team_Mode_Yes", "ui_icon_differentteams", 2, 0, 2, false);
	items->BigIcons->AddPicture(PicturesTeamMode, "ui_img_teams", 0, ANY);
#line 147
	items->AllowedCars = NEW Group(200, PicturesCars);
	items->AllowedCars->SetVariable(mcFeNames::FilterAllowedCarsVar, false);
	items->AllowedCars->SetNext(items->TeamMode);
	items->AllowedCars->AddOption("FILTER_Cars_Any", "ui_icon_dontcare", mcFeInternet::CARS_ALL, 0, mcFeInternet::CARS_ALL, true);
	items->AllowedCars->AddOption("FILTER_Cars_LA", "ui_icon_losangeles", mcFeInternet::CARS_LA, 0, mcFeInternet::CARS_LA, true);
	items->AllowedCars->AddOption("FILTER_Cars_LA_Paris", "ui_icon_vehicles_la_paris", mcFeInternet::CARS_LA_PARIS, 0, mcFeInternet::CARS_LA_PARIS, true);
	items->AllowedCars->AddOption("FILTER_Cars_LA_Paris_Tokyo", "ui_icon_vehicles_la_paris_tokyo", mcFeInternet::CARS_LA_PARIS_TOKYO, 0,
		mcFeInternet::CARS_LA_PARIS_TOKYO, true);
	items->AllowedCars->AddOption("FILTER_Cars_Paris", "ui_icon_paris", mcFeInternet::CARS_PARIS, 0, mcFeInternet::CARS_PARIS, true);
	items->AllowedCars->AddOption("FILTER_Cars_Paris_Tokyo", "ui_icon_vehicles_paris_tokyo", mcFeInternet::CARS_PARIS_TOKYO, 0,
		mcFeInternet::CARS_PARIS_TOKYO, true);
	items->AllowedCars->AddOption("FILTER_Cars_Tokyo", "ui_icon_tokyo", mcFeInternet::CARS_TOKYO, 0, mcFeInternet::CARS_TOKYO, true);
	items->AllowedCars->AddOption("FILTER_Cars_Motorcycles", "ui_icon_vehicles_motorcycles", mcFeInternet::CARS_BIKES, 0, mcFeInternet::CARS_BIKES, true);
	items->AllowedCars->AddOption("FILTER_Cars_Police", "ui_icon_vp_cop_l", mcFeInternet::CARS_COPS, 0, mcFeInternet::CARS_COPS, true);
	items->AllowedCars->UpdateVariable();
	items->BigIcons->AddPicture(PicturesCars, "ui_img_filter_anyvehicle", 0, mcFeInternet::CARS_ALL);
	items->BigIcons->AddPicture(PicturesCars, "ui_img_filter_lavehicles", 0, mcFeInternet::CARS_LA);
	items->BigIcons->AddPicture(PicturesCars, "ui_img_filter_lpvehicle", 0, mcFeInternet::CARS_LA_PARIS);
	items->BigIcons->AddPicture(PicturesCars, "ui_img_filter_lptvehicle", 0, mcFeInternet::CARS_LA_PARIS_TOKYO);
	items->BigIcons->AddPicture(PicturesCars, "ui_img_filter_parisvehicles", 0, mcFeInternet::CARS_PARIS);
	items->BigIcons->AddPicture(PicturesCars, "ui_img_filter_ptvehicle", 0, mcFeInternet::CARS_PARIS_TOKYO);
	items->BigIcons->AddPicture(PicturesCars, "ui_img_filter_tokyovehicles", 0, mcFeInternet::CARS_TOKYO);
	items->BigIcons->AddPicture(PicturesCars, "ui_img_filter_motorcycles", 0, mcFeInternet::CARS_BIKES);
	items->BigIcons->AddPicture(PicturesCars, "ui_img_filter_cops", 0, mcFeInternet::CARS_COPS);

	for (int city = 0; city < NUM_CITIES; city++) {
		mcCityData &data = CityData[city];
#line 186
		items->Hookmen[city] = NEW Group(500, PicturesHookmen);
		items->Hookmen[city]->SetVariable(mcFeNames::FilterRaceHookmenVar, false);
		items->Hookmen[city]->SetHelpText("Net_Filter_Hookmen_Grp_Help");
		items->Hookmen[city]->AddOption("HM_Hookman_Dont_Care", "ui_icon_dontcare", ANY, 0, ANY, true);
		if (city == mcRaceConfig::CITY_LA || city == mcRaceConfig::CITY_PARIS || city == mcRaceConfig::CITY_TOKYO) {
			items->Hookmen[city]->SetNextMethod((Group::NextMethod)&mcFeNetCustomSettings::GetGroupAfterHookman, this);
			for (int hookman = 0; hookman < data.NumHookmen; hookman++) {
				char text[40];
				char icon[40];
#line 203
				datRef<mcUiFlowControl::SelectionOption> item = NEW mcUiFlowControl::SelectionOption(0);
				formatf(text, sizeof(text), "HM_%s", data.HookmanNames[hookman]);
				item->SetTextFromStringtable(text);
				formatf(icon, sizeof(icon), "ui_icon_ch_%s", data.HookmanNames[hookman]);
				item->SetIcon(icon);
				item->SetPicture((city << 16) + hookman);
				item->SetValue(hookman);
				items->Hookmen[city]->AddOption(item, 0);
				formatf(icon, sizeof(icon), "ui_img_ch_%s", data.HookmanNames[hookman]);
				items->BigIcons->AddPicture(PicturesHookmen, icon, 0, (city << 16) + hookman);
				CreateRaceGroup(items->Races[city * mcCityData::MaxHookmen + hookman], city, hookman, 600, PicturesRace);
			}
		}
	}
	items->BigIcons->AddPicture(PicturesRace, "ui_img_race", 0, ANY);
#line 226
	items->RaceType = NEW Group(200, PicturesRaceType);
	items->RaceType->SetVariable(mcFeNames::FilterRaceTypeVar, false);
	items->RaceType->SetNextMethod((Group::NextMethod)&mcFeNetCustomSettings::GetGroupAfterRaceType, this);
	items->RaceType->SetHelpText("Net_Filter_RaceType_Grp_Help");
	items->RaceType->AddOption("CM_Arcade_Any", "ui_icon_dontcare", ANY, 0, ANY, false);
	items->RaceType->AddOption("CM_Arcade_Original_Races", "ui_icon_arcaderace", FILTER_ARCADE, 0, FILTER_ARCADE, false);
	items->RaceType->AddOption("CM_Arcade_Race_Editor_Races", "ui_icon_editorfiles", FILTER_EDITOR_RACE, 0, FILTER_EDITOR_RACE, false);
	items->RaceType->AddOption("CM_Arcade_Career_Races", "ui_icon_careerrace", FILTER_CAREER, 0, FILTER_CAREER, false);
	items->RaceType->AddOption("CM_Battle_Mode_Capture_The_Flag", "ui_icon_captheflag", FILTER_CTF, 0, FILTER_CTF, false);
	items->RaceType->AddOption("CM_Battle_Mode_Detonation", "ui_icon_detonate", FILTER_DETONATE, 0, FILTER_DETONATE, false);
	items->RaceType->AddOption("CM_Arcade_Cruise_Race", "ui_icon_cruise", FILTER_ROAM, 0, FILTER_ROAM, false);
	items->BigIcons->AddPicture(PicturesRaceType, "ui_img_filter_anyrace", 0, ANY);
	items->BigIcons->AddPicture(PicturesRaceType, "ui_img_cruise", 0, FILTER_ROAM);
	items->BigIcons->AddPicture(PicturesRaceType, "ui_img_arcaderaces", 0, FILTER_ARCADE);
	items->BigIcons->AddPicture(PicturesRaceType, "ui_img_playerraces", 0, FILTER_EDITOR_RACE);
	items->BigIcons->AddPicture(PicturesRaceType, "ui_img_careerraces", 0, FILTER_CAREER);
	items->BigIcons->AddPicture(PicturesRaceType, "ui_img_capturetheflag", 0, FILTER_CTF);
	items->BigIcons->AddPicture(PicturesRaceType, "ui_img_detonate", 0, FILTER_DETONATE);
#line 246
	items->City = NEW Group(200, PicturesCity);
	items->City->SetVariable(mcFeNames::FilterCityVar, false);
	items->City->SetNext(items->RaceType);
	items->City->SetHelpText("Net_Filter_City_Grp_Help");
	option = items->City->AddOption("CM_City_Any", "ui_icon_dontcare", ANY, 0, ANY, false).Option;
	option = items->City->AddOption("CM_losangeles", "ui_icon_losangeles", mcRaceConfig::CITY_LA, 0, mcRaceConfig::CITY_LA, false).Option;
	option = items->City->AddOption("CM_paris", "ui_icon_paris", mcRaceConfig::CITY_PARIS, 0, mcRaceConfig::CITY_PARIS, false).Option;
	option = items->City->AddOption("CM_tokyo", "ui_icon_tokyo", mcRaceConfig::CITY_TOKYO, 0, mcRaceConfig::CITY_TOKYO, false).Option;
	items->BigIcons->AddPicture(PicturesCity, "ui_img_filter_anycity", 0, ANY);
	items->BigIcons->AddPicture(PicturesCity, "ui_img_losangeles", 0, mcRaceConfig::CITY_LA);
	items->BigIcons->AddPicture(PicturesCity, "ui_img_paris", 0, mcRaceConfig::CITY_PARIS);
	items->BigIcons->AddPicture(PicturesCity, "ui_img_tokyo", 0, mcRaceConfig::CITY_TOKYO);

	flowControl->SetFirstGroup(items->City);
	items->BigIcons->PrepareForUsage();
}

// The same code as in mcFeRaceOptions.
// 0x004324E0
void mcFeNetCustomSettings::UpdateCarLocks(datRef<Group> cars)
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

// 0x004317C0
void mcFeNetCustomSettings::Update()
{
	if (IsActive()) {
		mcUiGroup::Update();
		UpdatePerimeter();
	}
}

// 0x004317E0
void mcFeNetCustomSettings::UpdateLocks()
{
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	mcFeNetCustomSettingsWidgets *items = Items;
	items->City->FindOption(mcRaceConfig::CITY_LA)->Disabled = !progress->IsCityOpen(mcRaceConfig::CITY_LA, false);
	items->City->FindOption(mcRaceConfig::CITY_PARIS)->Disabled = !progress->IsCityOpen(mcRaceConfig::CITY_PARIS, false);
	items->City->FindOption(mcRaceConfig::CITY_TOKYO)->Disabled = !progress->IsCityOpen(mcRaceConfig::CITY_TOKYO, false);
	UpdateCarLocks(items->AllowedCars);
}

// 0x004318B0
void mcFeNetCustomSettings::Show()
{
	UpdateLocks();
	Items->FlowControl->Reset();
	Items->Menu->Show();
	Items->IconMenu->Show();
	Items->BigIcons->Show();
}

// 0x004318F0
void mcFeNetCustomSettings::CreateWidgets()
{
#line 38
	mcFeNetCustomSettingsWidgets *items = Items = NEW mcFeNetCustomSettingsWidgets;
	mcUiGroup::CreateWidgets();
	Input->AddReceiver(this, uiInputExtra2, &uiWidget::ReceiveEvent);
#line 47
	items->FlowControl = NEW mcUiFlowControl;
#line 49
	items->Menu = NEW mcFeCentralMenu(mcFeNames::NetworkSettingsMenu, 10);
	items->Menu->SetFlowControl(items->FlowControl);
#line 52
	items->IconMenu = NEW mcFeIconMenu(mcFeNames::NetworkSettingsIconMenu, 0);
	items->IconMenu->SetFlowControl(items->FlowControl);
	items->IconMenu->SetPerimeter(HUB->GetPerimeter());
#line 56
	items->BigIcons = NEW mcFeBigIcons(mcFeNames::NetworkSettingsBigIcons, 30);
	items->BigIcons->SetFlowControl(items->FlowControl);
#line 59
	items->Navigator = NEW mcUiNavigator(mcFeNames::NetworkSettingsNavigator, items->FlowControl, (const uiRef<mcUiCentralMenu> &)items->Menu,
		(const uiRef<mcUiIconMenu> &)items->IconMenu, (const uiRef<mcUiIconBase> &)items->BigIcons);
	items->Navigator->SetInput(Input);
	CreateGroups(items->FlowControl);
	items->FlowControl->Reset();
}

// 0x004235F0, the same code as in other screens
void mcFeNetCustomSettings::DeleteWidgets()
{
	Items.Release();
	mcUiGroup::DeleteWidgets();
}

// 0x00431B80
void mcFeNetCustomSettings::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcUiGroup::HandleEvent(sender, event, data);
	if (event == uiInputAccept) {
		if (AcceptsInput()) {
			uiRef<uiVariable> role = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::InternetRoleVar, "uiVariable"));
			if (role->GetInteger() == 4)
				HUB->Open(mcFEHub::ScreenQuickMatch);
			else
				HUB->Open(mcFEHub::ScreenHostSelect);
		}
	} else if (event == uiInputCancel) {
		if (AcceptsInput())
			HUB->Back();
	}
	if (event == uiInputExtra2 && AcceptsInput() && Items->FlowControl->CurrentGroup->GetHelpText())
		HUB->GetHelpPopup()->Open(Items->FlowControl->CurrentGroup->GetHelpText());
}
