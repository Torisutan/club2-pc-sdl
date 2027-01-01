// The name uiMaster is in the exe. Every other name here is ours.
#ifndef UI_MASTER_H
#define UI_MASTER_H

#include "ui/widget.h"
#include <list>

// Updates and draws a group of widgets.
class uiMaster : public uiWidget {
public:
	uiMaster(const char *name, const uiRef<uiMaster> &master, bool addToMaster);
	~uiMaster();

	virtual void Kill();
	virtual void Update();
	virtual void Draw();
	virtual void Init();
	virtual void Load();
	virtual void AfterLoad();
	virtual void Refresh(int what);
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "uiMaster"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiMaster", name)) return true; return uiWidget::IsClass(name); }
	virtual void Push();
	virtual void Pop();

	void Add(const uiRef<uiWidget> &widget, int priority);
	void Remove(const uiRef<uiWidget> &widget);
	int AddOwned(const uiRef<uiWidget> &widget);
	int RemoveOwned(const uiRef<uiWidget> &widget);

private:
	// A widget to update and draw. Those with a high priority come first.
	struct Entry {
		int Priority;
		uiRef<uiWidget> Widget;
	};

	void Start(int priority, bool addToMaster);

	std::list<Entry> Entries;            // +0x48
	std::list<uiRef<uiWidget> > Owned;   // +0x54
	__int64 LastUpdate;                  // +0x60
	union {                              // +0x68
		struct {
			unsigned int DrawsWidgets : 1;
		};
		unsigned int All;
	} MasterFlags;
};

#endif
