// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/msgbox.h"
#include "mcfe/colors.h"
#include "mcfe/hub.h"
#include "mcfe/listmenu.h"
#include "mcfe/names.h"
#include "core/output.h"
#include "data/parser.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "ui/base.h"
#include "ui/text.h"


// #line gives an allocation its original line number, which the exe holds.

class mcFeMsgBoxWidgets : public datRefCount {
public:
	uiRef<mcFeMsgBoxListMenu> List;      // +0x08
	uiRef<uiDynamicText> Text;           // +0x0C
	datRef<uiItemEventData> ItemData;    // +0x10
};

// 0x004474A0
void mcFeMsgBox::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
	char key[100];
	formatf(key, sizeof(key), "%s.TextFadeAnimLength", Name->Get());
	parser.AddValue(key, &TextFadeAnimLength);
}

// 0x004474F0
mcFeMsgBoxListMenu::mcFeMsgBoxListMenu(const char *name, int priority)
	: mcFeListMenu(name, 1, 4, priority, false, "navigator_largest", false)
{
	SetTuned(false);
	SetTextColumn(0, 60);
	CursorMinPulseValue = 0.0f;
	CreateTexts();
	IgnoresMessageMode = true;
}

// 0x00447590
mcFeMsgBoxListMenu::~mcFeMsgBoxListMenu()
{
}

// 0x004475A0
mcFeMsgBox::mcFeMsgBox(const char *name, int priority) : mcUiGroup(name, priority, 0), State(Still), FadeEnd(0.0f), Accepted(false)
{
	TextFadeAnimLength = 0.3f;
	HidesWhenAccepted = true;
}

// 0x00447660
bool mcFeMsgBox::IsMoving()
{
	return State == Appearing || State == Disappearing || Items->List->IsMoving();
}

// 0x00447690
void mcFeMsgBox::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcFeMsgBoxWidgets *items = Items;
	if (IsMoving())
		return;
	switch (event) {
	case uiInputAccept:
	case uiInputStart:
		if (items->List->HasCursor()) {
			Accepted = true;
			items->ItemData->Index = items->List->GetCursorRow();
			items->ItemData->Value = (int)items->List->GetCursorKey();
			SendEvent(mcFeMsgBoxAccepted, (uiEventData *)items->ItemData);
			if (HidesWhenAccepted)
				Hide();
		}
		break;
	case mcUiListMenuClicked:
		Accepted = true;
		items->List->SetCursorRow(static_cast<uiItemEventData &>(*data).Index, -1);
		SendEvent(mcFeMsgBoxAccepted, data);
		if (HidesWhenAccepted)
			Hide();
		break;
	}
}

// 0x004477C0
void mcFeMsgBox::SetAnswers(const char *answer1, unsigned int value1, const char *answer2, unsigned int value2,
	const char *answer3, unsigned int value3, const char *answer4, unsigned int value4)
{
	mcFeMsgBoxWidgets *items = Items;
	items->List->Clear(true);
	if (answer1) {
		mcUiListMenu::Item *item = items->List->AddItem(value1, 0);
		items->List->SetText(item, 0, STRINGTABLE.Get(answer1)->GetText());
		if (answer2) {
			item = items->List->AddItem(value2, 0);
			items->List->SetText(item, 0, STRINGTABLE.Get(answer2)->GetText());
			if (answer3) {
				item = items->List->AddItem(value3, 0);
				items->List->SetText(item, 0, STRINGTABLE.Get(answer3)->GetText());
				if (answer4) {
					item = items->List->AddItem(value4, 0);
					items->List->SetText(item, 0, STRINGTABLE.Get(answer4)->GetText());
				}
			}
		}
		items->List->SetCursorRow(0, -1);
	}
}

// 0x004478D0
void mcFeMsgBox::SetText(const char *text, const char *answer1, unsigned int value1, const char *answer2, unsigned int value2,
	const char *answer3, unsigned int value3, const char *answer4, unsigned int value4)
{
	Items->Text->SetTranslatedText(text);
	SetAnswers(answer1, value1, answer2, value2, answer3, value3, answer4, value4);
}

// 0x00447920
void mcFeMsgBox::Select(unsigned int value)
{
	Items->List->SetCursor(value, -1);
}

// 0x004479B0
void mcFeMsgBox::DeleteWidgets()
{
	Items.Release();
}

