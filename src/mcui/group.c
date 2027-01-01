// The file name is in the exe. For the other names see the header.
#include "mcui/group.h"
#include "mcui/perimeter.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/mcdata.h"
#include "mcgame/options.h"
#include "mcgame/memcard.h"
#include "core/output.h"
#include "data/args.h"
#include "snd_control/control.h"
#include "ui/base.h"
#include "ui/variable.h"


// #line gives an allocation its original line number, which the exe holds.

// 0x00463010
void mcUiGroup::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (sender == Input && AcceptsInput()) {
		if (event == uiInputAccept) {
			if (HasAcceptSound()) {
				AcceptSound->Stop();
				AcceptSound->Play();
			}
		} else if (event == uiInputCancel) {
			if (HasCancelSound()) {
				CancelSound->Stop();
				CancelSound->Play();
			}
		}
	}
}

// 0x00463090
void mcUiGroup::SetInputActive(bool active)
{
	Input->SetActive(active);
	if (active)
		Input->Reset();
}

// 0x004630C0
mcUiGroup::mcUiGroup(const char *name, int priority, const uiRef<uiMaster> &master) : uiGroup(name, priority, master)
{
	RefCount++;
	AcceptSound = 0;
	CancelSound = 0;
	ShowsProfile = true;
	SetActive(false);
#line 28
	AcceptSound = NEW sndControl("ui:accept");
	CancelSound = NEW sndControl("ui:x_button");
	AcceptSound->SetGroup(AUDIOMGR->PauseGroup);
	CancelSound->SetGroup(AUDIOMGR->PauseGroup);
	RefCount--;
}

// 0x004631C0
void mcUiGroup::CreateWidgets()
{
	char name[100];
	formatf(name, sizeof(name), "%s_%s", GetName(), "Input");
#line 56
	Input = NEW uiInput(name, 0);
	Input->SetActive(false);
	Input->AddReceiver(this, uiInputAccept, &uiWidget::ReceiveEvent);
	Input->AddReceiver(this, uiInputCancel, &uiWidget::ReceiveEvent);
}

// 0x004632D0
void mcUiGroup::Update()
{
	uiGroup::Update();
	if (IsActive()) {
		mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find("Perimeter", "mcUiPerimeter"));
		if (perimeter) {
			if (ShowsProfile) {
				if (MEMCARD->HasName())
					perimeter->SetButton(mcUiPerimeter::Button4, Options.PlayerName, false, 0, 0, &uiWidget::ReceiveEvent);
				else
					perimeter->SetButton(mcUiPerimeter::Button4, "IO_NoSavegameActive", true, 0, 0, &uiWidget::ReceiveEvent);
			} else
				perimeter->SetButton(mcUiPerimeter::Button4, "", false, 0, 0, &uiWidget::ReceiveEvent);
		}
		if (datArgParser::Get("autoprogressfe") || datArgParser::Get("cyclegamefe")) {
			if (AcceptsInput() && Input->IsActive())
				HandleEvent(Input, uiInputAccept, 0);
		}
	}
}

// 0x004633F0
uiRef<uiVariable> mcUiGroup::FindVariable(const char *name)
{
	return static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(name, "uiVariable"));
}

// 0x00463440
void mcUiGroup::DeleteWidgets()
{
	Input = 0;
}

// 0x00463460
mcUiGroup::~mcUiGroup()
{
	DeleteWidgets();
	delete AcceptSound;
	delete CancelSound;
}
