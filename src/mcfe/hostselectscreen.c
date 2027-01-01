// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/hostselectscreen.h"
#include "core/new.h"
#include "core/output.h"
#include "core/time.h"
#include "data/parser.h"
#include "data/string.h"
#include "data/timemgr.h"
#include "data/unicode.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcfe/heading.h"
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcfe/keyboard.h"
#include "mcfe/listmenu.h"
#include "mcfe/msgbox.h"
#include "mcfe/names.h"
#include "mcgame/mcdata.h"
#include "mcgame/options.h"
#include "mcgame/netmgr.h"
#include "mcgame/progressmanager.h"
#include "net/netaddress.h"
#include "ui/base.h"
#include "ui/input.h"
#include "ui/text.h"
#include "ui/variable.h"


static int NatUpdateCount;               // 0x006957C4, for the message about it

// #line gives an allocation its original line number, which the exe holds.

class mcFeHostSelectWidgets : public datRefCount {
public:
	uiRef<mcFeHeading> Heading;          // +0x08
	uiRef<mcFeHostListMenu> List;        // +0x0C
	uiRef<uiInput> KeyboardInput;        // +0x10, used while the keyboard is on the screen
	uiRef<mcFeKeyboard> Keyboard;        // +0x14, for the password
	uiRef<mcFeMsgBox> ConnectingBox;     // +0x18
	uiRef<mcFeMsgBox> ErrorBox;          // +0x1C
	uiRef<uiTranslatedText> SearchingText;	// +0x20
	uiRef<uiTranslatedText> NoGamesText; // +0x24
	uiRef<mcFeHeading> PasswordHeading;  // +0x28
};

// Whether the player has the city of the match and a car for it.
// 0x00435C30
static bool IsMatchUnlocked(int match)
{
	mcUnlocking &progress = PROGRESSMGR->Progress;
	if (!progress.IsCityOpen(mcFeInternet::GetMatchCity(match), false))
		return false;
	int car;
	switch (mcFeInternet::GetMatchCars(match)) {
		case mcFeInternet::CARS_LA:
			for (car = 0; car <= 9; car++) {
				if (progress.IsCarUnlocked(car))
					return true;
			}
			return false;
		case mcFeInternet::CARS_PARIS:
			for (car = 10; car <= 18; car++) {
				if (progress.IsCarUnlocked(car))
					return true;
			}
			return false;
		case mcFeInternet::CARS_TOKYO:
			for (car = 19; car <= 28; car++) {
				if (progress.IsCarUnlocked(car))
					return true;
			}
			return false;
		case mcFeInternet::CARS_LA_PARIS:
			for (car = 0; car <= 18; car++) {
				if (progress.IsCarUnlocked(car))
					return true;
			}
			return false;
		case mcFeInternet::CARS_PARIS_TOKYO:
			for (car = 10; car <= 28; car++) {
				if (progress.IsCarUnlocked(car))
					return true;
			}
			return false;
		case mcFeInternet::CARS_LA_PARIS_TOKYO:
			for (car = 0; car <= 28; car++) {
				if (progress.IsCarUnlocked(car))
					return true;
			}
			return false;
		case mcFeInternet::CARS_BIKES:
			return progress.IsCarUnlocked(6) || progress.IsCarUnlocked(15) || progress.IsCarUnlocked(24);
		case mcFeInternet::CARS_COPS:
			return progress.IsCarUnlocked(31) || progress.IsCarUnlocked(29) || progress.IsCarUnlocked(30);
		default:
			return true;
	}
}

// 0x00435DB0
void mcFeHostSelectScreen::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
	char name[100];
	formatf(name, sizeof(name), "mSearchingColor");
	parser.AddValue(name, &SearchingColor);
	formatf(name, sizeof(name), "mNoGamesColor");
	parser.AddValue(name, &NoGamesColor);
	formatf(name, sizeof(name), "TextShadowColor");
	parser.AddValue(name, &TextShadowColor);
	formatf(name, sizeof(name), "TextScale");
	parser.AddValue(name, &TextScale);
	formatf(name, sizeof(name), "ShadowOffsetX");
	parser.AddValue(name, &ShadowOffsetX);
	formatf(name, sizeof(name), "ShadowOffsetY");
	parser.AddValue(name, &ShadowOffsetY);
	SearchingAnimConfig.FileIO(parser, "mSearchingAnimConfig");
	NoGamesAnimConfig.FileIO(parser, "mNoGamesAnimConfig");
}

