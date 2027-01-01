#ifndef MCGAME_LAYERFRONTEND_H
#define MCGAME_LAYERFRONTEND_H

#include "mcgame/layer.h"

class datResourceHeader;
class mcFEHub;

// The class name is ours.
class mcLayerFrontEnd : public mcLayer {
public:
	mcLayerFrontEnd();
	virtual ~mcLayerFrontEnd();

	virtual void Load();
	virtual void Unload();
	virtual const char *GetName();

	mcFEHub *GetHub() const { return Hub; }
	void FUN_005c3560();                                 // empty

private:
	mcFEHub *Hub;                                        // +0x14
	datResourceHeader *Resources;                        // +0x18
};

#endif
