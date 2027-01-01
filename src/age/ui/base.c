// The file name is in the exe, next to the allocations.
// All names are ours, except uiBase.
#include "ui/base.h"
#include "ui/bitmap.h"
#include "ui/image.h"
#include "ui/input.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "text/stringtable.h"


// #line gives an allocation its original line number, which the exe holds.

int uiBase::NextNumber = 1;                              // 0x00673DF8
uiBase *uiBase::Instance;                                // 0x006C5108

// 0x0055B860
void uiBase::SetDirectory(const char *directory)
{
	char path[100];
	int length = strlen(directory);
	const char *slash = length && directory[length - 1] != '\\' && directory[length - 1] != '/' ? "/" : "";
	for (int i = 0; i < Languages; i++) {
		formatf(path, sizeof(path), "%s%s%s", directory, slash, LanguageCodes[i]);
		Directories[i].Set(path);
	}
}

// 0x0055B8E0
const char *uiBase::GetLanguageDirectory()
{
	return Directories[Language].Get();
}

// 0x0055B8F0
const char *uiBase::GetLanguage(int &language, int &flagsMask)
{
	language = Language;
	flagsMask = FlagsMask;
	return StringTable;
}

// 0x0055B920
int uiBase::NewNumber()
{
	return NextNumber++;
}

// 0x0055B930
__int64 uiBase::GetUpdateCount()
{
	return UpdateCount;
}

// 0x0055B940
float uiBase::GetTime()
{
	return datTimeManager::GetElapsedTime();
}

// 0x0055BAD0
void uiBase::Init()
{
	Initialized = true;
	GlobalMaster->Init();
}

// 0x0055BAE0
void uiBase::Load()
{
	Loaded = true;
	GlobalMaster->Load();
}

// 0x0055BAF0
void uiBase::Update()
{
	if (!Initialized)
		Init();
	UpdateCount++;
	uiWidget::Update();
	GlobalMaster->Update();
}

// 0x0055BB30
void uiBase::Draw()
{
	if (IsActive())
		GlobalMaster->DrawIfUpdated();
}

// 0x0055BB40
void uiBase::SetLanguage(const char *name, int language, int flagsMask, bool loaded)
{
	LanguageData->Set(name, language, flagsMask);
	SetLanguage(datRef<uiEventData>(LanguageData), loaded);
}

// 0x0055BBB0
void uiBase::SetLanguage(const datRef<uiEventData> &data, bool loaded)
{
	if (Language != static_cast<uiLanguageEventData &>(*data).Language || FlagsMask != static_cast<uiLanguageEventData &>(*data).FlagsMask
			|| strcmp(StringTable, static_cast<uiLanguageEventData &>(*data).Name)) {
		Language = static_cast<uiLanguageEventData &>(*data).Language;
		FlagsMask = static_cast<uiLanguageEventData &>(*data).FlagsMask;
		strcpy(StringTable, static_cast<uiLanguageEventData &>(*data).Name);
		if (!loaded) {
			STRINGTABLE.Kill();
			STRINGTABLE.Load(StringTable, Language, FlagsMask, false);
		}
		GlobalMaster->Refresh(1);
		SendEvent(uiLanguageChanged, data);
		if (Loaded == true && Initialized)
			Load();
	}
}

// 0x0055C040
void uiBase::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (IsActive()) {
		uiEventData *object = data;
		switch (event) {
		case uiLanguageSet:
			if (object)
				SetLanguage(object, false);
			break;
		default:
			uiWidget::HandleEvent(sender, event, data);
			break;
		}
	} else
		uiWidget::HandleEvent(sender, event, data);
}

// 0x0055C6A0
const uiRef<uiMaster> &uiBase::GetCurrentMaster()
{
	return Masters.back();
}

