// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/titlescreen.h"
#include "mcfe/colors.h"
#include "mcfe/hub.h"
#include "mcfe/msgbox.h"
#include "mcfe/names.h"
#include "core/output.h"
#include "data/parser.h"
#include "input/mouse.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcgame/layermgr.h"
#include "mcgame/mcdata.h"
#include "ui/base.h"
#include "ui/image.h"
#include "ui/text.h"
#include "ui/timer.h"
#include "vector/mathutil.h"


// #line gives an allocation its original line number, which the exe holds.

class mcFeTitleScreenWidgets : public datRefCount {
public:
	uiRef<uiTranslatedText> PressStart;  // +0x08
	uiRef<uiTimer> AttractTimer;         // +0x0C
	uiRef<uiImage> ImageLeft;            // +0x10
	uiRef<uiImage> ImageRight;           // +0x14
	uiRef<mcFeMsgBox> MsgBox;            // +0x18
};

static int MovieCount;                   // how often the intro has been shown

// 0x00444990
void mcFeTitleScreen::Hide()
{
	AnimEnd = datTimeManager::GetElapsedTime() + FadeOutAnimLength;
	State = HidingText;
}

// 0x004449B0
bool mcFeTitleScreen::IsMoving()
{
	return State != Still;
}

// 0x0043CAB0, the same code as in other screens
bool mcFeTitleScreen::AcceptsInput()
{
	return !IsMoving();
}

// 0x004449C0
void mcFeTitleScreen::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
	char key[100];
	formatf(key, sizeof(key), "%s.FadeInAnimLength", Name->Get());
	parser.AddValue(key, &FadeInAnimLength);
	formatf(key, sizeof(key), "%s.FadeInAnimDelay", Name->Get());
	parser.AddValue(key, &FadeInAnimDelay);
	formatf(key, sizeof(key), "%s.FadeOutAnimLength", Name->Get());
	parser.AddValue(key, &FadeOutAnimLength);
	formatf(key, sizeof(key), "%s.PressStartColor", Name->Get());
	parser.AddValue(key, &PressStartColor);
}

// 0x00444AA0
mcFeTitleScreen::mcFeTitleScreen(const char *name, int priority) : mcUiGroup(name, priority, 0), State(Still), AnimEnd(0.0f),
	FadeInAnimLength(1.0f), FadeInAnimDelay(1.0f), FadeOutAnimLength(1.0f), PressStartColor(1.0f, 1.0f, 1.0f, 1.0f),
	ImageColor(1.0f, 1.0f, 1.0f, 1.0f), TextColor(1.0f, 1.0f, 1.0f, 1.0f)
{
	ShowsProfile = false;
}

// 0x00444BA0
void mcFeTitleScreen::Show(bool first)
{
	Mode = Normal;
	if (first) {
		AnimEnd = datTimeManager::GetElapsedTime() + FadeInAnimLength;
		State = ShowingAll;
	} else {
		AnimEnd = datTimeManager::GetElapsedTime() + (FadeInAnimDelay + FadeInAnimLength);
		State = ShowingText;
	}
	mcFeTitleScreenWidgets *items = Items;
	if (items->AttractTimer)
		items->AttractTimer->Start();
}

// 0x00444BF0
void mcFeTitleScreen::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcFEHub *hub = HUB;
	mcUiGroup::HandleEvent(sender, event, data);
	if (Mode == AskingToQuit) {
		if (event == uiTimerExpired) {
			if (AcceptsInput())
				Items->AttractTimer->Start();
		} else if (event == mcFeMsgBoxClosed) {
			switch (static_cast<uiItemEventData &>(*data).Value) {
			case AnswerYes:
				GAMESTATE->Post(mcGameStateBase::REQUEST_QUIT);
				break;
			case AnswerNo:
				Mode = Normal;
				break;
			}
			Input->SetActive(true);
			Input->Reset();
		}
		return;
	}
	if (AcceptsInput() && event == uiInputCancel) {
		Items->MsgBox->SetText("MB_ConfirmQuit", "IO_OK", AnswerYes, "IO_Cancel", AnswerNo, 0, 0, 0, 0);
		Items->MsgBox->Select(AnswerNo);
		Items->MsgBox->Show();
		Input->SetActive(false);
		Mode = AskingToQuit;
	} else if ((event == uiInputAccept || event == uiInputStart) && AcceptsInput()) {
		hub->Open(mcFEHub::ScreenSavegameSelect);
		if (event == uiInputStart)
			AcceptSound->Play();
	} else if (event == uiTimerExpired && AcceptsInput()) {
		Displayf("Movie played %d Times so far...", ++MovieCount);
		NextRace.SetMovieName("mc2intro.pss");
		GAMESTATE->Post(mcGameStateBase::REQUEST_MOVIE);
		GameMode = MODE_CAREER;
		mcLayerMgr *layers = mcLayerMgr::Get();
		if (layers->GetLayer(mcLayerMgr::LAYER_FRONTEND)->IsLoaded()) {
			layers->GetLayer(mcLayerMgr::LAYER_FRONTEND);    // the exe does ask twice; the result is not used
			AttractMode = true;
		}
	}
}

