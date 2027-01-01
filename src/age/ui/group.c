// The file name is in the exe, next to the allocations. The names of the methods are ours.
#include "ui/group.h"
#include "ui/base.h"
#include "core/new.h"
#include "core/output.h"


// #line gives an allocation its original line number, which the exe holds.

// 0x00562440
void uiGroup::SetActive(bool active)
{
	bool wasActive = IsActive();
	uiWidget::SetActive(active);
	if (wasActive != active && active == true && ResetPending == true) {
		Reset();
		ResetPending = false;
	}
}

// 0x00562480
void uiGroupBase::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	switch (event) {
	case uiGroupReset:
		if (IsActive())
			Reset();
		break;
	case uiGroupResetAndActivate:
		ActivateAfter(1);
		ResetPending = true;
		break;
	default:
		uiWidget::HandleEvent(sender, event, data);
		break;
	}
}

// 0x005624D0
void uiGroupBase::ResetAndActivateAfter(unsigned short updates)
{
	ActivateAfter(updates);
	ResetPending = true;
}

// 0x005624F0
void uiGroupBase::Delete()
{
	if (Created) {
		Created = false;
		DeleteWidgets();
	}
}

// 0x00562510
uiGroupBase::~uiGroupBase()
{
}

// 0x005625C0
void uiGroupBase::Kill()
{
	Delete();
	Widgets->Kill();
	uiWidget::Kill();
}

// 0x005625E0
void uiGroupBase::Load()
{
	uiWidget::Load();
	Widgets->Load();
}

// 0x00562600
void uiGroupBase::AfterLoad()
{
	Widgets->AfterLoad();
}

// 0x00562610
void uiGroupBase::Update()
{
	uiWidget::Update();
	if (IsActive())
		Widgets->Update();
}

// 0x00562630
void uiGroupBase::Draw()
{
	if (IsActive())
		Widgets->DrawIfUpdated();
}

// 0x00562640
void uiGroupBase::Refresh(int what)
{
	Widgets->Refresh(what);
}

// 0x00562650
void uiGroupBase::FileIO(datParser &parser)
{
	Widgets->FileIO(parser);
}

// 0x00562680
uiRef<uiMaster> uiGroupBase::CreateMaster(const char *name, const uiRef<uiMaster> &master, bool addToMaster)
{
#line 280
	return NEW uiMaster(name, master, addToMaster);
}

// 0x005626D0
void uiGroupBase::Create()
{
	uiBase::Get()->PushMaster(Widgets);
	CreateWidgets();
	Created = true;
	uiBase::Get()->PopMaster();
}

// 0x00562730
uiGroupBase::uiGroupBase(const char *name, int priority, const uiRef<uiMaster> &master)
	: uiWidget(name, master, true, true), ResetPending(false), Created(false)
{
	char *masterName = 0;
	if (name) {
		int size = strlen(name) + sizeof("-Master");
#line 109
		masterName = NEW char[size];
		formatf(masterName, size, "%s%s", name, "-Master");
	}
	Widgets = uiGroupBase::CreateMaster(masterName, 0, false);
	Widgets->SetTuned(false);
	AddToMaster(priority);
	SetTuned(true);
	SetFileFromMaster(true);
	delete[] masterName;
}

// 0x00562830
void uiGroupBase::Init()
{
	Create();
	Widgets->Init();
	Reset();
}

// 0x005C3560
void uiGroupBase::Reset()
{
}

// 0x00562850
uiGroup::uiGroup(const char *name, int priority, const uiRef<uiMaster> &master)
	: uiGroupBase(name, priority, master)
{
}
