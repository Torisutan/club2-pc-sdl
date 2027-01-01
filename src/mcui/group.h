// The file name (group.c) and mcUiGroup are in the exe; mcUiGroup is also in mc2hook, mc2hook/mcgame/ui/group.h (MIT). The other names
// are ours. The game's own layer over ui has file names that mcfe has too, so it was in a folder of its own. The name of the folder is ours.
#ifndef MCUI_GROUP_H
#define MCUI_GROUP_H

#include "data/timemgr.h"
#include "ui/group.h"
#include "ui/input.h"
#include "vector/mathutil.h"

class sndControl;
class uiVariable;

// A page with an input of its own, that plays sounds for the accept and the cancel key.
class mcUiGroup : public uiGroup {
public:
	mcUiGroup(const char *name, int priority, const uiRef<uiMaster> &master);
	~mcUiGroup();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual const char *GetClassName() { return "mcUiGroup"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiGroup", name)) return true; return uiGroup::IsClass(name); }

	virtual void SetInputActive(bool active);
	virtual void Show() {}
	virtual void Hide() {}
	virtual bool IsMoving() { return false; }            // still on its way in or out
	virtual bool AcceptsInput() { return true; }
	virtual bool Unknown44() { return AcceptsInput(); }
	virtual bool HasAcceptSound() { return true; }
	virtual bool HasCancelSound() { return true; }

	uiRef<uiVariable> FindVariable(const char *name);    // 0x004633F0

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

	uiRef<uiInput> Input;                // +0x50
	sndControl *AcceptSound;             // +0x54
	sndControl *CancelSound;             // +0x58
	bool ShowsProfile;                   // +0x5C, the name of the career is at the edge of the screen
};

#endif