// 0x00435F00
mcFeHostSelectScreen::mcFeHostSelectScreen(const char *name, int priority)
	: mcUiGroup(name, priority, 0),
	SearchingColor(1.0f, 1.0f, 1.0f, 1.0f),
	NoGamesColor(1.0f, 1.0f, 1.0f, 1.0f),
	TextShadowColor(1.0f, 1.0f, 1.0f, 1.0f),
	SearchingFade(&SearchingAnimConfig),
	NoGamesFade(&NoGamesAnimConfig),
	TextScale(1.0f),
	ShadowOffsetX(3),
	ShadowOffsetY(3),
	VisibleText(TextNone),
	SearchByName(false),
	JoinTime(0.0f),
	ConnectingShown(false),
	AnyPassword(false),
	NatMatch(-1),
	BadCarMatch(-1),
	PasswordMatch(-1),
	SelectedMatch(-1),
	AcceptSound(0)
{
}

// 0x00436080
void mcFeHostSelectScreen::Hide()
{
	SearchingFade.Hide(false);
	NoGamesFade.Hide(false);
	Items->Heading->Hide(false);
	VisibleText = TextNone;
	Items->List->Hide();
	mcFeInternet::StopSearch();
	if (ConnectingShown) {
		Items->ConnectingBox->Hide();
		Input->SetActive(true);
		ConnectingShown = false;
	}
}

// 0x00436100
bool mcFeHostSelectScreen::IsMoving()
{
	bool moving = Items->Heading->IsMoving();
	moving |= Items->List->IsMoving();
	moving |= SearchingFade.IsMoving();
	moving |= NoGamesFade.IsMoving();
	return moving;
}

// 0x00421A10, the same code as in other screens
void mcFeHostSelectScreen::Draw()
{
	mcUiGroup::Draw();
	mcFeInternet::Draw();
}

// 0x00436140
bool mcFeHostSelectScreen::AcceptsInput()
{
	return !IsMoving() && Items->List->IsIdle();
}

// 0x00436170
void mcFeHostSelectScreen::JoinMatch(int match, const char *password)
{
	mcFEHub *hub = HUB;
	if (mcFeInternet::GetNumMatches() <= match) {
		Errorf("mcFeHostSelectScreen::JoinMatch - invalid selection");
		return;
	}
	if (mcFeInternet::IsNatEnabled() && mcFeInternet::MatchNeedsNat(match)) {
		mcFeInternet::StartNat(match);
		State = StateNat;
		Items->List->SetInput(0);
		JoinTime = datTimeManager::GetElapsedTime();
		NatMatch = match;
		Items->ConnectingBox->SetText("HS_Connecting", "IO_Cancel", 1, 0, 0, 0, 0, 0, 0);
		Items->ConnectingBox->Select(1);
		Items->ConnectingBox->Show();
		Input->SetActive(false);
		ConnectingShown = true;
	} else {
		netAddress address;
		if (mcFeInternet::GetMatchAttributeAddress(match, &address) == mcFeInternet::RESULT_OK) {
			char text[32];
			Displayf("Attempting to join host at %s", address.GetString(text));
			NETMGR->SetPublicIP(mcFeInternet::GetPublicIP());
			NETMGR->SetRanked(true);
			NETMGR->Join(address, Options.UserName, 0, 0, password);
			State = StateJoining;
			Items->List->SetInput(0);
			JoinTime = datTimeManager::GetElapsedTime();
			ConnectingShown = false;
		} else
			Warningf("GetMatchAttributeAddress failed");
		if (!password) {
			if (ConnectingShown) {
				Items->ConnectingBox->Hide();
				Input->SetActive(true);
				ConnectingShown = false;
			}
			mcFeInternet::MatchJoined(match);
			hub->Open(mcFEHub::ScreenWaitForPlayers);
			State = StateJoined;
		}
	}
}

