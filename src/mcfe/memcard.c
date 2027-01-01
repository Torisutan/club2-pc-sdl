// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/memcard.h"
#include "mcfe/listmenu.h"
#include "mcfe/mainmenu.h"
#include "mcfe/msgbox.h"
#include "mcfe/names.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/options.h"
#include "mcgame/progressmanager.h"
#include "mcraceed/raceeditor.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "ui/base.h"
#include "ui/text.h"


void operator delete[](void *block);

// #line gives an allocation its original line number, which the exe holds.

class mcFeMemCardWidgets : public datRefCount {
public:
	uiRef<uiTranslatedText> Warning;     // +0x08
	uiRef<mcFeMsgBox> SavegameBox;       // +0x0C
	uiRef<mcFeMsgBox> MenuBox;           // +0x10
};

bool mcFeMemCard::Exists;

// 0x004392B0
void mcFeMemCard::SetCallback(datBase *user, mcMemCard::Callback callback)
{
	User = user;
	Callback = callback;
}

// 0x004392D0
void mcFeMemCard::HideWarning()
{
	Shown = false;
	FadeEnd = datTimeManager::GetElapsedTime() + MsgFadeDuration;
}

// 0x004392F0
void mcFeMemCard::ShowOptions()
{
	mcFEHub *hub = HUB;
	hub->UpdateLocks();
	hub->ResetProgress();
	hub->ShowOptions();
	Options.UpdateVolumes(true);
}

// 0x00439320
float mcFeMemCard::GetProgress(float end, float length)
{
	float start = end - length;
	if (end - start != 0.0f)
		return Max(0.0f, Min(1.0f, (datTimeManager::GetElapsedTime() - start) / (end - start)));
	return 1.0f;
}

// 0x004393A0
void mcFeMemCard::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
	char name[100];
	formatf(name, sizeof(name), "%s.MsgFadeDuration", Name->Get());
	parser.AddValue(name, &MsgFadeDuration);
	formatf(name, sizeof(name), "%s.AccessWarningMinDuration", Name->Get());
	parser.AddValue(name, &AccessWarningMinDuration);
}

// 0x00439430
bool mcFeMemCard::IsBusy()
{
	return !States.empty() || Action;
}

// 0x00439460
void mcFeMemCard::ShowWarning(int warning)
{
	Shown = true;
	FadeEnd = datTimeManager::GetElapsedTime() + MsgFadeDuration;
	WarningEnd = datTimeManager::GetElapsedTime() + (MsgFadeDuration + AccessWarningMinDuration);
	const char *text = 0;
	switch (warning) {
	case WarningRead:
		text = "IO_MemcardReadWarning";
		break;
	case WarningWrite:
		text = "IO_MemcardWriteWarning";
		break;
	case WarningAccess:
		text = "IO_MemcardAccessWarning";
		break;
	case WarningFormat:
		text = "IO_MemcardFormatWarning";
		break;
	}
	Items->Warning->SetText(text);
	Items->Warning->SetActive(true);
	Sound->Stop();
	Sound->Play();
}

// 0x00439510
void mcFeMemCard::NewGame()
{
	PROGRESSMGR->Reset();
	FUN_0040e270();
	Options.Reset();
	ShowOptions();
}

// 0x00439650
void mcFeMemCard::ShowNoValidCard()
{
	uiRef<mcFeSavegameSelectListMenu> list = static_cast<mcFeSavegameSelectListMenu *>((uiWidget *)uiBase::Get()->Find(mcFeNames::SavegameSelectList, "mcFeSavegameSelectListMenu"));
	list->Clear(true);
	list->AddText(-10, STRINGTABLE.Get("SS_NoValidMemoryCardInserted")->GetText(), 0);
	NumEntries = 0;
}

// 0x004396E0
void mcFeMemCard::ShowNoCard()
{
	uiRef<mcFeSavegameSelectListMenu> list = static_cast<mcFeSavegameSelectListMenu *>((uiWidget *)uiBase::Get()->Find(mcFeNames::SavegameSelectList, "mcFeSavegameSelectListMenu"));
	list->Clear(true);
	list->AddText(-10, STRINGTABLE.Get("SS_NoMemoryCardInserted")->GetText(), 0);
	NumEntries = 0;
}

