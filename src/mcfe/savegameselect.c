// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/savegameselect.h"
#include "mcfe/heading.h"
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcfe/keyboard.h"
#include "mcfe/listmenu.h"
#include "mcfe/mainmenu.h"
#include "mcfe/memcard.h"
#include "mcfe/names.h"
#include "mcgame/memcard.h"
#include "mcgame/options.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "data/unicode.h"
#include "ui/base.h"
#include "ui/image.h"
#include "ui/string.h"


// #line gives an allocation its original line number, which the exe holds.

class mcFeSavegameSelectWidgets : public datRefCount {
public:
	uiRef<mcFeSavegameSelectListMenu> List; // +0x08
	uiRef<mcFeKeyboard> Keyboard;        // +0x0C, for the name of the player
	uiRef<uiInput> KeyboardInput;        // +0x10, used while the keyboard is on the screen
	uiRef<uiImage> ImageLeft;            // +0x14
	uiRef<uiImage> ImageRight;           // +0x18
	uiRef<mcFeHeading> KeyboardHeading;  // +0x1C
};

// 0x00440070
void mcFeSavegameSelect::SetInputActive(bool active)
{
	if (!active || State != StateKeyboard)
		mcUiGroup::SetInputActive(active);
}

// 0x00440090
void mcFeSavegameSelect::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
	char name[100];
	formatf(name, sizeof(name), "%s.FadeInAnimLength", Name->Get());
	parser.AddValue(name, &FadeInAnimLength);
	formatf(name, sizeof(name), "%s.FadeInAnimDelay", Name->Get());
	parser.AddValue(name, &FadeInAnimDelay);
	formatf(name, sizeof(name), "%s.FadeOutAnimLength", Name->Get());
	parser.AddValue(name, &FadeOutAnimLength);
	formatf(name, sizeof(name), "%s.ListShowDelay", Name->Get());
	parser.AddValue(name, &ListShowDelay);
}

// 0x00440170
mcFeSavegameSelect::mcFeSavegameSelect(const char *name, int priority)
	: mcUiGroup(name, priority, 0),
	State(StateList),
	Fade(FadeNone),
	FadeEnd(0.0f),
	FadeInAnimLength(1.0f),
	FadeInAnimDelay(1.0f),
	FadeOutAnimLength(1.0f),
	ListShowDelay(0.8f),
	ListShown(false),
	Selected(ItemNoCard),
	Color(1.0f, 1.0f, 1.0f, 1.0f)
{
	ShowsProfile = false;
}

// 0x00440260
bool mcFeSavegameSelect::IsMoving()
{
	mcFeSavegameSelectWidgets *items = Items;
	return items->List->IsMoving() || Fade != FadeNone || items->KeyboardHeading->IsMoving() || items->Keyboard->IsFading();
}

// 0x004402B0
bool mcFeSavegameSelect::AcceptsInput()
{
	return !IsMoving() && (State == StateList || State == StateWaiting) && Items->List->IsIdle();
}

// 0x004402F0
void mcFeSavegameSelect::UpdatePerimeter()
{
	if (HUB->GetCurrentScreen() == mcFEHub::ScreenSavegameSelect && !HUB->IsChanging()) {
		mcFeSavegameSelectWidgets *items = Items;
		mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
		const char *accept = "";
		const char *cancel = "";
		if (Fade == FadeListIn || Fade == FadeIn || Fade == FadeOut || State == StateLoad || State == StateLoading || State == StateCreate ||
			State == StateCreating || State == StateWithoutSaving || State == StateBack || State == StateShowList || State == StateUpdateList) {
			accept = "";
			cancel = "";
		} else if (State == StateKeyboard) {
			cancel = "BT_back_cancel_keyboard_input";
			accept = "BT_ok_to_press_key";
		} else {
			cancel = "BT_back_to_previous_screen";
			if (items->List->HasCursor()) {
				int key = items->List->GetCursorKey();
				if (key >= 0) {
					accept = "BT_ok_to_load_savegame";
				} else if (key == ItemNewGame) {
					accept = "BT_ok_to_create_savegame";
				} else if (key == ItemNoCard) {
					accept = "BT_ok_to_continue_without_saving";
					cancel = "BT_free_more_blocks";
				} else if (key == ItemNoSpace || key == ItemInvalid) {
					accept = "";
				}
			} else {
				accept = "";
			}
		}
		perimeter->SetButton(mcUiPerimeter::ButtonAccept, accept, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::ButtonCancel, cancel, true, this, uiInputCancel, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button2, "", true, 0, 0, &uiWidget::ReceiveEvent);
	}
}