// 0x00436370
void mcFeHostSelectScreen::NetworkingPostQuit(int peer, int reason, bool wasHost)
{
	switch (reason) {
		case QUIT_PASSWORD_WRONG:
			State = StateWrongPassword;
			NETMGR->Reset();
			Items->ErrorBox->SetText("HS_BadPasswordMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			Items->ErrorBox->Select(1);
			Items->ErrorBox->Show();
			Input->SetActive(false);
			break;
		case QUIT_GAME_CLOSED:
			State = StateError;
			NETMGR->Reset();
			Items->ErrorBox->SetText("HS_SessionSealedMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			Items->ErrorBox->Select(1);
			Items->ErrorBox->Show();
			Input->SetActive(false);
			break;
		case QUIT_GAME_FULL:
			State = StateError;
			NETMGR->Reset();
			Items->ErrorBox->SetText("HS_SessionFullMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			Items->ErrorBox->Select(1);
			Items->ErrorBox->Show();
			Input->SetActive(false);
			break;
		case QUIT_NOT_HOSTING:
			State = StateError;
			NETMGR->Reset();
			Items->ErrorBox->SetText("HS_NotHostingMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			Items->ErrorBox->Select(1);
			Items->ErrorBox->Show();
			Input->SetActive(false);
			break;
		case QUIT_EJECTED:
			State = StateError;
			NETMGR->Reset();
			Items->ErrorBox->SetText("HS_EjectedMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			Items->ErrorBox->Select(1);
			Items->ErrorBox->Show();
			Input->SetActive(false);
			break;
		default:
			State = StateError;
			NETMGR->Reset();
			Items->ErrorBox->SetText("HS_ConnectionDeniedMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			Items->ErrorBox->Select(1);
			Items->ErrorBox->Show();
			Input->SetActive(false);
			break;
	}
}

// 0x00436520
int mcFeHostSelectScreen::GetSelectedMatch()
{
	if (mcFeInternet::GetNumMatches() == 0)
		return -1;
	__int64 key = Items->List->GetCursorKey();
	for (int i = 0; i < mcFeInternet::GetNumMatches(); i++) {
		if (mcFeInternet::GetMatchMaxPlayers(i) && key == mcFeInternet::GetMatchID(i))
			return i;
	}
	return -1;
}

// 0x004365A0
mcFeHostSelectScreen::~mcFeHostSelectScreen()
{
	Items.Release();
	delete AcceptSound;
}

// 0x004365E0
void mcFeHostSelectScreen::SelectMatch(int match)
{
	SelectedMatch = -1;
	int networkType = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::NetworkTypeVar, "uiVariable"))->GetInteger();
	if (match >= 0 && match < mcFeInternet::GetNumMatches()) {
		if (!NETMGR->GetNetworkAvailable()) {
			Errorf("Cannot select game because cable disconnected?");
			return;
		}
		if (networkType == mcFEHub::NETWORK_LAN) {
			JoinMatch(match, 0);
			return;
		}
		if (!mcFeInternet::HasMatchSettings(match)) {
			Errorf("Cannot select game because we don't yet know its filter settings");
			return;
		}
		SelectedMatch = match;
		if (SearchByName && !IsMatchUnlocked(match)) {
			State = StateLocked;
			NETMGR->Reset();
			Items->ErrorBox->SetText("HS_NotUnlockedMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			Items->ErrorBox->Select(1);
			Items->ErrorBox->Show();
			Input->SetActive(false);
			return;
		}
		Items->Keyboard->SetText("");
		int car = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Player1Car, "uiVariable"))->GetInteger();
		if (mcFeInternet::IsCarAllowed(mcFeInternet::GetMatchCars(match), car)) {
			State = StateCheckPassword;
		} else {
			BadCarMatch = mcFeInternet::GetMatchID(match);
			State = StateShowBadCar;
		}
	} else
		Errorf("Selected race as it was disappearing - matchIndex=%d", match);
}

// 0x004367C0
void mcFeHostSelectScreen::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcUiGroup::HandleEvent(sender, event, data);
	mcFeHostSelectWidgets *items = Items;
	bool leave = false;
	switch (State) {
		case StateList:
			if (event == uiInputCancel) {
				if (AcceptsInput()) {
					leave = true;
				}
			} else if (event == uiInputAccept) {
				if (AcceptsInput() && items->List->HasCursor()) {
					int match = GetSelectedMatch();
					unsigned __int64 key = items->List->GetCursorKey();
					Displayf("User selected listIndex %d, matchIndex %d, id is 0x%08X %08X", items->List->GetCursorRow(), match,
						(unsigned int)(key >> 32), (unsigned int)key);
					SelectMatch(match);
				}
			} else if (event == mcUiListMenuClicked) {
				if (AcceptsInput()) {
					mcFeHostListMenu *list = items->List;
					if (list->HasCursor() && static_cast<uiItemEventData &>(*data).Index == list->GetCursorRow())
						HandleEvent(sender, uiInputAccept, data);
				}
			}
			break;
		case StateBadCar:
			if (event == mcFeMsgBoxClosed) {
				__int64 key = 0;
				if (mcFeInternet::GetNumMatches() > 0) {
					int match = SelectedMatch;
					key = mcFeInternet::GetMatchID(match);
				}
				if (BadCarMatch == key) {
					switch (static_cast<uiItemEventData &>(*data).Value) {
						case 1:
							{
								int match = SelectedMatch;
								if (match >= 0) {
									Input->SetActive(true);
									Input->Reset();
									State = StateCheckPassword;
									mcFeInternet::ChooseAllowedCar(mcFeInternet::GetMatchCars(match));
								}
							}
							break;
						case 2:
							Input->SetActive(true);
							Input->Reset();
							Items->List->SetInput(Input);
							State = StateList;
							break;
					}
					BadCarMatch = -1;
				} else {
					State = StateError;
					NETMGR->Reset();
					Items->ErrorBox->SetText("HS_ConnectionFailedMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
					Items->ErrorBox->Select(1);
					Items->ErrorBox->Show();
					Input->SetActive(false);
					BadCarMatch = -1;
				}
			}
			break;
		case StatePassword:
			if (event == mcUiKeyboardAccepted) {
				if (items->Keyboard->GetText()[0]) {
					__int64 key = 0;
					if (mcFeInternet::GetNumMatches() > 0) {
						int match = GetSelectedMatch();
						key = mcFeInternet::GetMatchID(match);
					}
					if (PasswordMatch == key) {
						items->KeyboardInput->SetActive(false);
						items->Keyboard->Hide(false);
						HUB->GetColors()->SetMessageMode(false, true);
						items->PasswordHeading->Hide(false);
						Input->Reset();
						Input->SetActive(true);
						State = StateJoin;
					} else {
						items->KeyboardInput->SetActive(false);
						items->Keyboard->Hide(false);
						HUB->GetColors()->SetMessageMode(false, true);
						items->PasswordHeading->Hide(false);
						Input->Reset();
						Input->SetActive(true);
						State = StateError;
						NETMGR->Reset();
						Items->ErrorBox->SetText("HS_HostLeftMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
						Items->ErrorBox->Select(1);
						Items->ErrorBox->Show();
						Input->SetActive(false);
						PasswordMatch = -1;
					}
				}
			} else if (event == mcUiKeyboardCancelled) {
				items->KeyboardInput->SetActive(false);
				items->Keyboard->Hide(false);
				HUB->GetColors()->SetMessageMode(false, true);
				items->PasswordHeading->Hide(false);
				Input->Reset();
				Input->SetActive(true);
				State = StateList;
			}
			break;
		case StateWrongPassword:
			if (event == mcFeMsgBoxClosed && sender != items->ConnectingBox) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
			}
			break;
		case State5:
			if (event == mcFeMsgBoxClosed && sender != items->ConnectingBox) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
			}
			break;
		case StateLocked:
			if (event == mcFeMsgBoxClosed && sender != items->ConnectingBox) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
			}
			break;
		case StateError:
			if (event == mcFeMsgBoxClosed && sender != items->ConnectingBox) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
			}
			break;
		case StateNat:
			if (event == uiInputCancel) {
				if (AcceptsInput()) {
					mcFEHub *hub = HUB;
					State = StateLeaving;
					mcFeInternet::StopNat();
					NatMatch = -1;
					hub->Back();
				}
			} else if (event == mcFeMsgBoxClosed) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
				ConnectingShown = false;
				mcFeInternet::StopNat();
				NatMatch = -1;
				NETMGR->Quit(QUIT_JOIN_FAILED);
			}
			break;
		case StateJoining:
			if (event == uiInputCancel) {
				if (AcceptsInput()) {
					leave = true;
				}
			} else if (event == mcFeMsgBoxClosed) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
				ConnectingShown = false;
				NETMGR->Quit(QUIT_JOIN_FAILED);
			}
			break;
		case StateSearchFailed:
			if (event == mcFeMsgBoxClosed) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
				ConnectingShown = false;
				leave = true;
			}
			break;
	}
	if (leave) {
		mcFEHub *hub = HUB;
		State = StateLeaving;
		hub->Back();
	}
}