// 0x00439770
void mcFeMemCard::ShowNoSpace()
{
	uiRef<mcFeSavegameSelectListMenu> list = static_cast<mcFeSavegameSelectListMenu *>((uiWidget *)uiBase::Get()->Find(mcFeNames::SavegameSelectList, "mcFeSavegameSelectListMenu"));
	list->Clear(true);
	list->AddText(-10, STRINGTABLE.Get("SS_NotEnoughSpaceOnCard")->GetText(), 0);
	NumEntries = 0;
}

// 0x00439800
void mcFeMemCard::UpdatePerimeter()
{
	mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
	if (States.back() != StateMessage) {
		perimeter->SetButton(mcUiPerimeter::ButtonAccept, "", true, 0, 0, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::ButtonCancel, "", true, 0, 0, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button2, "", true, 0, 0, &uiWidget::ReceiveEvent);
	}
}

// 0x004398E0
void mcFeMemCard::UpdateWarning()
{
	float time = datTimeManager::GetElapsedTime();
	mcFeMemCardWidgets *items = Items;
	uiRef<mcFeColors> colors = HUB->GetColors();
	Vector4 color;
	if (Shown || time < FadeEnd) {
		float progress = GetProgress(FadeEnd, MsgFadeDuration);
		float alpha = Shown ? progress : 1.0f - progress;
		color.Scale(colors->GetColor(mcFeColors::MessageTextRegular, false), alpha);
		items->Warning->SetBlendColor(color, 1);
		alpha = Shown ? progress : 1.0f - progress;
		color.Scale(colors->GetColor(mcFeColors::MessageTextShadow, false), alpha);
		items->Warning->SetShadowColor(color, 1);
	} else {
		items->Warning->SetActive(false);
	}
	UpdatePerimeter();
}

// 0x00439A40
void mcFeMemCard::ShowSaves()
{
	USES_UNICODE;
	uiRef<mcFeSavegameSelectListMenu> list = static_cast<mcFeSavegameSelectListMenu *>((uiWidget *)uiBase::Get()->Find(mcFeNames::SavegameSelectList, "mcFeSavegameSelectListMenu"));
	int count;
	mcMemCard::Entry *entries = Card->GetEntries(count);
	list->Clear(true);
	int free = Card->GetFreeSpace() / 53;                // what one needs, in the blocks of the card
	if (free + count == 0) {
		ShowNoSpace();
	} else {
		for (int i = 0; i < mcMemCard::MaxSaves; i++) {
			if (i < count) {
				if (entries[i].Valid == true) {
					Entries[i] = entries[i];
					list->AddSavegame(i, Entries[i].PlayerName, Entries[i].Unknown34, Entries[i].Unknown38, 0);
				} else {
					wchar_t text[100];
					swprintf(text, L"%s (%s)", STRINGTABLE.Get("SS_CorruptedSavegame")->GetText(), UNICODE_COPY(entries[i].PlayerName));
					list->AddText(-7, text, 0);
				}
			} else if (i < free + count) {
				list->AddText(-9, STRINGTABLE.Get("SS_CreateNewSavegame")->GetText(), 0);
			} else {
				list->AddText(-8, STRINGTABLE.Get("SS_NotEnoughSpaceForSavegame")->GetText(), 0);
			}
		}
		NumEntries = count;
		list->SetCursorRow(Max(0, Card->GetTheMostRecentlyPlayedSavegame()), -1);
	}
}

// 0x00439C90
void mcFeMemCard::CreateWidgets()
{
#line 72
	mcFeMemCardWidgets *items = Items = NEW mcFeMemCardWidgets;
	mcUiGroup::CreateWidgets();
#line 76
	items->Warning = NEW uiTranslatedText("MemcardAccessWarning", 0, 0, 0, 0, 0);
	items->Warning->SetActive(false);
#line 79
	items->SavegameBox = NEW mcFeMsgBox("SaveSelect_memcard_msgbox", -100);
	items->SavegameBox->AddReceiver(this, mcFeMsgBoxClosed, &uiWidget::ReceiveEvent);
#line 82
	items->MenuBox = NEW mcFeMsgBox("Central_memcard_msgbox", -100);
	items->MenuBox->AddReceiver(this, mcFeMsgBoxClosed, &uiWidget::ReceiveEvent);
}

// 0x004235F0, the same code as in other screens
void mcFeMemCard::DeleteWidgets()
{
	Items = 0;
	mcUiGroup::DeleteWidgets();
}

