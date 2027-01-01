// The file name is ours. The code is between timer.c and string.c in the exe.
#include "ui/master.h"
#include "ui/base.h"


// 0x00566320
void uiMaster::Start(int priority, bool addToMaster)
{
	if (addToMaster)
		AddToMaster(priority);
	SetTuned(true);
	SetFileFromMaster(true);
}

// 0x00566350
void uiMaster::Init()
{
	for (std::list<uiRef<uiWidget> >::iterator i = Owned.begin(); i != Owned.end(); ++i)
		(*i)->Init();
}

// 0x00566380
void uiMaster::Load()
{
	if (IsTuned())
		uiWidget::Load();
	for (std::list<uiRef<uiWidget> >::iterator i = Owned.begin(); i != Owned.end(); ++i)
		if ((*i)->IsTuned() || (*i)->IsClass("uiMaster"))
			(*i)->Load();
}

// 0x005663E0
void uiMaster::AfterLoad()
{
	for (std::list<uiRef<uiWidget> >::iterator i = Owned.begin(); i != Owned.end(); ++i)
		if (!(*i)->IsTuned())
			(*i)->AfterLoad();
}

// 0x00566420
void uiMaster::Kill()
{
	std::list<uiRef<uiWidget> >::iterator i;
	while ((i = Owned.begin()) != Owned.end())
		(*i)->Kill();
	uiWidget::Kill();
}

// 0x00566450
void uiMaster::Push()
{
	uiBase::Get()->PushMaster(this);
}

// 0x005664A0
void uiMaster::Pop()
{
	uiBase::Get()->PopMaster();
}

// 0x005664D0
void uiMaster::Refresh(int what)
{
	for (std::list<uiRef<uiWidget> >::iterator i = Owned.begin(); i != Owned.end(); ++i)
		(*i)->Refresh(what);
}

// 0x00566510
void uiMaster::FileIO(datParser &parser)
{
	for (std::list<uiRef<uiWidget> >::iterator i = Owned.begin(); i != Owned.end(); ++i)
		if ((*i)->IsFileFromMaster() && !(*i)->IsTuned())
			(*i)->FileIO(parser);
}

// 0x00566740
void uiMaster::Update()
{
	uiWidget::Update();
	if (IsActive()) {
		LastUpdate = uiBase::Get()->GetUpdateCount();
		for (std::list<Entry>::iterator i = Entries.begin(); i != Entries.end(); ++i)
			i->Widget->Update();
	}
}

// 0x005667B0
void uiMaster::Draw()
{
	if (IsActive() && MasterFlags.DrawsWidgets)
		for (std::list<Entry>::iterator i = Entries.begin(); i != Entries.end(); ++i)
			i->Widget->DrawIfUpdated();
}

// 0x005669B0
void uiMaster::Remove(const uiRef<uiWidget> &widget)
{
	std::list<Entry>::iterator i = Entries.begin();
	while (i != Entries.end() && i->Widget != widget)
		++i;
	if (i != Entries.end())
		Entries.erase(i);
}

// 0x00566A20
int uiMaster::RemoveOwned(const uiRef<uiWidget> &widget)
{
	int before = Owned.size();
	Owned.remove(widget);
	int count = before - Owned.size();
	count += uiBase::Get()->Remove(widget);
	return count;
}

// 0x00566BB0
uiMaster::uiMaster(const char *name, const uiRef<uiMaster> &master, bool addToMaster)
	: uiWidget(name, master, addToMaster, true), LastUpdate(0)
{
	MasterFlags.All = 1;                 // DrawsWidgets
	Start(5000, addToMaster);
}

// 0x00566CB0
uiMaster::~uiMaster()
{
}

// 0x00566D50
void uiMaster::Add(const uiRef<uiWidget> &widget, int priority)
{
	Remove(widget);
	std::list<Entry>::iterator i = Entries.begin();
	while (i != Entries.end() && i->Priority > priority)
		++i;
	i = Entries.insert(i, Entry());
	i->Priority = priority;
	i->Widget = widget;
}

// 0x00566DF0
int uiMaster::AddOwned(const uiRef<uiWidget> &widget)
{
	Owned.push_back(widget);
	return uiBase::Get()->Add(widget) + 1;
}