// 0x00436E10
void mcFeHostSelectScreen::UpdatePerimeter()
{
	if (HUB->GetCurrentScreen() == mcFEHub::ScreenHostSelect && State != StateSearchFailed && !HUB->IsChanging() && Input->IsActive()) {
		mcFeHostSelectWidgets *items = Items;
		mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
		const char *accept = "";
		const char *cancel = "";
		const char *ping = "";
		const char *padlock = "";
		if (!IsMoving()) {
			cancel = "BT_back_to_previous_screen";
			if (items->List->HasCursor()) {
				accept = "BT_ok_to_join_game";
				ping = "net_cable_disconnected";
				if (NETMGR->GetNetworkAvailable())
					ping = "BT_ping_time_legend";
				if (AnyPassword)
					padlock = "BT_padlock_legend";
			}
		}
		perimeter->SetButton(mcUiPerimeter::Button6, "", true, this, uiInputExtra1, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::ButtonAccept, accept, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::ButtonCancel, cancel, true, this, uiInputCancel, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button2, ping, true, 0, 0, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button5, padlock, true, 0, 0, &uiWidget::ReceiveEvent);
	}
}

// 0x00436FB0
void mcFeHostSelectScreen::Search()
{
	USES_UNICODE;
	SearchTime = coreGetTime();
	uiBase *base = uiBase::Get();
	if (!SearchByName) {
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
		mcFeInternet::FindMatches(car, city, type, hookman, race, team, timeOfDay, weather, powerUps, cars, true);
	} else {
		uiRef<uiVariable> variable = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::FilterHostNameVar, "uiVariable"));
		const char *name = variable->GetString();
		mcFeInternet::FindMatchesByName(UNICODE_COPY(name));
	}
}

