// The file name (neterrormessage.c) and mcFeNetErrorMessage are in the exe. The other names are ours.
#ifndef MCFE_NETERRORMESSAGE_H
#define MCFE_NETERRORMESSAGE_H

#include "mcui/group.h"

class mcFeNetErrorMessageWidgets;

// Says why the network connection is gone.
class mcFeNetErrorMessage : public mcUiGroup {
public:
	mcFeNetErrorMessage(const char *name, int priority);
	~mcFeNetErrorMessage();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual const char *GetClassName() { return "mcFeNetErrorMessage"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeNetErrorMessage", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual bool IsMoving();

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum { ConnectionLost, DuplicateLogon };

	int Error;                           // +0x60
	datRef<mcFeNetErrorMessageWidgets> Items;              // +0x64
};

#endif
