// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/quickmatchscreen.h"
#include "mcfe/heading.h"
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcfe/listmenu.h"
#include "mcfe/mainmenu.h"
#include "mcfe/msgbox.h"
#include "mcfe/names.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "core/new.h"
#include "core/output.h"
#include "data/unicode.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "ui/base.h"
#include "ui/variable.h"

#include <stdio.h>


// #line gives an allocation its original line number, which the exe holds.

// What is known of one game, a line for each setting. The name is ours.
class mcFeQuickMatchListMenu : public mcFeListMenu {
public:
	mcFeQuickMatchListMenu(const char *name, int priority);
	~mcFeQuickMatchListMenu();

	void AddMatch(const wchar_t *name, int city, int type, int hookman, int race, int team, int timeOfDay, int weather, int powerUps, int cars,
		bool voice, int numPlayers, int maxPlayers);

private:
	void AddLine(__int64 key, const wchar_t *label, const char *text);
	void AddLine(__int64 key, const wchar_t *label, const wchar_t *text);
};

class mcFeQuickMatchWidgets : public datRefCount {
public:
	uiRef<mcFeHeading> Heading;          // +0x08
	uiRef<mcFeQuickMatchListMenu> List;  // +0x0C
	uiRef<mcFeMsgBox> HostBox;           // +0x10
};

// 0x0043E120
mcFeQuickMatchListMenu::mcFeQuickMatchListMenu(const char *name, int priority)
	: mcFeListMenu(name, 2, 12, priority, true, "navigator_largest", false)
{
	SetTextColumn(0, 20);
	SetTextColumn(1, 40);
	SetColor(ColorCursor, Colors[ColorRegular]);
}

// 0x0043E180
mcFeQuickMatchListMenu::~mcFeQuickMatchListMenu()
{
}

// 0x0043E190
void mcFeQuickMatchListMenu::AddLine(__int64 key, const wchar_t *label, const char *text)
{
	USES_UNICODE;
	Item *item = AddItem(key, 0);
	SetText(item, 0, label);
	SetText(item, 1, UNICODE_COPY(text));
}

// 0x0043E210
void mcFeQuickMatchListMenu::AddLine(__int64 key, const wchar_t *label, const wchar_t *text)
{
	Item *item = AddItem(key, 0);
	SetText(item, 0, label);
	SetText(item, 1, text);
}

// 0x0043E250
mcFeQuickMatchScreen::mcFeQuickMatchScreen(const char *name, int priority) : mcUiGroup(name, priority, 0)
{
}

// 0x0043E300
void mcFeQuickMatchScreen::Hide()
{
	Items->Heading->Hide(false);
	Items->List->Hide();
	Visible = false;
}

// 0x00421A10, the same code as in other screens
void mcFeQuickMatchScreen::Draw()
{
	mcUiGroup::Draw();
	mcFeInternet::Draw();
}

// 0x0043E330
bool mcFeQuickMatchScreen::IsMoving()
{
	return Items->Heading->IsMoving() || Items->List->IsMoving();
}

// 0x0043E360
bool mcFeQuickMatchScreen::AcceptsInput()
{
	return !IsMoving() && Items->List->IsIdle();
}

