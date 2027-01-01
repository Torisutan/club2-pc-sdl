// The name uiBase is in the exe. Every other name here is ours.
#ifndef UI_BASE_H
#define UI_BASE_H

#include "core/new.h"
#include "ui/master.h"
#include "ui/string.h"
#include <vector>

enum {
	uiLanguageSet = uiCommand | 6000,
	uiLanguageChanged = uiNotice | 6000
};

// The strings to load, for the event that changes the language.
class uiLanguageEventData : public uiEventData {
public:
	uiLanguageEventData(const char *name = "", int language = 0, int flagsMask = -1) : Language(language), FlagsMask(flagsMask)
	{
		strcpy(Name, name);
	}

	void Set(const char *name, int language, int flagsMask)
	{
		strcpy(Name, name);
		Language = language;
		FlagsMask = flagsMask;
	}

#line 67 "..\\ui/base.h"
	virtual datRef<uiEventData> New() { return NEW uiLanguageEventData; }

	char Name[32];                       // +0x08, of the string table
	int Language;                        // +0x28
	int FlagsMask;                       // +0x2C
};

// The root of the user interface: finds widgets by name or number, and holds the languages. There is one.
class uiBase : public uiWidget {
public:
	enum { Languages = 10 };

	uiBase(const char *name);
	~uiBase();

	virtual void Release();
	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void Init();
	virtual void Load();
	virtual const char *GetClassName() { return "uiBase"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiBase", name)) return true; return uiWidget::IsClass(name); }

	virtual void PushMaster(const uiRef<uiMaster> &master);	// new widgets without a master get the one on top
	virtual void PopMaster();
	virtual const uiRef<uiMaster> &GetCurrentMaster();
	virtual void SetLanguage(const char *name, int language, int flagsMask, bool loaded);
	virtual void SetLanguage(const datRef<uiEventData> &data, bool loaded);

	static int NewNumber();                // a different one on each call
	const char *GetLanguageDirectory();
	const char *GetLanguage(int &language, int &flagsMask);
	__int64 GetUpdateCount();
	static float GetTime();
	void SetDirectory(const char *directory);

	int Add(const uiRef<uiWidget> &widget);
	int Remove(const uiRef<uiWidget> &widget);
	int NameToId(const char *name, bool *known);
	const uiRef<uiWidget> &Find(const char *name, const char *className);	// the class is not checked
	const uiRef<uiWidget> &Find(unsigned int id, const char *className);	// 0x0055C810
	bool Find(const char *name, uiRef<uiWidget> &widget, const char *className);
	bool Find(unsigned int id, uiRef<uiWidget> &widget, const char *className);

	static uiRef<uiBase> Get() { return Instance; }

private:
	std::vector<uiRef<uiMaster> > Masters;                 // +0x48
	std::map<uiStringPointer, uiRef<uiWidget> > WidgetsByName;	// +0x58
	std::map<unsigned int, uiRef<uiWidget> > WidgetsById;      // +0x64
	std::map<uiStringPointer, int> Ids;  // +0x70
	uiRef<uiMaster> GlobalMaster;        // +0x7C
	char StringTable[32];                // +0x80
	int Language;                        // +0xA0
	int FlagsMask;                       // +0xA4
	datRef<uiLanguageEventData> LanguageData;              // +0xA8
	uiString Directories[Languages];     // +0xAC, of the pictures of each language
	__int64 UpdateCount;                 // +0x150
	int NextId;                          // +0x158
	bool Initialized;                    // +0x15C
	bool Loaded;                         // +0x15D
	bool OwnsStringTable;                // +0x15E
	bool Dying;                          // +0x15F

	static uiBase *Instance;
	static int NextNumber;               // for NewNumber
};

#endif
