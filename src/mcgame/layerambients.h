#ifndef MCGAME_LAYERAMBIENTS_H
#define MCGAME_LAYERAMBIENTS_H

#include "mcgame/layer.h"

class datResourceHeader;
class datResourceNames;
class gfxTexture;
class sndBank;

// The class name is ours.
class mcLayerAmbients : public mcLayer {
public:
	mcLayerAmbients();
	virtual ~mcLayerAmbients();

	virtual void Load();
	virtual void Unload();
	virtual const char *GetName();

private:
	gfxTexture *Texture;                                 // +0x14
	sndBank *Bank;                                       // +0x18
	datResourceHeader *Resources;                        // +0x1C
	datResourceNames *ResourceNames;                     // +0x20
};

#endif