// 0x0043E3B0
void mcFeQuickMatchListMenu::AddMatch(const wchar_t *name, int city, int type, int hookman, int race, int team, int timeOfDay, int weather,
	int powerUps, int cars, bool voice, int numPlayers, int maxPlayers)
{
	char text[100];
	Clear(true);
	AddLine(0, STRINGTABLE.Get("QM_Host")->GetText(), name);
	sprintf(text, "%d/%d", numPlayers, maxPlayers);
	AddLine(1, STRINGTABLE.Get("QM_NumPlayers")->GetText(), text);
	int cityIndex;
	switch (city) {
		case 0:
			strcpy(text, "LA");
			cityIndex = 0;
			break;
		case 1:
			strcpy(text, "Paris");
			cityIndex = 1;
			break;
		case 2:
			strcpy(text, "Tokyo");
			cityIndex = 2;
			break;
		default:
			text[0] = 0;
			cityIndex = 13;
			break;
	}
	AddLine(2, STRINGTABLE.Get("QM_City")->GetText(), text);
	switch (type) {
		case 0:
			strcpy(text, "QM_Arcade");
			break;
		case 1:
			strcpy(text, "QM_Checkpoint");
			break;
		case 2:
			strcpy(text, "QM_RaceEditor");
			break;
		case 3:
			strcpy(text, "QM_BattleModes");
			break;
		case 4:
			strcpy(text, "QM_Cruise");
			break;
		case 5:
			strcpy(text, "QM_CaptureTheFlag");
			break;
		case 6:
			strcpy(text, "QM_Detonate");
			break;
		default:
			text[0] = 0;
			break;
	}
	AddLine(3, STRINGTABLE.Get("QM_RaceType")->GetText(), STRINGTABLE.Get(text)->GetText());
	if (type == 1) {
		mcCityData &data = CityData[cityIndex];
		if (mcConfig::FindHookman(cityIndex, race, hookman)) {
			formatf(text, sizeof(text), "HM_%s", data.HookmanNames[hookman]);
			const wchar_t *hookmanText = STRINGTABLE.Get(text)->GetText();
			const wchar_t *hookmanName = wcschr(hookmanText, L':');
			if (!hookmanName)
				hookmanName = hookmanText;
			else
				hookmanName += 2;
			AddLine(4, STRINGTABLE.Get("QM_RaceHookman")->GetText(), hookmanName);
			formatf(text, sizeof(text), "CM_%s", data.RaceNames[race]);
			const wchar_t *raceText = STRINGTABLE.Get(text)->GetText();
			const wchar_t *raceName = wcschr(raceText, L':');
			if (!raceName)
				raceName = raceText;
			else
				raceName += 2;
			AddLine(5, STRINGTABLE.Get("QM_RaceIndex")->GetText(), raceName);
		}
	}
	switch (team) {
		case 0:
			strcpy(text, "QM_Team_Mode_Melee");
			break;
		case 2:
		case 3:
			strcpy(text, "QM_Team_Mode_Opposing");
			break;
		case 1:
			strcpy(text, "QM_Team_Mode_Cooperative");
			break;
		default:
			text[0] = 0;
			break;
	}
	if (text[0]) {
		AddLine(6, STRINGTABLE.Get("QM_TeamType")->GetText(), STRINGTABLE.Get(text)->GetText());
	}
	switch (timeOfDay) {
		case 0:
			strcpy(text, "QM_Dawn");
			break;
		case 1:
			strcpy(text, "QM_Midnight");
			break;
		case 2:
			strcpy(text, "QM_Dusk");
			break;
		default:
			text[0] = 0;
			break;
	}
	AddLine(7, STRINGTABLE.Get("QM_TimeOfDay")->GetText(), STRINGTABLE.Get(text)->GetText());
	switch (weather) {
		case 0:
			strcpy(text, "QM_Clear");
			break;
		case 1:
			strcpy(text, "QM_Fog");
			break;
		case 2:
			strcpy(text, "QM_Rain");
			break;
		default:
			text[0] = 0;
			break;
	}
	AddLine(8, STRINGTABLE.Get("QM_Weather")->GetText(), STRINGTABLE.Get(text)->GetText());
	switch (powerUps) {
		case 0:
			strcpy(text, "QM_PowerUpsMode_None");
			break;
		case 1:
			strcpy(text, "QM_PowerUpsAct_Player_Activated");
			break;
		case 2:
			strcpy(text, "QM_PowerUpsAct_Instant_Activated");
			break;
		case 3:
			strcpy(text, "QM_PowerUpsAct_Smash_Transfer");
			break;
		default:
			text[0] = 0;
			break;
	}
	AddLine(9, STRINGTABLE.Get("QM_PowerUps")->GetText(), STRINGTABLE.Get(text)->GetText());
	switch (cars) {
		case mcFeInternet::CARS_ALL:
			strcpy(text, "CM_Net_Cars_All");
			break;
		case mcFeInternet::CARS_LA:
			strcpy(text, "CM_Net_Cars_LA");
			break;
		case mcFeInternet::CARS_PARIS:
			strcpy(text, "CM_Net_Cars_Paris");
			break;
		case mcFeInternet::CARS_TOKYO:
			strcpy(text, "CM_Net_Cars_Tokyo");
			break;
		case mcFeInternet::CARS_LA_PARIS:
			strcpy(text, "CM_Net_Cars_LA_Paris");
			break;
		case mcFeInternet::CARS_PARIS_TOKYO:
			strcpy(text, "CM_Net_Cars_Paris_Tokyo");
			break;
		case mcFeInternet::CARS_LA_PARIS_TOKYO:
			strcpy(text, "CM_Net_Cars_LA_Paris_Tokyo");
			break;
		case mcFeInternet::CARS_BIKES:
			strcpy(text, "CM_Net_Cars_Motorcycles");
			break;
		case mcFeInternet::CARS_COPS:
			strcpy(text, "CM_Net_Cars_Police");
			break;
		default:
			text[0] = 0;
			break;
	}
	// The text of the table is "...: name".
	const wchar_t *carsText = STRINGTABLE.Get(text)->GetText();
	const wchar_t *carsName = wcschr(carsText, L':');
	if (!carsName)
		carsName = carsText;
	else
		carsName += 2;
	AddLine(10, STRINGTABLE.Get("QM_AllowedCars")->GetText(), carsName);
	AddLine(11, STRINGTABLE.Get("QM_AllowVoiceMask")->GetText(), STRINGTABLE.Get(voice ? "QM_Voice" : "QM_NoVoice")->GetText());
}

