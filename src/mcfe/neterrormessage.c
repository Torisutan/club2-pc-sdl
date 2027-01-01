// The file name is in the exe, next to the allocations. The names of the methods are ours.
#include "mcfe/neterrormessage.h"
#include "mcfe/hub.h"
#include "mcfe/msgbox.h"
#include "core/new.h"


// #line gives an allocation its original line number, which the exe holds.

class mcFeNetErrorMessageWidgets : public datRefCount {
public:
	uiRef<mcFeMsgBox> MsgBox;            // +0x08
};

// 0x0043F6B0
mcFeNetErrorMessage::mcFeNetErrorMessage(const char *name, int priority) : mcUiGroup(name, priority, 0)
{
	Error = ConnectionLost;
}

// 0x0043F760
void mcFeNetErrorMessage::Show()
{
	if (HUB->NetError == 1) {
		Items->MsgBox->SetText("IO_Duplicate_Logon", "IO_OK", 0, 0, 0, 0, 0, 0, 0);
		Error = DuplicateLogon;
	} else {
		Items->MsgBox->SetText("IO_Connection_Lost", "IO_OK", 0, 0, 0, 0, 0, 0, 0);
		Error = ConnectionLost;
	}
	Items->MsgBox->Show();
}

// 0x0043F7C0
bool mcFeNetErrorMessage::IsMoving()
{
	return Items->MsgBox->IsMoving();
}


// 0x0043F7D0
void mcFeNetErrorMessage::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (sender == Items->MsgBox && event == mcFeMsgBoxClosed)
		if (Error == DuplicateLogon)
			HUB->Back();
		else
			HUB->Back();
}

// 0x0043F800
mcFeNetErrorMessage::~mcFeNetErrorMessage()
{
	DeleteWidgets();
}

// 0x0043F850
void mcFeNetErrorMessage::CreateWidgets()
{
#line 22
	mcFeNetErrorMessageWidgets *items = Items = NEW mcFeNetErrorMessageWidgets;
	mcUiGroup::CreateWidgets();
#line 26
	items->MsgBox = NEW mcFeMsgBox("NetErrorMsgBox", -100);
	items->MsgBox->AddReceiver(this, mcFeMsgBoxClosed, &uiWidget::ReceiveEvent);
}

// 0x0043D680, the same code as in mcFeNetworkLoginScreen
void mcFeNetErrorMessage::DeleteWidgets()
{
	Items = 0;
	mcUiGroup::DeleteWidgets();
}
