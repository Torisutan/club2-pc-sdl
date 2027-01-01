#ifndef MCGAME_LAYERRACE_H
#define MCGAME_LAYERRACE_H

#include "mcgame/layer.h"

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
	txtFontTex **Fonts;                                  // +0x18
};

#endif