// 0x0043EC20
void mcFeQuickMatchScreen::DeleteWidgets()
{
	Items.Release();
	mcUiGroup::DeleteWidgets();
}

// 0x0043EC40
void mcFeQuickMatchScreen::UpdatePerimeter()
{
	mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
	const char *accept = "";
	const char *cancel = "";
	const char *cable = "";
	if (!NETMGR->GetNetworkAvailable())
		cable = "net_cable_disconnected";
	if (!IsMoving() && State != StateNoMatches) {
		accept = "BT_Accept";
		cancel = "BT_back_to_previous_screen";
	}
	perimeter->SetButton(mcUiPerimeter::Button2, cable, true, 0, 0, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::ButtonAccept, accept, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::ButtonCancel, cancel, true, this, uiInputCancel, &uiWidget::ReceiveEvent);
}

// The original passes on whether the game has a password, and the list shows that as whether the players can talk.
// 0x0043ED30
void mcFeQuickMatchScreen::Update()
{
	if (IsActive()) {
		UpdatePerimeter();
		if (State == StateSearching && !mcFeInternet::IsSearching()) {
			if (mcFeInternet::GetNumMatches() == 0) {
				Items->HostBox->SetText("QM_NoHostsAvailable", "IO_Yes", AnswerHost, "IO_No", AnswerBack, 0, 0, 0, 0);
				Items->HostBox->Select(AnswerHost);
				Items->HostBox->Show();
				State = StateNoMatches;
			} else {
				State = StateList;
			}
		}
		if (State == StateList) {
			if (Visible && Match < mcFeInternet::GetNumMatches()) {
				Items->List->AddMatch(mcFeInternet::GetMatchName(Match), mcFeInternet::GetMatchCity(Match), mcFeInternet::GetMatchType(Match),
					mcFeInternet::GetMatchHook(Match), mcFeInternet::GetMatchRace(Match), mcFeInternet::GetMatchTeam(Match),
					mcFeInternet::GetMatchTimeOfDay(Match), mcFeInternet::GetMatchWeather(Match), mcFeInternet::GetMatchPowerups(Match),
					mcFeInternet::GetMatchCars(Match), mcFeInternet::MatchHasPassword(Match), mcFeInternet::GetMatchNumPlayers(Match),
					mcFeInternet::GetMatchMaxPlayers(Match));
			} else {
				Items->List->Clear(true);
			}
		}
		mcUiGroup::Update();
	}
}

