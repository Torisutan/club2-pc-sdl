// The class name is in the exe. The file name is ours.
#ifndef MCFE_SMOKE_H
#define MCFE_SMOKE_H

#include "mcui/smoke.h"

// The smoke in the colors of the front end.
class mcFeSmoke : public mcUiSmoke {
public:
	mcFeSmoke(const char *name, int priority);
	~mcFeSmoke();

	virtual void Update();
	virtual const char *GetClassName() { return "mcFeSmoke"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeSmoke", name)) return true; return mcUiSmoke::IsClass(name); }
};

#endif
