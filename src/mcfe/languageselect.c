// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/languageselect.h"
#include "mcfe/colors.h"
#include "mcfe/hub.h"
#include "mcfe/listmenu.h"
#include "mcfe/menus.h"
#include "mcfe/names.h"
#include "mcgame/gamestate.h"
#include "mcgame/mcdata.h"
#include "mcgame/options.h"
#include "mcgame/pcoptions.h"
#include "mcui/flowcontrol.h"
#include "mcui/perimeter.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "text/language.h"
#include "ui/base.h"


// #line gives an allocation its original line number, which the exe holds.

// The number of the pictures in the big icons, among those of mainmenu.c.
enum { PicturesLanguage = 65 };

class mcFeLanguageSelectWidgets : public datRefCount {
public:
	uiRef<mcFeLanguageSelectListMenu> List; // +0x08
	uiRef<mcFeBigIcons> BigIcons;        // +0x0C
	datRef<mcUiFlowControl> FlowControl; // +0x10, for the pictures: its only group follows the list
};

// 0x004414B0
bool mcFeLanguageSelect::AcceptsInput()
{
	return !IsMoving() || State == StateActive;     // "and" would make more sense
}

// 0x004414E0, the same code as in other screens
void mcFeLanguageSelect::Draw()
{
	mcUiGroup::Draw();
}

// 0x00441500
void mcFeLanguageSelect::FileIO(datParser &parser)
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

// 0x004415E0
mcFeLanguageSelect::mcFeLanguageSelect(const char *name, int priority)
	: mcUiGroup(name, priority, 0),
	State(StateActive),
	Fade(FadeNone),
	FadeEnd(0.0f),
	FadeInAnimLength(1.0f),
	FadeInAnimDelay(1.0f),
	FadeOutAnimLength(1.0f),
	ListShowDelay(0.8f),
	ListShown(false),
	FirstStart(false),
	Selected(txtLanguage::ENGLISH),
	Color(1.0f, 1.0f, 1.0f, 1.0f)
{
}

// 0x004416D0
void mcFeLanguageSelect::Show()
{
	State = StateActive;
	Items->List->SetCursor(LanguageID, -1);
	Items->List->Show();
	Items->BigIcons->Show();
}

// 0x00441710
void mcFeLanguageSelect::Hide()
{
	Items->List->Hide();
	Items->BigIcons->Hide();
	State = StateDone;
}

// 0x00441740
bool mcFeLanguageSelect::IsMoving()
{
	return Items->List->IsMoving() || Items->BigIcons->Unknown36() || Fade != FadeNone;
}

// 0x00441780
void mcFeLanguageSelect::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcFEHub *hub = HUB;
	mcFeLanguageSelectWidgets *items = Items;
	mcUiGroup::HandleEvent(sender, event, data);
	if (event == uiInputCancel) {
		if (AcceptsInput() && !FirstStart) {
			State = StateDone;
			hub->Back();
		}
	} else if (event == uiInputAccept) {
		if (AcceptsInput() && items->List->HasCursor()) {
			Selected = items->List->GetCursorKey();
			bool changed = false;
			if (LanguageID != Selected) {
				changed = true;
				PCOptions.SetLanguage(Selected);
				if (Selected != txtLanguage::ENGLISH)
					Options.SetSubtitles(true);
				PCOptions.SaveChanges();
			}
			if (!FirstStart && !changed) {
				State = StateDone;
				hub->Back();
			} else {
				GAMESTATE->Post(mcGameStateBase::REQUEST_RELOAD_FRONTEND);
			}
			FirstStart = false;
		}
	}
}

// 0x004418B0
void mcFeLanguageSelect::UpdatePerimeter()
{
	mcFEHub *hub = HUB;
	mcFeLanguageSelectWidgets *items = Items;
	if (hub->GetCurrentScreen() == mcFEHub::ScreenLanguageSelect && !hub->IsChanging()) {
		mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
		const char *accept = "";
		const char *cancel = "";
		char text[100];
		if (!IsMoving()) {
			if (!FirstStart)
				cancel = "BT_back_to_previous_screen";
			if (items->List->HasCursor()) {
				__int64 language = items->List->GetCursorKey();
				formatf(text, sizeof(text), "BT_ok_to_change_language_%s", LanguageCodes[language]);
				accept = text;
			}
		}
		perimeter->SetButton(mcUiPerimeter::ButtonAccept, accept, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::ButtonCancel, cancel, true, this, uiInputCancel, &uiWidget::ReceiveEvent);
	}
}