// 0x004404C0
mcFeSavegameSelect::~mcFeSavegameSelect()
{
	DeleteWidgets();
}

// 0x004404F0
void mcFeSavegameSelect::Draw()
{
	uiRef<mcUiGroup> title = static_cast<mcUiGroup *>((uiWidget *)uiBase::Get()->Find(mcFeNames::TitleScreen, "mcUiGroup"));
	if (title->IsActive()) {
		Items->ImageLeft->SetVisible(false);
		Items->ImageRight->SetVisible(false);
	} else {
		Items->ImageLeft->SetVisible(true);
		Items->ImageRight->SetVisible(true);
	}
	mcUiGroup::Draw();
}

// 0x00440620
void mcFeSavegameSelect::CreateWidgets()
{
#line 46
	mcFeSavegameSelectWidgets *items = Items = NEW mcFeSavegameSelectWidgets;
	mcUiGroup::CreateWidgets();
#line 50
	items->List = NEW mcFeSavegameSelectListMenu(mcFeNames::SavegameSelectList, 0);
	items->List->AddReceiver(this, mcUiListMenuClicked, &uiWidget::ReceiveEvent);
	items->List->SetInput(Input);
#line 54
	items->Keyboard = NEW mcFeKeyboard("SavegameSelectKeyboard", -10);
	items->Keyboard->Create(6, 10, 9, "", mcUiKeyboard::KEYS_DIGITS | mcUiKeyboard::KEYS_LETTERS);
	items->Keyboard->AddReceiver(this, mcUiKeyboardAccepted, &uiWidget::ReceiveEvent);
	items->Keyboard->AddReceiver(this, mcUiKeyboardCancelled, &uiWidget::ReceiveEvent);
#line 58
	items->KeyboardInput = NEW uiInput("SavegameSelectKeyboardInput", 0);
	items->KeyboardInput->AddReceiver(items->Keyboard, uiInputAny, &uiWidget::ReceiveEvent);
	items->Keyboard->Hide(false);
	items->KeyboardInput->SetActive(false);
#line 70
	items->KeyboardHeading = NEW mcFeHeading("SavegameEnterNameHeading", "SS_SavegameEnterName_Heading", -10);
	items->KeyboardHeading->SetIgnoresMessageMode(true);
#line 73
	items->ImageLeft = NEW uiImage("SavegameImageLeft", "ui_loadiscreenimage_lft", 0, 0, 0, 0, 0);
	items->ImageRight = NEW uiImage("SavegameImageRight", "ui_loadiscreenimage_right", 0, 0, 0, 0, 0);
}

// 0x004235F0, the same code as in other screens
void mcFeSavegameSelect::DeleteWidgets()
{
	Items.Release();
	mcUiGroup::DeleteWidgets();
}

// 0x004409C0
void mcFeSavegameSelect::Hide(bool fade)
{
	HUB->GetMemCard()->SetCallback(0, 0);
	Items->List->Hide();
	if (fade)
		FadeEnd = datTimeManager::GetElapsedTime() + FadeInAnimLength;
	else
		FadeEnd = datTimeManager::GetElapsedTime();
	Fade = FadeOut;
	State = StateDone;
}

// 0x00440A40
void mcFeSavegameSelect::GoBack()
{
	uiRef<mcFeMemCard> memCard = HUB->GetMemCard();
	if (State == StateWaiting)
		memCard->Unknown5C3560();
	State = StateBack;
}

