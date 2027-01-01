#ifndef MCGAME_LAYERCITY_H
#define MCGAME_LAYERCITY_H

#include "mcgame/layer.h"

class mcLevelSimple;
class mcSimulator;
class phInst;
class zipFile;

// LoadOctreeLimits and InitPhys are in messages of the exe; the names of the members are ours.
class mcLayerCity : public mcLayer {
public:
	mcLayerCity();
	virtual ~mcLayerCity();

	virtual void Load();
	virtual void Unload();
	virtual const char *GetName();

private:
	void LoadOctreeLimits(int &maxVerts, int &maxPolys, int &maxEdges);
	void InitPhys();

	mcLevelSimple *PhysLevel;                            // +0x20
	mcSimulator *Simulator;                              // +0x24
	phInst *Ground;                                      // +0x28
	phInst *FarGround;                                   // +0x2C, a few big quads. The name is a guess
	zipFile *TextureArchive;                             // +0x30
};

#endif