// 0x00437370
void mcFeHostSelectScreen::Show()
{
	NoGamesFade.Hide(true);
	VisibleText = TextSearching;
	Items->PasswordHeading->Hide(true);
	AnyPassword = false;
	SelectedMatch = -1;
	Items->List->SetInput(Input);
	Items->List->Clear(false);
	Items->List->Show();
	SearchTime = coreGetTime();
	Items->Heading->Show(false);
	if (State == StateError) {
		Input->SetActive(false);
	} else {
		SearchingFade.Show();
		Unknown5C3560();
		Search();
		State = StateList;
	}
}

// 0x004235F0, the same code as in other screens
void mcFeHostSelectScreen::DeleteWidgets()
{
	Items = 0;
	mcUiGroup::DeleteWidgets();
}

// 0x00437420
void mcFeHostSelectScreen::Update()
{
	mcFeHostSelectWidgets *items = Items;
	Vector4 color, shadowColor;
	if (IsActive()) {
		SearchingFade.Update();
		color.Set(SearchingColor);
		color.Scale(SearchingFade.Value);
		shadowColor.Set(TextShadowColor);
		shadowColor.Scale(SearchingFade.Value);
		items->SearchingText->SetBlendColor(color, 0);
		items->SearchingText->SetShadowColor(shadowColor, 0);
		items->SearchingText->SetShadowOffset(ShadowOffsetX, ShadowOffsetY);
		items->SearchingText->SetScale(TextScale, TextScale);
		NoGamesFade.Update();
		color.Set(NoGamesColor);
		color.Scale(NoGamesFade.Value);
		shadowColor.Set(TextShadowColor);
		shadowColor.Scale(NoGamesFade.Value);
		items->NoGamesText->SetBlendColor(color, 0);
		items->NoGamesText->SetShadowColor(shadowColor, 0);
		items->NoGamesText->SetShadowOffset(ShadowOffsetX, ShadowOffsetY);
		items->NoGamesText->SetScale(TextScale, TextScale);
		switch (State) {
			case StateList:
				Items->List->Clear(true);
				if (mcFeInternet::SearchState == mcFeInternet::SEARCH_FAILED) {
					State = StateSearchFailed;
					const char *text = "HS_SearchFailedMsgBox";
					if (!NETMGR->GetNetworkAvailable())
						text = "MS_SearchFailedPulledCableMsgBox";
					NETMGR->Reset();
					Items->ErrorBox->SetText(text, "IO_OK", 1, 0, 0, 0, 0, 0, 0);
					Items->ErrorBox->Select(1);
					Items->ErrorBox->Show();
					SearchingFade.Hide(false);
					NoGamesFade.Hide(false);
					Input->SetActive(false);
				} else {
					int count = 0;
					if (mcFeInternet::GetNumMatches() > 0) {
						for (int i = 0; i < mcFeInternet::GetNumMatches(); i++) {
							if (mcFeInternet::GetMatchMaxPlayers(i)) {
								if (!mcFeInternet::HasMatchSettings(i))
									Warningf("Hiding matchIndex %d because data isn't valid", i);
								else {
									if (mcFeInternet::MatchHasPassword(i))
										AnyPassword = true;
									Items->List->AddMatch(mcFeInternet::GetMatchID(i), mcFeInternet::MatchHasPassword(i),
										mcFeInternet::GetMatchName(i), mcFeInternet::GetMatchCity(i), mcFeInternet::GetMatchType(i),
										mcFeInternet::GetMatchHook(i), mcFeInternet::GetMatchRace(i), mcFeInternet::GetMatchNumPlayers(i),
										mcFeInternet::GetMatchMaxPlayers(i), mcFeInternet::GetMatchPing(i), mcFeInternet::GetMatchCars(i));
									count++;
								}
							}
						}
					}
					if (count > 0) {
						if (VisibleText != TextNone) {
							SearchingFade.Hide(false);
							NoGamesFade.Hide(false);
							VisibleText = TextNone;
						}
					} else if (mcFeInternet::SearchState == mcFeInternet::SEARCH_DONE && VisibleText != TextNoGames) {
						SearchingFade.Hide(false);
						NoGamesFade.Show(false);
						VisibleText = TextNoGames;
					}
				}
				break;
			case StateNat:
				{
					if (NatUpdateCount == 0)
						Displayf("NAT Negotiation mode");
					NatUpdateCount = (NatUpdateCount + 1) % 30;
					mcFEHub *hub = HUB;
					int match = NatMatch;
					netAddress address;
					bool connected = false;
					if (mcFeInternet::UpdateNat(match, &connected, &address)) {
						if (connected) {
							NETMGR->SetPublicIP(mcFeInternet::GetPublicIP());
							NETMGR->SetRanked(true);
							NETMGR->Join(address, Options.UserName, 0, 0, 0);
							State = StateJoining;
							Items->List->SetInput(0);
							JoinTime = datTimeManager::GetElapsedTime();
							mcFeInternet::MatchJoined(match);
							hub->Open(mcFEHub::ScreenWaitForPlayers);
							State = StateJoined;
							NatMatch = -1;
						} else {
							Errorf("NAT Negotiation failed");
							if (ConnectingShown) {
								Items->ConnectingBox->Hide();
								Input->SetActive(true);
								ConnectingShown = false;
							}
							State = StateError;
							NETMGR->Reset();
							Items->ErrorBox->SetText("HS_HostUnreachableMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
							Items->ErrorBox->Select(1);
							Items->ErrorBox->Show();
							Input->SetActive(false);
							NatMatch = -1;
						}
					}
				}
				break;
			case StateJoining:
				if (NETMGR->IsActive()) {
					if (ConnectingShown) {
						Items->ConnectingBox->Hide();
						Input->SetActive(true);
						ConnectingShown = false;
					}
					if (SelectedMatch >= 0) {
						mcFeInternet::MatchJoined(SelectedMatch);
						HUB->Open(mcFEHub::ScreenWaitForPlayers);
						State = StateJoined;
					}
				} else if (!ConnectingShown && datTimeManager::GetElapsedTime() - JoinTime > 0.5f) {
					Items->ConnectingBox->SetText("HS_Connecting", "IO_Cancel", 1, 0, 0, 0, 0, 0, 0);
					Items->ConnectingBox->Select(1);
					Items->ConnectingBox->Show();
					Input->SetActive(false);
					ConnectingShown = true;
				} else if (datTimeManager::GetElapsedTime() - JoinTime > 8.0f) {
					Items->ConnectingBox->Hide();
					ConnectingShown = false;
					State = StateError;
					Warningf("Waiting for join request acknowledgement, timed out after 8 seconds!");
					NETMGR->Reset();
					Items->ErrorBox->SetText("HS_ConnectionFailedMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
					Items->ErrorBox->Select(1);
					Items->ErrorBox->Show();
					Input->SetActive(false);
				}
				break;
			case StateJoined:
				if (NETMGR->IsActive()) {
					if (ConnectingShown) {
						Items->ConnectingBox->Hide();
						Input->SetActive(true);
						ConnectingShown = false;
					}
				}
				break;
			case StateJoin:
				if (SelectedMatch >= 0)
					JoinMatch(SelectedMatch, Items->Keyboard->GetText());
				break;
			case StateShowBadCar:
				State = StateBadCar;
				Items->ErrorBox->SetText("HS_BadCarMsgBox", "IO_OK", 1, "IO_Cancel", 2, 0, 0, 0, 0);
				Items->ErrorBox->Select(1);
				Items->ErrorBox->Show();
				Input->SetActive(false);
				break;
			case StateCheckPassword:
				{
					int match = SelectedMatch;
					if (match >= 0) {
						if (!mcFeInternet::MatchHasPassword(match))
							State = StateJoin;
						else {
							PasswordMatch = mcFeInternet::GetMatchID(match);
							State = StatePassword;
							HUB->GetColors()->SetMessageMode(true, true);
							items->KeyboardInput->SetActive(true);
							items->Keyboard->Show(false);
							items->Keyboard->ResetCursor();
							items->KeyboardInput->Reset();
							items->PasswordHeading->Show(false);
							Input->SetActive(false);
						}
					}
				}
				break;
			default:
				break;
		}
		UpdatePerimeter();
		mcUiGroup::Update();
	}
}

// 0x00437D90
void mcFeHostSelectScreen::CreateWidgets()
{
	char name[80];
#line 163
	mcFeHostSelectWidgets *items = Items = NEW mcFeHostSelectWidgets;
	mcUiGroup::CreateWidgets();
	formatf(name, sizeof(name), "SearchingText");
#line 168
	items->SearchingText = NEW uiTranslatedText(name, "HOSTSELECT_Searching", 0, 0, 0, 0);
	formatf(name, sizeof(name), "NoGamesText");
#line 171
	items->NoGamesText = NEW uiTranslatedText(name, "HOSTSELECT_NoGames", 0, 0, 0, 0);
#line 173
	items->Heading = NEW mcFeHeading("Host_Select_Heading", "NetHostSelect_Heading", 10);
#line 175
	items->List = NEW mcFeHostListMenu("HostList", 10);
	items->List->SetInput(Input);
	items->List->AddReceiver(this, mcUiListMenuClicked, &uiWidget::ReceiveEvent);
#line 179
	items->ConnectingBox = NEW mcFeMsgBox("HostSelectConnecting", -100);
	items->ConnectingBox->AddReceiver(this, mcFeMsgBoxClosed, &uiWidget::ReceiveEvent);
#line 182
	items->ErrorBox = NEW mcFeMsgBox("HostSelectError", -100);
	items->ErrorBox->AddReceiver(this, mcFeMsgBoxClosed, &uiWidget::ReceiveEvent);
#line 186
	items->Keyboard = NEW mcFeKeyboard("HostSelectKeyboard", 0);
	items->Keyboard->Hide(false);
	items->Keyboard->Create(7, 10, 32, "", mcUiKeyboard::KEYS_DIGITS | mcUiKeyboard::KEYS_LETTERS);
#line 189
	items->KeyboardInput = NEW uiInput("HostSelectKeyboardInput", 0);
	items->KeyboardInput->SetActive(false);
	items->KeyboardInput->AddReceiver(items->Keyboard, uiInputAny, &uiWidget::ReceiveEvent);
	items->Keyboard->AddReceiver(this, mcUiKeyboardAccepted, &uiWidget::ReceiveEvent);
	items->Keyboard->AddReceiver(this, mcUiKeyboardCancelled, &uiWidget::ReceiveEvent);
#line 203
	items->PasswordHeading = NEW mcFeHeading("HSInsertPassword", "HS_Insert_Password_Heading", 10);
	items->PasswordHeading->SetIgnoresMessageMode(true);
#line 212
	AcceptSound = NEW sndControl("ui:accept");
	AcceptSound->SetGroup(AUDIOMGR->PauseGroup);
}