// 0x00444DD0
mcFeTitleScreen::~mcFeTitleScreen()
{
	Items.Release();
}

// 0x00444E00
void mcFeTitleScreen::UpdatePerimeter()
{
	mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
	if (HUB->GetCurrentScreen() == mcFEHub::ScreenTitle && !HUB->IsChanging()) {
		perimeter->SetButton(mcUiPerimeter::ButtonAccept, "", true, 0, 0, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::ButtonCancel, "", true, 0, 0, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button2, "", true, 0, 0, &uiWidget::ReceiveEvent);
	}
}

// 0x00444EE0
void mcFeTitleScreen::Update()
{
	if (IsActive()) {
		mcFeTitleScreenWidgets *items = Items;
		uiRef<mcFeColors> colors = HUB->GetColors();
		UpdatePerimeter();
		if (ioMouse::GetPressedButtons() & 1)
			HandleEvent(this, uiInputStart, 0);
		Vector4 image;
		Vector4 text;
		switch (State) {
		case Still:
			image.Set(ImageColor);
			text.Set(TextColor);
			break;
		case ShowingAll:
			image.Set(1.0f, 1.0f, 1.0f, 1.0f);
			text.Set(1.0f, 1.0f, 1.0f, 1.0f);
			State = Still;
			break;
		case ShowingText: {
			float alpha = 1.0f;
			float time = datTimeManager::GetElapsedTime();
			if (AnimEnd > time)
				alpha = Max(0.0f, (time - (AnimEnd - FadeInAnimLength)) / FadeInAnimLength);
			else
				State = Still;
			image.Set(1.0f, 1.0f, 1.0f, 1.0f);
			text.Set(PressStartColor);
			text.w = alpha;
			break;
		}
		case HidingText: {
			float time = datTimeManager::GetElapsedTime();
			float alpha = 0.0f;
			if (AnimEnd > time)
				alpha = 1.0f - (time - (AnimEnd - FadeOutAnimLength)) / FadeOutAnimLength;
			else
				State = Still;
			image.Set(ImageColor);
			text.Set(PressStartColor);
			text.w = alpha;
			break;
		}
		}
		ImageColor.Set(image);
		image.Multiply(colors->GetColor(mcFeColors::GenericMessageModeMultiplier, false));
		items->ImageLeft->SetBlendColor(image, 0);
		items->ImageRight->SetBlendColor(image, 0);
		TextColor.Set(text);
		text.Multiply(colors->GetColor(mcFeColors::GenericMessageModeMultiplier, false));
		items->PressStart->SetBlendColor(text, 0);
		mcUiGroup::Update();
	}
}

// 0x00445250
void mcFeTitleScreen::CreateWidgets()
{
#line 49
	Items = NEW mcFeTitleScreenWidgets;
	mcFeTitleScreenWidgets *items = Items;
	mcUiGroup::CreateWidgets();
#line 53
	items->PressStart = NEW uiTranslatedText("TitleScreenPressStart.txt", "TS_PressStart", 100, 200, -10, 0);
#line 59
	items->AttractTimer = NEW uiTimer("attractTimer", 60.0f, false, true, 0);
	items->AttractTimer->SetRestartOnInput(true);
	Input->AddReceiver(items->AttractTimer, uiInputAny, &uiWidget::ReceiveEvent);
	items->AttractTimer->AddReceiver(this, uiTimerExpired, &uiWidget::ReceiveEvent);
#line 68
	items->ImageLeft = NEW uiImage("TitleImageLeft", "ui_loadiscreenimage_lft", 0, 0, 0, 0, 0);
	items->ImageRight = NEW uiImage("TitleImageRight", "ui_loadiscreenimage_right", 0, 0, 0, 0, 0);
	Input->AddReceiver(this, uiInputStart, &uiWidget::ReceiveEvent);
#line 77
	items->MsgBox = NEW mcFeMsgBox("Exit_Confirmation", -100);
	items->MsgBox->AddReceiver(this, mcFeMsgBoxClosed, &uiWidget::ReceiveEvent);
}

// 0x004414E0, the same code as in other screens
void mcFeTitleScreen::Draw()
{
	mcUiGroup::Draw();
}

// 0x004235F0, the same code as in other screens
void mcFeTitleScreen::DeleteWidgets()
{
	Items.Release();
	mcUiGroup::DeleteWidgets();
}
