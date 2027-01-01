#ifndef MCGAME_LAYERCONDITIONS_H
#define MCGAME_LAYERCONDITIONS_H

#include "mcgame/layer.h"

class datResourceHeader;
class datResourceNames;

// The class name is ours.
class mcLayerConditions : public mcLayer {
public:
	mcLayerConditions();
	virtual ~mcLayerConditions();

	virtual void Load();
	virtual void Unload();
	virtual const char *GetName();

private:
	datResourceHeader *Resources;                        // +0x14
	datResourceNames *ResourceNames;                     // +0x18
};

#endif
