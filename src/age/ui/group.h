// The file name, uiGroupBase and uiGroup are in the exe. Every other name here is ours.
#ifndef UI_GROUP_H
#define UI_GROUP_H

#include "ui/master.h"

enum : unsigned int {
	uiGroupReset = uiCommand | 8010,
	uiGroupResetAndActivate = uiCommand | 8020
};

// A page of the user interface, with a master for its widgets. A derived class makes the widgets.
class uiGroupBase : public uiWidget {
public:
	uiGroupBase(const char *name, int priority, const uiRef<uiMaster> &master);
	~uiGroupBase();

	virtual void Kill();
	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void Init();
	virtual void Load();
	virtual void AfterLoad();
	virtual void Refresh(int what);
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "uiGroupBase"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiGroupBase", name)) return true; return uiWidget::IsClass(name); }

	virtual void ResetAndActivateAfter(unsigned short updates);

protected:
	virtual void CreateWidgets() = 0;
	virtual void DeleteWidgets() = 0;
	virtual void Reset();
	virtual uiRef<uiMaster> CreateMaster(const char *name, const uiRef<uiMaster> &master, bool addToMaster);

	void Create();
	void Delete();

	uiRef<uiMaster> Widgets;             // +0x48
	bool ResetPending;                   // +0x4C
	bool Created;                        // +0x4D
};

class uiGroup : public uiGroupBase {
public:
	uiGroup(const char *name, int priority, const uiRef<uiMaster> &master);

	virtual void SetActive(bool active);
	virtual const char *GetClassName() { return "uiGroup"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiGroup", name)) return true; return uiGroupBase::IsClass(name); }
};

#endif