// 0x004479D0
void mcFeMsgBox::Show()
{
	uiRef<uiWidget> colors;
	SetActive(true);
	if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors"))
		static_cast<mcFeColors &>(*colors).SetMessageMode(true, true);
	Items->List->Show();
	State = Appearing;
	FadeEnd = datTimeManager::GetElapsedTime() + TextFadeAnimLength;
	Input->SetActive(false);
	Accepted = false;
}

// 0x00447A70
void mcFeMsgBox::Hide()
{
	uiRef<uiWidget> colors;
	if (State != Disappearing) {
		if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors"))
			static_cast<mcFeColors &>(*colors).SetMessageMode(false, true);
		Items->List->Hide();
		State = Disappearing;
		FadeEnd = datTimeManager::GetElapsedTime() + TextFadeAnimLength;
		Input->SetActive(false);
	}
}

// 0x00447B10
void mcFeMsgBox::UpdatePerimeter()
{
	mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
	if (perimeter && !HUB->IsChanging()) {
		const char *accept = State == Still ? "BT_Accept" : "";
		for (int i = 0; i < mcUiPerimeter::ButtonCount; i++) {
			if (i != mcUiPerimeter::ButtonAccept)
				perimeter->SetButton(i, "", true, 0, 0, &uiWidget::ReceiveEvent);
		}
		perimeter->SetButton(mcUiPerimeter::ButtonAccept, accept, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
	}
}

// 0x00447BD0
mcFeMsgBox::~mcFeMsgBox()
{
	DeleteWidgets();
}

// 0x00447C00
void mcFeMsgBox::Update()
{
	if (IsActive()) {
		mcFeMsgBoxWidgets *items = Items;
		uiRef<mcFeColors> colors = HUB->GetColors();
		Vector4 color;
		if (State == Appearing || State == Disappearing) {
			float time = datTimeManager::GetElapsedTime();
			color = colors->GetColor(mcFeColors::MessageBoxTextRegular, true);
			float alpha = Max(0.0f, Min(1.0f, (time - (FadeEnd - TextFadeAnimLength)) / TextFadeAnimLength));
			if (State == Disappearing)
				alpha = 1.0f - alpha;
			color.w *= alpha;
			items->Text->SetBlendColor(color, 0);
			color.Set(colors->GetColor(mcFeColors::MessageBoxTextShadow, true));
			color.w *= alpha;
			items->Text->SetShadowColor(color, 0);
			if (time >= FadeEnd && !Items->List->IsMoving()) {
				int lastState = State;
				State = Still;
				Input->SetActive(true);
				Input->Reset();
				if (lastState == Disappearing) {
					if (Accepted && items->List->HasCursor()) {
						items->ItemData->Index = items->List->GetCursorRow();
						items->ItemData->Value = (int)items->List->GetCursorKey();
						datRef<uiEventData> itemData(items->ItemData);
						SendEvent(mcFeMsgBoxClosed, itemData);
					}
					if (State != Appearing)
						SetActive(false);
				}
			}
		} else if (State == Still) {
			color = colors->GetColor(mcFeColors::MessageBoxTextRegular, true);
			items->Text->SetBlendColor(color, 0);
			color = colors->GetColor(mcFeColors::MessageBoxTextShadow, true);
			items->Text->SetShadowColor(color, 0);
		}
		UpdatePerimeter();
	}
	mcUiGroup::Update();
}

// 0x00447F10
void mcFeMsgBox::CreateWidgets()
{
	mcUiGroup::CreateWidgets();
#line 42
	Items = NEW mcFeMsgBoxWidgets;
	mcFeMsgBoxWidgets *items = Items;
	char name[100];
	formatf(name, sizeof(name), "%s-ListMenu", Name->Get());
#line 45
	items->List = NEW mcFeMsgBoxListMenu(name, 0);
	items->List->AddReceiver(this, mcUiListMenuClicked, &uiWidget::ReceiveEvent);
	items->List->SetInput(Input);
	formatf(name, sizeof(name), "%s-Description", Name->Get());
#line 50
	items->Text = NEW uiDynamicText(name, 0, 0, 0, "", 400, 0);
	items->Text->SetFont("navigator_largest");
	items->Text->SetShadow(true);
	items->Text->SetScale(0.8f, 0.8f);
	items->Text->SetPosition(405, 245);
#line 58
	items->ItemData = NEW uiItemEventData;
	Input->SetActive(false);
}
