// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/usernames.h"
#include "mcfe/heading.h"
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcfe/keyboard.h"
#include "mcfe/memcard.h"
#include "mcfe/names.h"
#include "data/unicode.h"
#include "mcgame/memcard.h"
#include "mcgame/options.h"
#include "ui/base.h"


// #line gives an allocation its original line number, which the exe holds.

class mcFeUserNamesWidgets : public datRefCount {
public:
	uiRef<mcFeHeading> Heading;                          // +0x08
	uiRef<uiInput> KeyboardInput;                        // +0x0C
	uiRef<mcFeKeyboard> Keyboard;                        // +0x10
};

// 0x0042F230, the same code as in other screens
void mcFeUserNames::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
}

// Other classes have the same code.
// 0x0043CAB0
bool mcFeUserNames::AcceptsInput()
{
	return !IsMoving();
}

// 0x0043CAC0
mcFeUserNames::mcFeUserNames(const char *name, int priority) : mcUiGroup(name, priority, 0)
{
}

// 0x0043CB70
void mcFeUserNames::Show()
{
	wchar_t name[20];
	char text[20];
	Visible = true;
	Items->Heading->Show(false);
	Input->SetActive(false);
	State = StateKeyboard;
	ActivatesKeyboard = true;
	Items->KeyboardInput->SetActive(false);
	Items->Keyboard->Show(false);
	if (!mcFeInternet::GetName(0, name, sizeof(name))) {
		text[0] = 0;
	} else {
		char *dest = text;
		const wchar_t *src = name;
		while ((*dest++ = (char)*src++) != 0)
			;
	}
	Items->Keyboard->SetText(text);
	Items->Keyboard->ResetCursor();
	if (text[0])
		Items->Keyboard->SetCursorToAcceptKey();
}

// 0x0043CC30
void mcFeUserNames::Hide()
{
	if (Items->Heading->IsVisible())
		Items->Heading->Hide(false);
	Visible = false;
}

// 0x0043CC60
bool mcFeUserNames::IsMoving()
{
	return Items->Heading->IsMoving();
}

// 0x0043CC70
mcFeUserNames::~mcFeUserNames()
{
	Items.Release();
}

// 0x0043CCA0
void mcFeUserNames::UpdatePerimeter()
{
	const char *accept = "";
	const char *cancel = "";
	mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
	if (HUB->GetCurrentScreen() == mcFEHub::ScreenUserNames && !HUB->IsChanging() && !IsMoving()) {
		accept = "BT_ok_to_press_key";
		cancel = "BT_back_to_previous_screen";
	}
	perimeter->SetButton(mcUiPerimeter::ButtonAccept, accept, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::ButtonCancel, cancel, true, this, uiInputCancel, &uiWidget::ReceiveEvent);
}

// 0x0043CDA0
void mcFeUserNames::CreateWidgets()
{
#line 135
	mcFeUserNamesWidgets *items = Items = NEW mcFeUserNamesWidgets;
	mcUiGroup::CreateWidgets();
#line 147
	items->Heading = NEW mcFeHeading("Network_UserNames_Heading", "NetUserNames_Heading", 10);
#line 156
	items->Keyboard = NEW mcFeKeyboard("UserNameKeyboard", 0);
	items->Keyboard->Hide(false);
	items->Keyboard->Create(7, 10, 16, "", mcUiKeyboard::KEYS_DIGITS | mcUiKeyboard::KEYS_LETTERS);
	items->Keyboard->SetIgnoresMessageMode(false);
#line 162
	items->KeyboardInput = NEW uiInput("UserNameKeyboardInput", 0);
	items->KeyboardInput->SetActive(false);
	items->KeyboardInput->AddReceiver(items->Keyboard, uiInputAny, &uiWidget::ReceiveEvent);
	items->Keyboard->AddReceiver(this, mcUiKeyboardAccepted, &uiWidget::ReceiveEvent);
	items->Keyboard->AddReceiver(this, mcUiKeyboardCancelled, &uiWidget::ReceiveEvent);
}

// 0x004235F0, the same code as in other screens
void mcFeUserNames::DeleteWidgets()
{
	Items.Release();
	mcUiGroup::DeleteWidgets();
}

// 0x0043CFD0
void mcFeUserNames::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	USES_UNICODE;
	mcUiGroup::HandleEvent(sender, event, data);
	if (State == StateKeyboard) {
		bool accepted = event == uiInputAccept || event == mcUiKeyboardAccepted;
		if (accepted) {
			char name[17];
			mcUiTrimText(name, sizeof(name), Items->Keyboard->GetText());
			if (name[0]) {
				Items->KeyboardInput->SetActive(false);
				Items->Keyboard->Hide(false);
				Input->Reset();
				Input->SetActive(true);
				Options.SetUserName(UNICODE_COPY(name));
				if (MEMCARD->GetName()[0] && MEMCARD->NeedsSave()) {
					HUB->GetMemCard()->Save(true);
					State = StateSaving;
				} else {
					HUB->Open(mcFEHub::ScreenNetworkLogin);
					State = StateDone;
				}
			}
		} else if (event == mcUiKeyboardCancelled || event == uiInputCancel) {
			Items->KeyboardInput->SetActive(false);
			Items->Keyboard->Hide(false);
			Input->Reset();
			Input->SetActive(true);
			HUB->Back();
		}
	}
}

// 0x0043D160
void mcFeUserNames::Update()
{
	if (IsActive()) {
		if (ActivatesKeyboard && !IsMoving()) {
			Items->KeyboardInput->SetActive(true);
			Items->KeyboardInput->Reset();
			ActivatesKeyboard = false;
		}
		if (State == StateSaving && !HUB->GetMemCard()->IsBusy()) {
			HUB->Open(mcFEHub::ScreenNetworkLogin);
			State = StateDone;
		}
		UpdatePerimeter();
		mcUiGroup::Update();
	}
}
