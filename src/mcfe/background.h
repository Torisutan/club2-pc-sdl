// The class is only known by its vtable at 0x00638600, which is that of mcUiBackground with an Update of its own. All names are ours.
#ifndef MCFE_BACKGROUND_H
#define MCFE_BACKGROUND_H

#include "mcui/background.h"

// The background in the colors of the front end.
class mcFeBackground : public mcUiBackground {
public:
	mcFeBackground(const char *name, int priority);

	virtual void Update();
};

#endif
