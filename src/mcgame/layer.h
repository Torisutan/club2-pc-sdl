// The class name and the names of its methods are in the messages of the exe or in mc2hook's list, except DisplayUnloadingScreen and DisplayLoadingText (ours).
#ifndef MCGAME_LAYER_H
#define MCGAME_LAYER_H

#include "data/base.h"

// A part of the game that is loaded and unloaded as one: the city, a race, the front end. Layers lie on the heap like a stack.
class mcLayer : public datBase {
public:
	enum LoadingText { TEXT_NONE, TEXT_TUTORIAL, TEXT_COPRACE };	// our names

	mcLayer();
	virtual ~mcLayer();

	virtual bool IsLoaded();
	virtual void Load();
	virtual void Unload();
	virtual void Reload();
	virtual void PreLoad();                              // "PostLoad" in the community list, but it runs before Load
	virtual void PostUnLoad();
	virtual const char *GetName() = 0;
	virtual void DisplayUnloadingScreen() {}
	virtual void DisplayLoadingScreen(char text, bool nextRace);
	virtual void DisplayLoadingText(char text);

	void LogResourceForShiplist(const char *name);

protected:
	bool Loaded;                                         // +0x04
	char *HeapTop;                                       // +0x08, before loading
	void *OldLowWater;                                       // +0x0C
	int FreeMemory;                                      // +0x10, before loading
};

// Set with -layerDebug=N and -layerHeapSanity=N.
extern int LayerDebug;
extern int LayerHeapSanity;

#endif
