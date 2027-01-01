// The file name is in the exe, next to the allocations. The names of the methods are ours.
#include "mcfe/helppopup.h"
#include "mcfe/hub.h"
#include "mcfe/names.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "ui/base.h"
#include "ui/text.h"


// #line gives an allocation its original line number, which the exe holds.

class mcFeHelpPopupWidgets : public datRefCount {
public:
	uiRef<uiDynamicText> Text;           // +0x08
};

bool mcFeHelpPopup::Exists;

// 0x0043F930
void mcFeHelpPopup::Open(const wchar_t *text)
{
	Text = text;
	HUB->Open(mcFEHub::ScreenHelpPopup);
}

// The same code as in mcFeMemCard.
// 0x00439320
float mcFeHelpPopup::GetProgress(float end, float length)
{
	float start = end - length;
	if (end - start != 0.0f)
		return Max(0.0f, Min(1.0f, (datTimeManager::GetElapsedTime() - start) / (end - start)));
	return 1.0f;
}

// 0x0043F950
void mcFeHelpPopup::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
	char name[100];
	formatf(name, sizeof(name), "%s.MsgFadeDuration", Name->Get());
	parser.AddValue(name, &MsgFadeDuration);
}

// 0x0043F9A0
mcFeHelpPopup::mcFeHelpPopup(const char *name, int priority)
	: mcUiGroup(name, priority, 0), MsgFadeDuration(0.5f), OpenSound(0), FadeEnd(0.0f), Shown(true), Text(0)
{
	Exists = true;
#line 35
	OpenSound = NEW sndControl("ui:accept");
	OpenSound->SetGroup(AUDIOMGR->PauseGroup);
}

// 0x0043FAA0
void mcFeHelpPopup::Show()
{
	uiRef<uiWidget> colors;
	Shown = true;
	FadeEnd = datTimeManager::GetElapsedTime() + MsgFadeDuration;
	Items->Text->SetText(Text);
	Items->Text->SetActive(true);
	uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors");
	static_cast<mcFeColors &>(*colors).SetMessageMode(true, true);
	OpenSound->Stop();
	OpenSound->Play();
}

// 0x0043FB40
void mcFeHelpPopup::Hide()
{
	Shown = false;
	FadeEnd = datTimeManager::GetElapsedTime() + MsgFadeDuration;
	uiRef<uiWidget> colors;
	uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors");
	static_cast<mcFeColors &>(*colors).SetMessageMode(false, true);
	OpenSound->Stop();
	OpenSound->Play();
}

// 0x0043FBC0
bool mcFeHelpPopup::IsMoving()
{
	uiRef<uiWidget> colors;
	float time = datTimeManager::GetElapsedTime();
	uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors");
	return FadeEnd > time || static_cast<mcFeColors &>(*colors).IsMessageModeChanging();
}

// 0x0043FC50
void mcFeHelpPopup::UpdatePerimeter()
{
	mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
	perimeter->SetButton(mcUiPerimeter::ButtonAccept, "", true, 0, 0, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::ButtonCancel, "BT_back_to_previous_screen", true, this, uiInputCancel, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::Button2, "", true, 0, 0, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::Button3, "", true, 0, 0, &uiWidget::ReceiveEvent);
}

// 0x0043FD20
mcFeHelpPopup::~mcFeHelpPopup()
{
	DeleteWidgets();
	delete OpenSound;
	Exists = false;
}

// 0x0043FD60
void mcFeHelpPopup::Update()
{
	if (IsActive()) {
		mcFeHelpPopupWidgets *items = Items;
		uiRef<mcFeColors> colors = HUB->GetColors();
		float progress = GetProgress(FadeEnd, MsgFadeDuration);
		float alpha = Shown ? progress : 1.0f - progress;
		Vector4 color;
		color.Scale(colors->GetColor(mcFeColors::MessageTextRegular, false), alpha);
		items->Text->SetBlendColor(color, 1);
		alpha = Shown ? progress : 1.0f - progress;
		color.Scale(colors->GetColor(mcFeColors::MessageTextShadow, false), alpha);
		items->Text->SetShadowColor(color, 1);
		UpdatePerimeter();
	}
	mcUiGroup::Update();
}

// 0x0043FEC0
void mcFeHelpPopup::CreateWidgets()
{
#line 52
	mcFeHelpPopupWidgets *items = Items = NEW mcFeHelpPopupWidgets;
	mcUiGroup::CreateWidgets();
#line 56
	items->Text = NEW uiDynamicText("HelpPopupText", 100, 100, 0, "", 400, 0);
	items->Text->SetFont("navigator_largest");
	items->Text->SetActive(false);
	Input->AddReceiver(this, uiInputExtra2, &uiWidget::ReceiveEvent);
}

// 0x00440000
void mcFeHelpPopup::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if ((sender == Input || sender == HUB->GetPerimeter()) && (event == uiInputExtra2 || event == uiInputCancel) && AcceptsInput())
		HUB->Back();
}

// 0x004235F0, the same code as in other screens
void mcFeHelpPopup::DeleteWidgets()
{
	Items = 0;
	mcUiGroup::DeleteWidgets();
}