// 0x00439E90
mcFeMemCard::~mcFeMemCard()
{
	if (Card)
		Card->SetCallback(0, 0);
	delete[] Entries;
	DeleteWidgets();
	delete Sound;
	Exists = false;
}

// 0x00439F70
void mcFeMemCard::Reset(bool keepWarning)
{
	while (!States.empty()) {
		if (States.back() == StateCloseWarning) {
			if (keepWarning)
				return;
			HideWarning();
			HUB->Back();
		}
		States.pop_back();
	}
}

// 0x0043A490
void mcFeMemCard::Probe(bool alone)
{
	if (alone)
		Action = ActionProbe;
	States.push_back(StateProbe);
}

// 0x0043A4C0
void mcFeMemCard::Format()
{
	Result = 0;
	States.push_back(StateFormat);
}

// 0x0043A4F0
void mcFeMemCard::OpenWarning(int warning)
{
	HUB->Open(mcFEHub::ScreenMemCard);
	Warning = warning;
	States.push_back(StateOpenWarning);
}

// 0x0043A530
void mcFeMemCard::CloseWarning()
{
	States.push_back(StateCloseWarning);
}

// 0x0043A550
void mcFeMemCard::SetState(State state)
{
	States.pop_back();
	States.push_back(state);
}

// 0x0043A580
bool mcFeMemCard::UpdateProbe()
{
	State state = States.back();
	if (state == StateProbe) {
		if (Card->ProbeCard(0))
			SetState(StateProbing);
		else
			States.pop_back();
	} else if (state == StateProbing) {
		if (Card->GetResult(Result)) {
			States.pop_back();
			return true;
		}
	}
	return false;
}

// 0x0043A610
bool mcFeMemCard::UpdateUnknown3()
{
	State state = States.back();
	if (state == StateUnknown3) {
		if (Card->Unknown4BD000())
			SetState(StateUnknown4);
		else
			States.pop_back();
	} else if (state == StateUnknown5) {
		if (Card->GetResult(Result)) {
			States.pop_back();
			return true;
		}
	}
	return false;
}

// 0x0043A6A0
void mcFeMemCard::Create(bool showWarning)
{
	Result = 0;
	if (showWarning)
		CloseWarning();
	States.push_back(StateCreate);
	if (showWarning) {
		OpenWarning(WarningWrite);
		Action = ActionCreate;
	}
}

// 0x0043A6F0
bool mcFeMemCard::UpdateCreate()
{
	State state = States.back();
	if (Result) {
		States.pop_back();
		return true;
	}
	if (state == StateCreate) {
		if (Card->CreateSave()) {
			SetState(StateCreating);
			state = StateCreating;
		} else {
			States.pop_back();
		}
	}
	if (state == StateCreating) {
		if (Card->GetResult(Result))
			States.pop_back();
		else
			return false;
	}
	return true;
}

// 0x0043A770
void mcFeMemCard::List(bool showWarning)
{
	Result = 0;
	if (showWarning)
		CloseWarning();
	States.push_back(StateList);
	States.push_back(StateProbe);
	if (showWarning) {
		OpenWarning(WarningAccess);
		Action = ActionList;
	}
}

// 0x0043A7E0
bool mcFeMemCard::UpdateList()
{
	State state = States.back();
	if (Result) {
		States.pop_back();
		return true;
	}
	if (state == StateList) {
		if (!Card->ListSaves(0, 0)) {
			States.pop_back();
			return true;
		}
		SetState(StateListing);
		state = StateListing;
	}
	if (state == StateListing) {
		if (Card->GetResult(Result)) {
			if (Result == 0)
				ShowSaves();
			else if (Result == -17)
				ShowNoSpace();
			else if (Result == -20 || Result == -10)
				ShowNoCard();
			else
				ShowNoValidCard();
			States.pop_back();
			return true;
		}
		return false;
	}
	return true;
}

// 0x0043A890
void mcFeMemCard::Save(bool showWarning)
{
	Result = 0;
	if (showWarning)
		CloseWarning();
	States.push_back(StateSave);
	if (showWarning) {
		OpenWarning(WarningWrite);
		Action = ActionSave;
	}
}