// 0x00440A80
void mcFeSavegameSelect::Update()
{
	if (IsActive()) {
		USES_UNICODE;
		mcFEHub *hub = HUB;
		mcFeSavegameSelectWidgets *items = Items;
		uiRef<mcFeMemCard> memCard = hub->GetMemCard();
		uiRef<uiWidget> colors;
		if (!memCard->IsBusy()) {
			if (State == StateShowList || State == StateUpdateList) {
				items->List->Clear(true);
				State = StateList;
				memCard->List(true);
			} else if (State == StateLoad) {
				memCard->Load(Selected, true);
				State = StateLoading;
			} else if (State == StateKeyboard) {
				memCard->Unknown4069C0(true);
			} else if (State == StateCreate) {
				char name[40];
				mcUiTrimText(name, sizeof(name), Items->Keyboard->GetText());
				memCard->NewGame();
				Options.SetPlayerName(name);
				Options.SetUserName(UNICODE_COPY(name));
				memCard->Create(true);
				State = StateCreating;
			} else if (State == StateLoading || State == StateCreating || State == StateWithoutSaving) {
				if (State == StateLoading)
					memCard->ShowOptions();
				hub->Open(mcFEHub::ScreenMainMenu);
				State = StateDone;
			} else if (State == StateBack) {
				hub->Back();
				State = StateDone;
			} else if (State == StateList || State == StateWaiting) {
				memCard->Unknown4069C0(true);
				State = StateWaiting;
			}
		}
		Input->SetActive(State == StateList || State == StateWaiting);
		if (Fade > FadeNone && Fade <= FadeOut) {
			float time = datTimeManager::GetElapsedTime();
			if (time < FadeEnd) {
				float alpha;
				if (Fade == FadeOut) {
					alpha = 1.0f - (time - (FadeEnd - FadeOutAnimLength)) / FadeOutAnimLength;
				} else {
					alpha = Max(0.0f, (time - (FadeEnd - FadeInAnimLength)) / FadeInAnimLength);
					if (!ListShown && alpha > 0.0f) {
						ListShown = true;
						items->List->SetVisible(true);
						items->List->Show();
					}
				}
				if (Fade != FadeListIn)
					Color.w = alpha;
			} else {
				Color.w = Fade == FadeOut ? 0.0f : 1.0f;
				if (Fade != FadeOut || !memCard->IsBusy())
					Fade = FadeNone;
			}
		}
		Vector4 color;
		color = Color;
		uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors");
		color.Multiply(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::GenericMessageModeMultiplier, false));
		items->ImageLeft->SetBlendColor(color, 0);
		items->ImageRight->SetBlendColor(color, 0);
		UpdatePerimeter();
		mcUiGroup::Update();
	}
}

// The results are those of mcFeMemCard and mcMemCard.
// 0x00440DF0
void mcFeSavegameSelect::CardFinished(int result)
{
	mcFEHub *hub = HUB;
	mcFeSavegameSelectWidgets *items = Items;
	uiRef<mcFeMemCard> memCard = hub->GetMemCard();
	if (result == mcFeMemCard::ResultForward) {
		State = StateWithoutSaving;
		memCard->NewGame();
		memCard->GetCard()->ClearName();
	} else if (result == mcFeMemCard::ResultTitleScreen) {
		State = StateBack;
	} else if (State == StateWaiting || State == StateShowList || State == StateKeyboard || State == StateUpdateList) {
		if (State == StateKeyboard && result != 0) {
			items->KeyboardHeading->Hide(false);
			items->Keyboard->Hide(false);
			items->KeyboardInput->SetActive(false);
			Input->SetActive(true);
			Input->Reset();
			hub->GetColors()->SetMessageMode(false, true);
		}
		switch (result) {
			case -20:
			case -10:
				memCard->ShowNoCard();
				memCard->Unknown4069C0(true);
				State = StateWaiting;
				break;
			case -19:
				items->List->Clear(true);
				memCard->List(true);
				State = StateList;
				break;
			case -17:
				memCard->ShowNoSpace();
				memCard->Unknown4069C0(true);
				State = StateWaiting;
				break;
			case 0:
				break;
			default:
				items->List->Clear(true);
				memCard->List(true);
				State = StateList;
				break;
		}
	} else if (State == StateLoading || State == StateCreating) {
		switch (result) {
			case -20:
			case -19:
			case -18:
			case -10:
				items->List->Clear(true);
				memCard->List(true);
				State = StateList;
				break;
			case mcFeMemCard::ResultExists:
				State = StateKeyboard;
				hub->GetColors()->SetMessageMode(true, true);
				items->KeyboardHeading->Show(false);
				items->Keyboard->Show(false);
				items->Keyboard->ResetCursor();
				items->Keyboard->SetText(Options.PlayerName);
				items->KeyboardInput->SetActive(true);
				items->KeyboardInput->Reset();
				Input->SetActive(false);
				break;
			case 0:
				break;
			default:
				items->List->Clear(true);
				memCard->List(true);
				State = StateList;
				break;
		}
	} else if (State == StateList) {
		if (result != 0 && result != -20)
			State = StateUpdateList;
	}
}

