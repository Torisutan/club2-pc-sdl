#ifndef MCGAME_LAYERCITY_H
#define MCGAME_LAYERCITY_H

#include "mcgame/layer.h"

class datResourceHeader;
class datResourceNames;
class mcLevelSimple;
class mcSimulator;
class phInst;
class zipFile;

// LoadOctreeLimits, InitPhys and Reload are in messages of the exe; the names of the members are ours.
class mcLayerCity : public mcLayer {
public:
	mcLayerCity();
	virtual ~mcLayerCity();

	virtual void Load();
	virtual void Unload();
	virtual void Reload();
	virtual const char *GetName();

private:
	void LoadOctreeLimits(int &maxVerts, int &maxPolys, int &maxEdges);
	void InitPhys();

	datResourceHeader *Resources;                        // +0x14
	datResourceHeader *TextureResources;                 // +0x18
	datResourceNames *TextureNames;                      // +0x1C
	mcLevelSimple *PhysLevel;                            // +0x20
	mcSimulator *Simulator;                              // +0x24
	phInst *Ground;                                      // +0x28
	phInst *FarGround;                                   // +0x2C, a few big quads. The name is a guess
	zipFile *TextureArchive;                             // +0x30
};

#endif
