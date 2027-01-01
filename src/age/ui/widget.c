// The file name is in the exe, next to the allocations. The names of the methods are ours.
#include "ui/widget.h"
#include "ui/base.h"
#include "ui/master.h"
#include "ui/string.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"


// #line gives an allocation its original line number, which the exe holds.

// 0x0055F0E0
void uiWidget::Update()
{
	if (IsActive())
		Flags.Updated = true;
	if (ActivateDelay > 0) {
		ActivateDelay--;
		if (ActivateDelay == 0)
			SetActive(true);
	}
}

// 0x0055F110
void uiWidget::DrawIfUpdated()
{
	if (IsActive() && IsUpdated())
		Draw();
}

// 0x0055F130
void uiWidget::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	switch (event) {
	case uiActivate:
		SetActive(true);
		break;
	case uiActivateNextUpdate:
		ActivateAfter(1);
		break;
	case uiDeactivate:
		SetActive(false);
		break;
	}
}

// 0x0055F170
void uiWidget::ActivateAfter(unsigned short updates)
{
	ActivateDelay = updates;
}

// 0x0055F180
void uiWidget::SetEvents(bool canSend, bool canReceive)
{
	if (canSend)
		Flags.CanSend = true;
	else
		Flags.CanSend = false;
	if (canReceive)
		Flags.CanReceive = true;
	else
		Flags.CanReceive = false;
}

// 0x0055F1C0
void uiWidget::Load()
{
	if (IsTuned())
		File.Load();
}

// 0x0055F1E0
void uiWidget::SetTuned(bool tuned)
{
	if (tuned)
		Flags.Tuned = true;
	else
		Flags.Tuned = false;
	if (tuned)
		File.SetName(Name->Get());
}

// 0x0055F210
const char *uiWidgetFile::GetClassName()
{
	return "ui";
}

// 0x0055F220
void uiWidgetFile::FileIO(datParser &parser)
{
	parFileIO::FileIO(parser);
	Widget->FileIO(parser);
}

// 0x0055F240
void uiWidgetFile::AfterLoad()
{
	Widget->AfterLoad();
}

// 0x0055F250
void uiWidget::SetFileFromMaster(bool on)
{
	if (on)
		Flags.FileFromMaster = true;
	else
		Flags.FileFromMaster = false;
}

// 0x0055F420
void uiWidget::AddReceiver(const uiRef<uiWidget> &receiver, unsigned int event, uiEventMethod method)
{
	AddReceiver(receiver->GetId(), event, method);
}

// 0x0055F450
void uiWidget::RemoveReceiver(const uiRef<uiWidget> &receiver, unsigned int event)
{
	RemoveReceiver(receiver->GetId(), event);
}

// 0x0055F480
void uiWidget::RemoveReceiver(const uiRef<uiWidget> &receiver)
{
	RemoveReceiver(receiver->GetId());
}

// 0x0055F4A0
void uiWidget::SetActive(bool active)
{
	if (IsActive() != active) {
		if (active == true) {
			Flags.Updated = false;
			Flags.Active = true;
			SendEvent(uiActivated, 0);
			return;
		}
		SendEvent(uiDeactivated, 0);
		Flags.Active = false;
	}
	if (!active)
		ActivateDelay = 0;
}

// 0x0055F540
uiString *uiWidget::MakeName()
{
	const char *masterName = "";
	char number[12];
	formatf(number, sizeof(number), "%x", uiBase::NewNumber());
	if (Master)
		masterName = Master->GetName();
	int size = strlen(masterName) + strlen(number) + 3;
#line 999
	char *name = NEW char[size];
	formatf(name, size, "~%s.%s", masterName, number);
#line 1003
	return NEW uiString(name, true);
}

// 0x0055F690
void uiWidget::AddReceiver(const char *name, unsigned int event, uiEventMethod method)
{
	AddReceiver(uiBase::Get()->NameToId(name, 0), event, method);
}

// 0x0055F6E0
void uiWidget::RemoveReceiver(const char *name, unsigned int event)
{
	RemoveReceiver(uiBase::Get()->NameToId(name, 0), event);
}

// 0x0055F730
void uiWidget::RemoveReceiver(const char *name)
{
	RemoveReceiver(uiBase::Get()->NameToId(name, 0));
}

// 0x0055F770
const uiRef<uiMaster> &uiWidget::GetMaster()
{
	if (!Master)
		Master = uiBase::Get()->GetCurrentMaster();
	return Master;
}

// 0x0055F7D0
void uiWidget::AddToMaster(int priority)
{
	if (IsInUpdateList())
		ListRefs--;
	GetMaster()->Add(this, priority);
	Flags.InUpdateList = true;
	ListRefs++;
}

// 0x0055F830
void uiWidget::RemoveFromMaster()
{
	if (IsInUpdateList()) {
		Flags.InUpdateList = false;
		ListRefs--;
		GetMaster()->Remove(this);
	}
}

// 0x0055F880
void uiWidget::AddToOwner()
{
	OwnerRefs = GetMaster()->AddOwned(this);
	ListRefs += OwnerRefs;
	Flags.InOwnerList = true;
}

// 0x0055F8D0
void uiWidget::RemoveFromOwner()
{
	if (IsInOwnerList()) {
		ListRefs -= OwnerRefs;
		Flags.InOwnerList = false;
		GetMaster()->RemoveOwned(this);
		OwnerRefs = 0;
	}
}

// 0x0055F930
const char *uiWidgetFile::GetDirName()
{
	return uiBase::Get()->GetLanguageDirectory();
}

