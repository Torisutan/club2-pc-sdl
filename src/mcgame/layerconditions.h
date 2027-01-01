#ifndef MCGAME_LAYERCONDITIONS_H
#define MCGAME_LAYERCONDITIONS_H

#include "mcgame/layer.h"


// The class name is ours.
class mcLayerConditions : public mcLayer {
public:
	mcLayerConditions();
	virtual ~mcLayerConditions();

	virtual void Load();
	virtual void Unload();
	virtual const char *GetName();

private:
};

#endif