// 0x0043A8E0
bool mcFeMemCard::UpdateSave()
{
	State state = States.back();
	if (Result) {
		States.pop_back();
		return true;
	}
	if (state == StateSave) {
		if (Card->Save(1, 0, 0, 0, 0)) {
			SetState(StateSaving);
			state = StateSaving;
		} else {
			States.pop_back();
		}
	}
	if (state == StateSaving) {
		if (Card->GetResult(Result))
			States.pop_back();
		else
			return false;
	}
	return true;
}

// 0x0043A960
void mcFeMemCard::Load(const char *name, bool showWarning)
{
	Result = 0;
	Card->SetName(name);
	if (showWarning)
		CloseWarning();
	States.push_back(StateLoad);
	if (showWarning) {
		OpenWarning(WarningRead);
		Action = ActionLoad;
	}
}

// 0x0043A9C0
void mcFeMemCard::Load(int index, bool showWarning)
{
	Load(Entries[index].Name, showWarning);
}

// 0x0043A9E0
bool mcFeMemCard::UpdateLoad()
{
	State state = States.back();
	if (Result) {
		States.pop_back();
		return true;
	}
	if (state == StateLoad) {
		if (Card->Load(1)) {
			SetState(StateLoading);
			state = StateLoading;
		} else {
			States.pop_back();
		}
	}
	if (state == StateLoading) {
		if (Card->GetResult(Result)) {
			if (Result == 0) {
				if (Card->LoadRaces(1)) {
					SetState(StateLoadingRaces);
					state = StateLoadingRaces;
				} else {
					States.pop_back();
				}
			} else {
				States.pop_back();
			}
		} else {
			return false;
		}
	}
	if (state == StateLoadingRaces) {
		if (Card->GetResult(Result)) {
			HUB->GetMainMenu()->UpdateEditorRaces();
			States.pop_back();
			HUB->UpdateLocks();
			AUDIOMGR->Update();
		} else {
			return false;
		}
	}
	return true;
}

// 0x0043AB00
bool mcFeMemCard::UpdateFormat()
{
	State state = States.back();
	if (Result) {
		States.pop_back();
		return true;
	}
	if (state == StateFormat) {
		if (Card->Format()) {
			SetState(StateFormatting);
			state = StateFormatting;
		} else {
			States.pop_back();
		}
	}
	if (state == StateFormatting) {
		if (Card->GetResult(Result))
			States.pop_back();
		else
			return false;
	}
	return true;
}

// 0x0043AB80
bool mcFeMemCard::UpdateOpenWarning()
{
	mcFEHub *hub = HUB;
	State state = States.back();
	if (state == StateOpenWarning) {
		if (!hub->IsOpen(mcFEHub::ScreenMemCard))
			return false;
		ShowWarning(Warning);
		SetState(StateOpeningWarning);
		state = StateOpeningWarning;
	}
	if (state == StateOpeningWarning) {
		if (hub->GetCurrentScreen() != mcFEHub::ScreenMemCard || hub->IsChanging())
			return false;
		States.pop_back();
	}
	return true;
}

// 0x0043AC00
bool mcFeMemCard::UpdateCloseWarning()
{
	mcFEHub *hub = HUB;
	State state = States.back();
	if (state == StateCloseWarning) {
		if (!(datTimeManager::GetElapsedTime() > WarningEnd))
			return false;
		hub->Back();
		HideWarning();
		SetState(StateClosingWarning);
		state = StateClosingWarning;
	}
	if (state == StateClosingWarning) {
		if (!hub->IsOpen(mcFEHub::ScreenMemCard)) {
			States.pop_back();
			return true;
		}
		return false;
	}
	return true;
}

// 0x0043AC80
void mcFeMemCard::Repeat(int action)
{
	Reset(true);
	switch (action) {
	case ActionSave:
		ShowWarning(WarningWrite);
		Save(false);
		break;
	case ActionCreate:
		ShowWarning(WarningWrite);
		Create(false);
		break;
	case ActionLoad:
		ShowWarning(WarningRead);
		Load(Card->GetName(), false);
		break;
	case ActionList:
		List(false);
		break;
	}
}

