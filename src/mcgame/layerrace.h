#ifndef MCGAME_LAYERRACE_H
#define MCGAME_LAYERRACE_H

#include "mcgame/layer.h"

class datResourceHeader;
class txtFontTex;

// The class name is ours.
class mcLayerRace : public mcLayer {
public:
	mcLayerRace();
	virtual ~mcLayerRace();

	virtual void Load();
	virtual void Unload();
	virtual const char *GetName();

private:
	datResourceHeader *Resources;                        // +0x14
	txtFontTex **Fonts;                                  // +0x18
};

#endif