// 0x0043EEB0
void mcFeQuickMatchScreen::Search()
{
	uiBase *base = uiBase::Get();
	uiRef<uiVariable> customized = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::IsRaceCustomizedVar, "uiVariable"));
	int car = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Player1Car, "uiVariable"))->GetInteger();
	int city = -1;
	int type = -1;
	int hookman = -1;
	int race = -1;
	int team = -1;
	int timeOfDay = -1;
	int weather = -1;
	int powerUps = -1;
	int cars = -1;
	if (customized->GetInteger() == 1) {
		uiRef<uiVariable> cityVariable = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterCityVar, "uiVariable"));
		uiRef<uiVariable> typeVariable = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterRaceTypeVar, "uiVariable"));
		uiRef<uiVariable> hookmanVariable = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterRaceHookmenVar, "uiVariable"));
		uiRef<uiVariable> raceVariable = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterRaceIndexVar, "uiVariable"));
		uiRef<uiVariable> teamVariable = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterTeamModeVar, "uiVariable"));
		uiRef<uiVariable> timeOfDayVariable = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterTimeOfDayVar, "uiVariable"));
		uiRef<uiVariable> weatherVariable = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterWeatherVar, "uiVariable"));
		uiRef<uiVariable> powerUpsVariable = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterPowerUpsModeVar, "uiVariable"));
		uiRef<uiVariable> carsVariable = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterAllowedCarsVar, "uiVariable"));
		city = cityVariable->GetInteger();
		type = typeVariable->GetInteger();
		if (type == 1) {
			hookman = hookmanVariable->GetInteger();
			if (hookman != -1)
				race = raceVariable->GetInteger();
		}
		team = teamVariable->GetInteger();
		timeOfDay = timeOfDayVariable->GetInteger();
		weather = weatherVariable->GetInteger();
		powerUps = powerUpsVariable->GetInteger();
		cars = carsVariable->GetInteger();
	}
	Unknown5C3560();
	mcFeInternet::FindMatches(car, city, type, hookman, race, team, timeOfDay, weather, powerUps, cars, false);
	Match = 0;
	State = StateSearching;
}

// 0x0043F1E0
mcFeQuickMatchScreen::~mcFeQuickMatchScreen()
{
	DeleteWidgets();
}

// 0x0043F210
void mcFeQuickMatchScreen::Show()
{
	Items->Heading->Show(false);
	Items->List->Show();
	Visible = true;
	State = StateList;
	Unknown5C3560();
	Search();
}

// 0x0043F270
void mcFeQuickMatchScreen::CreateWidgets()
{
#line 77
	mcFeQuickMatchWidgets *items = Items = NEW mcFeQuickMatchWidgets;
	mcUiGroup::CreateWidgets();
#line 81
	items->Heading = NEW mcFeHeading("QuickMatch_Heading", "NetQuickmatch_Heading", 10);
#line 83
	items->List = NEW mcFeQuickMatchListMenu("QuickMatchList", 10);
#line 86
	items->HostBox = NEW mcFeMsgBox("MessageBox_Host_Game", -100);
	items->HostBox->AddReceiver(this, mcFeMsgBoxClosed, &uiWidget::ReceiveEvent);
}

// 0x0043F400
void mcFeQuickMatchScreen::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcUiGroup::HandleEvent(sender, event, data);
	mcFEHub *hub = HUB;
	if (State == StateNoMatches) {
		if (event == mcFeMsgBoxClosed) {
			switch (static_cast<uiItemEventData &>(*data).Value) {
				case AnswerHost:
					State = StateLeaving;
					hub->SetupQuickMatch();
					hub->Back();
					break;
				case AnswerBack: {
					State = StateLeaving;
					uiRef<uiVariable> role = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::InternetRoleVar, "uiVariable"));
					role->SetInteger(INTERNET_QUICK_MATCH);
					hub->Back();
					break;
				}
			}
			Input->SetActive(true);
			Input->Reset();
		}
	} else if ((event == uiInputCancel || event == uiInputSelect) && AcceptsInput()) {
		uiRef<uiVariable> role = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::InternetRoleVar, "uiVariable"));
		role->SetInteger(INTERNET_QUICK_MATCH);
		hub->Back();
	} else if ((event == uiInputAccept || event == uiInputStart) && AcceptsInput()) {
		int match = Match;
		if (match < mcFeInternet::GetNumMatches()) {
			mcFeInternet::ChosenMatch = match;
			uiRef<uiVariable> role = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::InternetRoleVar, "uiVariable"));
			role->SetInteger(INTERNET_JOIN);
			hub->GetMainMenu()->SelectFromVariables();
			hub->Open(mcFEHub::ScreenHostSelect);
		}
	} else if (event == uiInputUp) {
		if (AcceptsInput() && mcFeInternet::GetNumMatches() > 0)
			Match = (mcFeInternet::GetNumMatches() + Match - 1) % mcFeInternet::GetNumMatches();
	} else if (event == uiInputDown) {
		if (AcceptsInput() && mcFeInternet::GetNumMatches() > 0)
			Match = (Match + 1) % mcFeInternet::GetNumMatches();
	} else if (event == uiInputSelect) {
		if (AcceptsInput())
			Search();
	}
}