// 0x0043AD10
void mcFeMemCard::UpdateStates()
{
	bool goesOn = true;
	while (goesOn && !States.empty()) {
		State state = States.back();
		switch (state) {
		case StateMessage:
			goesOn = false;
			break;
		case StateProbe:
		case StateProbing:
			goesOn = UpdateProbe();
			break;
		case StateUnknown3:
		case StateUnknown4:
		case StateUnknown5:
			goesOn = UpdateUnknown3();
			break;
		case StateOpenWarning:
		case StateOpeningWarning:
			goesOn = UpdateOpenWarning();
			break;
		case StateCloseWarning:
		case StateClosingWarning:
			goesOn = UpdateCloseWarning();
			break;
		case StateSave:
		case StateSaving:
			goesOn = UpdateSave();
			break;
		case StateLoad:
		case StateLoading:
		case StateLoadingRaces:
			goesOn = UpdateLoad();
			break;
		case StateList:
		case StateListing:
			goesOn = UpdateList();
			break;
		case StateCreate:
		case StateCreating:
			goesOn = UpdateCreate();
			break;
		case StateFormat:
		case StateFormatting:
			goesOn = UpdateFormat();
			break;
		default:
			Quitf("mcFeMemCard::Update(): unhandled state: %d", state);
		}
	}
	if (States.empty()) {
		Action = ActionNone;
		SecondAction = ActionNone;
	}
}

// 0x0043AE40
void mcFeMemCard::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (States.back() == StateMessage && event == mcFeMsgBoxClosed) {
		switch (static_cast<uiItemEventData &>(*data).Value) {
		case AnswerRetry:
			Repeat(SecondAction ? SecondAction : Action);
			break;
		case AnswerCancel:
			Reset(false);
			Action = ActionNone;
			SecondAction = ActionNone;
			if (Callback && User)
				(User->*Callback)(ResultCancelled);
			break;
		case AnswerFormat:
			Reset(true);
			SecondAction = ActionFormat;
			ShowWarning(WarningFormat);
			Format();
			break;
		case AnswerShowSaves:
			ShowSaves();
			Reset(true);
			Action = ActionNone;
			SecondAction = ActionNone;
			if (Callback && User)
				(User->*Callback)(0);
			break;
		case AnswerForward:
			Reset(false);
			Action = ActionNone;
			SecondAction = ActionNone;
			NewGame();
			if (Callback && User)
				(User->*Callback)(ResultForward);
			break;
		case AnswerTitleScreen:
			Reset(false);
			Action = ActionNone;
			SecondAction = ActionNone;
			if (Callback && User)
				(User->*Callback)(ResultTitleScreen);
			break;
		case AnswerExists:
			Reset(false);
			Action = ActionNone;
			SecondAction = ActionNone;
			if (Callback && User)
				(User->*Callback)(ResultExists);
			break;
		default:
			States.pop_back();
		}
	}
}