// 0x00441070
void mcFeSavegameSelect::Show(bool fromTitle)
{
	uiRef<mcFeMemCard> memCard = HUB->GetMemCard();
	memCard->SetCallback(this, static_cast<mcMemCard::Callback>(&mcFeSavegameSelect::CardFinished));
	memCard->Probe(true);
	Items->List->Clear(true);
	State = StateShowList;
	if (datArgParser::Get("nosave")) {
		memCard->ShowNoValidCard();
		State = StateList;
	}
	Input->SetActive(true);
	Items->KeyboardHeading->Hide(true);
	ListShown = false;
	Items->List->SetVisible(false);
	FadeEnd = FadeInAnimDelay + FadeInAnimLength + datTimeManager::GetElapsedTime();
	Fade = fromTitle ? FadeListIn : FadeIn;
}
// 0x00441140
void mcFeSavegameSelect::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcFEHub *hub = HUB;
	mcFeSavegameSelectWidgets *items = Items;
	uiRef<mcFeMemCard> memCard = hub->GetMemCard();
	mcUiGroup::HandleEvent(sender, event, data);
	if (State == StateList || State == StateWaiting) {
		if (event == uiInputCancel) {
			if (AcceptsInput())
				GoBack();
		} else if (event == uiInputAccept) {
			if (AcceptsInput() && items->List->HasCursor()) {
				Selected = items->List->GetCursorKey();
				bool logOut = false;         // another player has another account
				if (Selected >= 0) {
					if (State == StateWaiting)
						memCard->Unknown5C3560();
					State = StateLoad;
					logOut = true;
				} else if (Selected == ItemNewGame) {
					State = StateKeyboard;
					hub->GetColors()->SetMessageMode(true, true);
					items->Keyboard->Show(false);
					items->Keyboard->ResetCursor();
					items->Keyboard->SetText("");
					items->KeyboardInput->SetActive(true);
					items->KeyboardInput->Reset();
					items->KeyboardHeading->Show(false);
					Input->SetActive(false);
					logOut = true;
				} else if (Selected == ItemNoCard) {
					if (State == StateWaiting)
						memCard->Unknown5C3560();
					State = StateWithoutSaving;
					memCard->NewGame();
					memCard->GetCard()->ClearName();
				}
				if (logOut && mcFeInternet::Initialized) {
					mcFeInternet::Shutdown();
					mcFeInternet::Deactivate();
					uiRef<mcFeMainMenu> menu = static_cast<mcFeMainMenu *>((uiWidget *)uiBase::Get()->Find(mcFeNames::MainMenu, "mcFeMainMenu"));
					menu->SelectAfterLogout();
					mcFEHub::SetUnknown6957AC(false);
				}
			}
		} else if (event == mcUiListMenuClicked) {
			if (static_cast<uiItemEventData &>(*data).Index == items->List->GetCursorRow())
				HandleEvent(sender, uiInputAccept, data);
		}
	} else if (State == StateKeyboard) {
		if (event == uiInputAccept)
			event = mcUiKeyboardAccepted;
		else if (event == uiInputCancel)
			event = mcUiKeyboardCancelled;
		if ((event == mcUiKeyboardAccepted || event == mcUiKeyboardCancelled) &&
			(event != mcUiKeyboardAccepted || Items->Keyboard->GetText()[0])) {
			items->KeyboardHeading->Hide(false);
			items->Keyboard->Hide(false);
			items->KeyboardInput->SetActive(false);
			Input->SetActive(true);
			Input->Reset();
			hub->GetColors()->SetMessageMode(false, true);
			if (event == mcUiKeyboardAccepted) {
				State = StateCreate;
				memCard->Unknown5C3560();
			} else if (!MEMCARD->Unknown4BB570()) {
				memCard->Unknown5C3560();
				State = StateUpdateList;
			} else {
				State = StateWaiting;
			}
		}
	}
}
