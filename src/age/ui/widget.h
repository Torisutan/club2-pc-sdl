// uiWidget, its base class and its size are in mc2hook, mc2hook/age/ui/widget.h (MIT). GetClassName is in the exe through the
// strings it returns. Every other name here is ours.
#ifndef UI_WIDGET_H
#define UI_WIDGET_H

#include "core/new.h"
#include "data/fileio.h"
#include "data/refcount.h"
#include "ui/event.h"
#include <map>
#include <string.h>

class uiMaster;
class uiString;
class uiWidget;

// Holds a reference to a widget. Unlike datRef it lets go through Release, so that the widget can leave the lists of its master.
template <class T> class uiRef {
public:
	uiRef() { Widget = 0; }
	uiRef(T *widget) { Widget = widget; if (Widget) Widget->IncRef(); }
	uiRef(const uiRef &ref) { Widget = ref.Widget; if (Widget) Widget->IncRef(); }
	~uiRef() { if (Widget) Widget->Release(); }

	uiRef &operator=(T *widget)
	{
		if (widget != Widget) {
			if (Widget)
				Widget->Release();
			Widget = widget;
			if (Widget)
				Widget->IncRef();
		}
		return *this;
	}
	uiRef &operator=(const uiRef &ref) { return *this = ref.Widget; }
	template <class U> uiRef &operator=(const uiRef<U> &ref) { return *this = (U *)ref; }

	T *operator->() const { return Widget; }
	T &operator*() const { return *Widget; }
	operator T *() const { return Widget; }
	// A reference to any kind of widget goes where one to a widget is wanted, without a new one. The exe passes the address of the member.
	operator const uiRef<uiWidget> &() const { return *(const uiRef<uiWidget> *)this; }

private:
	T *Widget;
};

// A method that gets an event.
typedef void (uiWidget::*uiEventMethod)(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);

// Reads and writes the tuning file of a widget.
class uiWidgetFile : public parFileIO {
public:
	uiWidgetFile() { Widget = 0; }
	~uiWidgetFile() {}

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual const char *GetDirName();
	virtual const char *GetClassName();

	uiWidget *Widget;                    // +0x0C
};

// Anything on the screen, and also what works behind it: input, timers and variables. A widget has a master that updates and draws
// it, and it talks to the others through events. It is freed with its last reference.
class uiWidget : public datRefCount {
public:
	// A widget that wants to get an event from this one, and the method that takes it.
	struct Receiver {
		Receiver() { Method = 0; Id = 0; }

		uiEventMethod Method;
		int Id;
	};

	// An event that this widget takes for another one.
	struct Translation {
		unsigned int Event;
		datRef<uiEventData> Data;
	};

	uiWidget(const char *name, const uiRef<uiMaster> &master, bool addToMaster, bool giveId);
	~uiWidget();

	virtual void Release();
	virtual void Kill();
	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void ReceiveEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void Init();
	virtual void Load();
	virtual void AfterLoad();
	virtual const char *GetName();
	virtual int GetId() { return Id; }

	virtual void AddReceiver(const uiRef<uiWidget> &receiver, unsigned int event, uiEventMethod method);
	virtual void AddReceiver(const char *name, unsigned int event, uiEventMethod method);
	virtual void AddReceiver(int id, unsigned int event, uiEventMethod method);
	virtual void RemoveReceiver(const uiRef<uiWidget> &receiver, unsigned int event);
	virtual void RemoveReceiver(const char *name, unsigned int event);
	virtual void RemoveReceiver(int id, unsigned int event);
	virtual void RemoveReceiver(const uiRef<uiWidget> &receiver);
	virtual void RemoveReceiver(const char *name);
	virtual void RemoveReceiver(int id);
	virtual void SendEvent(unsigned int event, const datRef<uiEventData> &data, uiRef<uiWidget> sender = 0);

	virtual void SetActive(bool active);
	virtual void ActivateAfter(unsigned short updates);
	virtual void SetEvents(bool canSend, bool canReceive);
	virtual void AddTranslation(unsigned int event, unsigned int newEvent, const datRef<uiEventData> &data);
	virtual void RemoveTranslation(unsigned int event, unsigned int newEvent);
	virtual void SetTuned(bool tuned);
	virtual void Refresh(int what);
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "uiWidget"; }
	virtual bool IsClass(const char *name) { return !strcmp(GetClassName(), name); }

	void DrawIfUpdated();
	void SetFileFromMaster(bool on);
	bool IsActive() const { return Flags.Active; }
	bool CanSendEvents() const { return Flags.CanSend; }
	bool CanReceiveEvents() const { return Flags.CanReceive; }
	bool IsInUpdateList() const { return Flags.InUpdateList; }
	bool IsKilled() const { return Flags.Killed; }
	bool IsDying() const { return Flags.Dying; }
	bool IsInOwnerList() const { return Flags.InOwnerList; }
	bool IsFileFromMaster() const { return Flags.FileFromMaster; }
	bool IsTuned() const { return Flags.Tuned; }
	bool IsUpdated() const { return Flags.Updated; }

	void AddToMaster(int priority);
	void RemoveFromMaster();
	void AddToOwner();
	void RemoveFromOwner();

	// Calls a method of a widget, unless that takes no events.
	void Call(const uiRef<uiWidget> &receiver, uiEventMethod method, const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
	{
		if (receiver->CanReceiveEvents())
			(receiver->*method)(sender, event, data);
	}

protected:
	uiString *MakeName();
	const uiRef<uiMaster> &GetMaster();

	uiString *Name;                      // +0x08
	int Id;                              // +0x0C
	std::multimap<unsigned int, Receiver> Receivers;       // +0x10
	signed char ListRefs;                // +0x1C, references held by the lists of the masters
	signed char OwnerRefs;               // +0x1D, those of them that come from AddToOwner
	unsigned short ActivateDelay;        // +0x1E
	std::multimap<unsigned int, Translation> Translations; // +0x20
	int Unknown2C;                       // +0x2C
	uiWidgetFile File;                   // +0x30
	uiRef<uiMaster> Master;              // +0x40
	union {                              // +0x44
		struct {
			unsigned int Active : 1;
			unsigned int CanSend : 1;
			unsigned int CanReceive : 1;
			unsigned int InUpdateList : 1;
			unsigned int Killed : 1;
			unsigned int Dying : 1;
			unsigned int InOwnerList : 1;
			unsigned int FileFromMaster : 1;
			unsigned int Tuned : 1;
			unsigned int Updated : 1;
		};
		unsigned int All;
	} Flags;
};

// The item of a menu, for the events about one. The constructor does not clear it. Our names.
class uiItemEventData : public uiEventData {
public:
	virtual datRef<uiEventData> New() { return NEW uiItemEventData; }

	int Index;                           // +0x08
	int Value;                           // +0x0C
};

#endif