// 0x004419E0
mcFeLanguageSelect::~mcFeLanguageSelect()
{
	DeleteWidgets();
}

// 0x00441A10
void mcFeLanguageSelect::Update()
{
	if (IsActive()) {
		mcFeLanguageSelectWidgets *items = Items;
		uiRef<uiWidget> colors;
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
				Fade = FadeNone;
			}
		}
		uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors");
		// mcFeSavegameSelect gives this color to its pictures. There are none here.
		static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::GenericMessageModeMultiplier, false);
		UpdatePerimeter();
		int row = items->List->GetCursorRow();
		if (row != items->FlowControl->CurrentGroup->Selected) {
			items->FlowControl->FirstGroup->Select(row);
			items->FlowControl->Reset();
			items->BigIcons->Move(1, items->FlowControl->LastPath, items->FlowControl->CurrentPath);
		}
		mcUiGroup::Update();
	}
}

// 0x00441BF0
void mcFeLanguageSelect::CreateWidgets()
{
#line 35
	mcFeLanguageSelectWidgets *items = Items = NEW mcFeLanguageSelectWidgets;
	mcUiGroup::CreateWidgets();
#line 40
	items->FlowControl = NEW mcUiFlowControl;
	mcUiFlowControl::SelectionGroup *group = NEW mcUiFlowControl::SelectionGroup(30, PicturesLanguage);
	group->AddOption("one", 0, -1, 0, txtLanguage::ENGLISH, true);
	group->AddOption("two", 0, -1, 0, txtLanguage::GERMAN, true);
	group->AddOption("three", 0, -1, 0, txtLanguage::ITALIAN, true);
	group->AddOption("four", 0, -1, 0, txtLanguage::FRENCH, true);
	group->AddOption("five", 0, -1, 0, txtLanguage::SPANISH, true);
	items->FlowControl->SetFirstGroup(group);
#line 49
	items->List = NEW mcFeLanguageSelectListMenu(mcFeNames::LanguageSelectList, 0);
	items->List->SetInput(Input);
	items->List->AddLanguage(txtLanguage::ENGLISH, "English", 0);
	items->List->AddLanguage(txtLanguage::GERMAN, "Deutsch", 0);
	items->List->AddLanguage(txtLanguage::ITALIAN, "Italiano", 0);
	items->List->AddLanguage(txtLanguage::FRENCH, "Fran\xE7" "ais", 0);
	items->List->AddLanguage(txtLanguage::SPANISH, "Espa\xF1ol", 0);
#line 57
	items->BigIcons = NEW mcFeBigIcons(mcFeNames::LanguageSelectBigIcons, 30);
	items->BigIcons->AddPicture(PicturesLanguage, "ui_img_language_english", 0, txtLanguage::ENGLISH);
	items->BigIcons->AddPicture(PicturesLanguage, "ui_img_language_german", 0, txtLanguage::GERMAN);
	items->BigIcons->AddPicture(PicturesLanguage, "ui_img_language_italian", 0, txtLanguage::ITALIAN);
	items->BigIcons->AddPicture(PicturesLanguage, "ui_img_language_french", 0, txtLanguage::FRENCH);
	items->BigIcons->AddPicture(PicturesLanguage, "ui_img_language_spanish", 0, txtLanguage::SPANISH);
	items->BigIcons->SetFlowControl(items->FlowControl);
	items->BigIcons->PrepareForUsage();
	items->FlowControl->Reset();
}

// 0x004235F0, the same code as in other screens
void mcFeLanguageSelect::DeleteWidgets()
{
	Items.Release();
	mcUiGroup::DeleteWidgets();
}
