#ifndef MCGAME_LAYERCPVS_H
#define MCGAME_LAYERCPVS_H

#include "mcgame/layer.h"

// The class name is ours.
class mcLayerCpvs : public mcLayer {
public:
	mcLayerCpvs();
	virtual ~mcLayerCpvs();

	virtual void Load();
	virtual void Unload();
	virtual void Reload() {}
	virtual const char *GetName();

private:
	int Unknown14;                                       // +0x14
	int Unknown18;                                       // +0x18
};

#endif