// 0x0055FB20
void uiWidget::Release()
{
	if (!IsDying() && RefCount == ListRefs + 1) {
		Flags.Dying = true;
		RemoveFromMaster();
		RemoveFromOwner();
		Flags.Killed = true;
	}
	if (--RefCount == 0)
		delete this;
}

// 0x0055FC70
void uiWidget::Kill()
{
	uiRef<uiWidget> self = this;
	Receivers.clear();
	RemoveFromMaster();
	RemoveFromOwner();
	Master = 0;
	Flags.Active = false;
	Flags.Killed = true;
}

// 0x0055FCE0
void uiWidget::SendEvent(unsigned int event, const datRef<uiEventData> &data, uiRef<uiWidget> sender)
{
	if (IsActive() && CanSendEvents() && !IsKilled()) {
		uiRef<uiWidget> receiver;
		uiRef<uiBase> base = uiBase::Get();
		if (!sender)
			sender = this;

		std::multimap<unsigned int, Receiver>::iterator i;
		for (i = Receivers.find(event); i != Receivers.end() && i->first == event; ++i)
			if (base->Find(i->second.Id, receiver, 0))
				Call(receiver, i->second.Method, sender, event, data);
		for (i = Receivers.find(uiAnyEvent); i != Receivers.end() && i->first == uiAnyEvent; ++i)
			if (base->Find(i->second.Id, receiver, 0))
				Call(receiver, i->second.Method, sender, event, data);
	}
}

// 0x0055FE60
void uiWidget::ReceiveEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	bool translated = false;
	if (IsKilled())
		return;
	std::multimap<unsigned int, Translation>::iterator i;
	i = Translations.find(event);
	while (i != Translations.end() && i->first == event) {
		HandleEvent(sender, i->second.Event, i->second.Data);
		++i;
		translated = true;
	}
	if (!translated)
		HandleEvent(sender, event, data);
}

// 0x00560A30
void uiWidget::RemoveReceiver(int id, unsigned int event)
{
	std::multimap<unsigned int, Receiver>::iterator i;
	i = Receivers.find(event);
	while (i != Receivers.end() && i->first == event) {
		Receiver &receiver = i->second;
		++i;
		if (receiver.Id == id) {
			std::multimap<unsigned int, Receiver>::iterator last = i;
			Receivers.erase(--last);
		}
	}
}

// 0x00560AF0
void uiWidget::RemoveReceiver(int id)
{
	std::multimap<unsigned int, Receiver>::iterator i = Receivers.begin();
	while (i != Receivers.end()) {
		Receiver &receiver = i->second;
		++i;
		if (receiver.Id == id) {
			std::multimap<unsigned int, Receiver>::iterator last = i;
			Receivers.erase(--last);
		}
	}
}

// 0x00560B90
void uiWidget::RemoveTranslation(unsigned int event, unsigned int newEvent)
{
	std::multimap<unsigned int, Translation>::iterator i;
	i = Translations.find(event);
	while (i != Translations.end() && i->first == event) {
		if (i->second.Event == newEvent) {
			Translations.erase(i);
			return;
		}
		++i;
	}
}

// 0x00560D20
uiWidget::~uiWidget()
{
	delete Name;
}

// 0x00560DC0
uiWidget::uiWidget(const char *name, const uiRef<uiMaster> &master, bool addToMaster, bool giveId)
	: Name(0), Id(0), ListRefs(0), OwnerRefs(0), ActivateDelay(0), Unknown2C(0)
{
	Flags.All = 7;                       // Active, CanSend, CanReceive
	Master = master;
	if (!master && addToMaster == true)
		GetMaster();
	RefCount++;
	if (!name)
		Name = MakeName();
	else
#line 63
		Name = NEW uiString((char *)name, false);
	if (giveId)
		Id = uiBase::Get()->NameToId(Name->Get(), 0);
	File.Widget = this;
	if (addToMaster == true)
		AddToOwner();
	RefCount--;
}

// 0x00560F50
void uiWidget::AddReceiver(int id, unsigned int event, uiEventMethod method)
{
	if (event == uiShownOrHidden || event == uiShownOrHiddenNotice || event == uiShownOrHiddenCommand) {
		if (event == uiShownOrHidden || event == uiShownOrHiddenNotice) {
			AddReceiver(id, uiActivated, method);
			AddReceiver(id, uiDeactivated, method);
		}
		if (event == uiShownOrHidden || event == uiShownOrHiddenCommand) {
			AddReceiver(id, uiActivate, method);
			AddReceiver(id, uiDeactivate, method);
		}
	} else {
		std::multimap<unsigned int, Receiver>::iterator i;
		i = Receivers.insert(std::pair<unsigned int, Receiver>(event, Receiver()));
		i->second.Id = id;
		i->second.Method = method;
	}
}

// 0x00561010
void uiWidget::AddTranslation(unsigned int event, unsigned int newEvent, const datRef<uiEventData> &data)
{
	Translation translation;
	translation.Event = newEvent;
	translation.Data = data;
	Translations.insert(std::pair<unsigned int, Translation>(event, translation));
}

// 0x005C3560
void uiWidget::Draw()
{
}

// 0x005C3560
void uiWidget::Init()
{
}

// 0x005C3560
void uiWidget::AfterLoad()
{
}

// 0x004069C0
void uiWidget::Refresh(int what)
{
}

// 0x004069C0
void uiWidget::FileIO(datParser &parser)
{
}

// 0x00421E50
const char *uiWidget::GetName()
{
	return Name->Get();
}