// 0x0043B000
bool mcFeMemCard::ShowError(int action, int result)
{
	mcFeMemCardWidgets *items = Items;
	bool isDone = false;
	bool asks = true;
	switch (result) {
	case -20:
	case -19:
	case -18:
	case -10:
		NumEntries = 0;
	}
	switch (action) {
	case ActionProbe:
	case ActionUnknown2:
		if (result == -18) {
			items->SavegameBox->SetText("IO_CardNotFormattedError", "IO_Format", AnswerFormat, "IO_Retry", AnswerRetry, "IO_CancelFormatForward", AnswerForward, "IO_CancelFormatTitleScreen", AnswerTitleScreen);
			items->SavegameBox->Select(AnswerRetry);
		} else {
			isDone = true;
			asks = false;
		}
		break;
	case ActionFormat:
		items->SavegameBox->SetText("IO_GenericFormatError", "IO_Cancel", AnswerCancel, 0, 0, 0, 0, 0, 0);
		items->SavegameBox->Select(AnswerCancel);
		break;
	case ActionCreate:
		if (result == -19) {
			Repeat(action);
			asks = false;
		} else if (result == -15) {
			items->SavegameBox->SetText("IO_GameAlreadyExistsError", "IO_OK", AnswerExists, 0, 0, 0, 0, 0, 0);
			items->SavegameBox->Select(AnswerRetry);
		} else {
			items->SavegameBox->SetText("IO_GenericSaveError", "IO_Retry", AnswerRetry, "IO_Cancel", AnswerCancel, 0, 0, 0, 0);
			items->SavegameBox->Select(AnswerRetry);
		}
		break;
	case ActionSave:
		if (result == -19) {
			Repeat(action);
			asks = false;
		} else if (result == -20 || result == -18 || result == -14 || result == -13 || result == -10) {
			items->MenuBox->SetText("IO_InsertCorrectCardError", "IO_Retry", AnswerRetry, "IO_Cancel", AnswerCancel, 0, 0, 0, 0);
			items->MenuBox->Select(AnswerRetry);
		} else {
			items->MenuBox->SetText("IO_GenericSaveError", "IO_Retry", AnswerRetry, "IO_Cancel", AnswerCancel, 0, 0, 0, 0);
			items->MenuBox->Select(AnswerRetry);
		}
		break;
	case ActionLoad:
		if (result == -19) {
			Repeat(action);
			asks = false;
		} else {
			items->SavegameBox->SetText("IO_GenericLoadError", "IO_Retry", AnswerRetry, "IO_Cancel", AnswerCancel, 0, 0, 0, 0);
			items->SavegameBox->Select(AnswerRetry);
		}
		break;
	case ActionList:
		if (result == -18) {
			items->SavegameBox->SetText("IO_CardNotFormattedError", "IO_Format", AnswerFormat, "IO_Retry", AnswerRetry, "IO_CancelFormatForward", AnswerForward, "IO_CancelFormatTitleScreen", AnswerTitleScreen);
			items->SavegameBox->Select(AnswerRetry);
		} else if (result == -16) {
			items->SavegameBox->SetText("IO_TooManySavegamesError", "IO_OK", AnswerShowSaves, 0, 0, 0, 0, 0, 0);
			items->SavegameBox->Select(AnswerShowSaves);
		} else if (result == -19) {
			Repeat(action);
			asks = false;
		} else if (result == -17) {
			isDone = true;
			ShowNoSpace();
			asks = false;
		} else if (result == -20 || result == -10) {
			isDone = true;
			ShowNoCard();
			asks = false;
		} else {
			isDone = true;
			ShowNoValidCard();
			asks = false;
		}
		break;
	}
	if (asks) {
		HideWarning();
		States.push_back(StateMessage);
		if (action == ActionSave)
			items->MenuBox->Show();
		else
			items->SavegameBox->Show();
	}
	return isDone;
}

// 0x0043B2C0
void mcFeMemCard::Update()
{
	UpdateStates();
	if (IsActive())
		UpdateWarning();
	mcUiGroup::Update();
}

// 0x0043B2E0
void mcFeMemCard::CardFinished(int result)
{
	bool isDone = true;
	if (result) {
		int action = SecondAction ? SecondAction : Action;
		switch (action) {
		case ActionProbe:
		case ActionUnknown2:
			Reset(false);
			break;
		case ActionCreate:
		case ActionSave:
		case ActionLoad:
		case ActionList:
		case ActionFormat:
			Reset(true);
			isDone = ShowError(action, result);
			break;
		}
	} else {
		if (!States.empty() && States.size() != 1 && (States.size() != 2 || States[0] != StateCloseWarning))
			return;
		if (!States.empty() && States.back() == StateLoading)
			return;
		if (SecondAction) {
			SecondAction = ActionNone;
			Reset(true);
			Repeat(Action);
			return;
		}
		Action = ActionNone;
	}
	if (isDone) {
		Action = ActionNone;
		SecondAction = ActionNone;
		if (Callback && User)
			(User->*Callback)(result);
	}
}

// 0x0043B3F0
mcFeMemCard::mcFeMemCard(const char *name, int priority)
	: mcUiGroup(name, priority, 0), Unknown74(0), Action(ActionNone), SecondAction(ActionNone), User(0), Callback(0),
	MsgFadeDuration(0.5f), AccessWarningMinDuration(2.0f), Sound(0), UnknownA0(false), Result(0), FadeEnd(0.0f), Shown(false),
	WarningEnd(0.0f)
{
	Exists = true;
	Card = MEMCARD;
	Card->SetCallback(this, static_cast<mcMemCard::Callback>(&mcFeMemCard::CardFinished));
#line 46
	Entries = NEW mcMemCard::Entry[mcMemCard::MaxSaves];
	States.reserve(10);
#line 50
	Sound = NEW sndControl("ui:screen_display");
	Sound->SetGroup(AUDIOMGR->PauseGroup);
}

// LINK merged what follows with functions of other files.
// 0x004069C0
void mcFeMemCard::Unknown4069C0(bool)
{
}

// 0x005C3560
void mcFeMemCard::Unknown5C3560()
{
}
