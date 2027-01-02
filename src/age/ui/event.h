// The names here are ours: the exe has none of them. The numbers of the events are the game's.
#ifndef UI_EVENT_H
#define UI_EVENT_H

#include "data/refcount.h"

// What the upper bits of an event say about it.
enum : unsigned int {
	uiInputEvent = 0x40000000,           // sent by a widget
	uiCommand = 0xA0000000,              // asks a widget to do something
	uiNotice = 0xC0000000                // tells that a widget has done something
};

enum : unsigned int {
	uiAnyEvent = 0x80000001,             // a receiver of this one gets every event
	uiShownOrHidden = 0x8000000A,        // stands for the notices and the commands of these
	uiShownOrHiddenNotice = 0x8000000B,
	uiShownOrHiddenCommand = 0x8000000C,

	uiActivate = uiCommand | 100,
	uiActivateNextUpdate = uiCommand | 101,
	uiDeactivate = uiCommand | 105,
	uiActivated = uiNotice | 100,
	uiDeactivated = uiNotice | 105
};

// What comes with an event. The receivers share one object.
class uiEventData : public datRefCount {
public:
	virtual datRef<uiEventData> New() = 0;
};

#endif