// 0x0055C6B0
bool uiBase::Find(const char *name, uiRef<uiWidget> &widget, const char *className)
{
	std::map<uiStringPointer, uiRef<uiWidget> >::iterator i;
	i = WidgetsByName.find(name);
	if (i != WidgetsByName.end()) {
		if (!className || i->second->IsClass(className)) {
			widget = i->second;
			return true;
		}
	} else
		widget = 0;
	return false;
}

// 0x0055C750
const uiRef<uiWidget> &uiBase::Find(const char *name, const char *className)
{
	return WidgetsByName.find(name)->second;
}

// 0x0055C790
bool uiBase::Find(unsigned int id, uiRef<uiWidget> &widget, const char *className)
{
	std::map<unsigned int, uiRef<uiWidget> >::iterator i;
	i = WidgetsById.find(id);
	if (i != WidgetsById.end()) {
		if (!className || i->second->IsClass(className)) {
			widget = i->second;
			return true;
		}
	} else
		widget = 0;
	return false;
}

// 0x0055C810
const uiRef<uiWidget> &uiBase::Find(unsigned int id, const char *className)
{
	return WidgetsById.find(id)->second;
}

// 0x0055E110
void uiBase::Release()
{
	if (!Dying && RefCount == 1) {
		Dying = true;
		Masters.pop_back();
		if (GlobalMaster) {
			GlobalMaster->Kill();
			GlobalMaster = 0;
		}
		if (OwnsStringTable)
			STRINGTABLE.Kill();
		Instance = 0;
	}
	uiWidget::Release();
}

// 0x0055E180
void uiBase::PopMaster()
{
	Masters.pop_back();
}

// 0x0055E190
int uiBase::Add(const uiRef<uiWidget> &widget)
{
	WidgetsByName.insert(std::pair<const uiStringPointer, uiRef<uiWidget> >(widget->GetName(), widget));
	WidgetsById.insert(std::pair<const unsigned int, uiRef<uiWidget> >(widget->GetId(), widget));
	return 2;
}

// 0x0055E240
int uiBase::NameToId(const char *name, bool *known)
{
	std::map<uiStringPointer, int>::iterator i;
	i = Ids.find(name);
	if (i != Ids.end()) {
		if (known)
			*known = true;
	} else {
		if (known)
			*known = false;
		i = Ids.insert(std::pair<const uiStringPointer, int>(name, NextId++)).first;
	}
	return i->second;
}

// 0x0055E360
int uiBase::Remove(const uiRef<uiWidget> &widget)
{
	int count = WidgetsByName.erase(widget->GetName());
	count += WidgetsById.erase(widget->GetId());
	return count;
}

// 0x0055E470
uiBase::~uiBase()
{
	uiBitmap::KillClass();
	uiImage::KillClass();
}

// 0x0055E5E0
uiBase::uiBase(const char *name)
	: uiWidget(name ? name : "~Base", 0, false, false), Language(0), FlagsMask(0), UpdateCount(0), NextId(1), Initialized(false),
	  Loaded(false), OwnsStringTable(false), Dying(false)
{
	Instance = this;
	Id = NextId++;
	char masterName[100];
	formatf(masterName, sizeof(masterName), "%s%s-GlobalMaster", Name->Get()[0] == '~' ? "" : "~", Name->Get());
	RefCount++;
#line 43
	GlobalMaster = NEW uiMaster(masterName, 0, false);
	RefCount--;
	StringTable[0] = '\0';
	NextNumber = 1;
#line 49
	LanguageData = NEW uiLanguageEventData;
	if (!STRINGTABLE.IsInitialized()) {
		STRINGTABLE.Init();
		OwnsStringTable = true;
	}
	txtStringTable::MissingMode = txtStringTable::MISSING_MARK;
	SetDirectory("tune/ui");
	Masters.push_back(GlobalMaster);
	uiInput::InitClass();
	uiImage::InitClass();
	uiBitmap::InitClass();
}

// 0x0055E8E0
void uiBase::PushMaster(const uiRef<uiMaster> &master)
{
	Masters.push_back(master);
}
