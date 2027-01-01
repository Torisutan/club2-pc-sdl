#ifndef MCGAME_LAYERRACEEDITOR_H
#define MCGAME_LAYERRACEEDITOR_H

#include "mcgame/layer.h"

// The class name is ours.
class mcLayerRaceEditor : public mcLayer {
public:
	mcLayerRaceEditor();
	virtual ~mcLayerRaceEditor();

	virtual void Load();
	virtual void Unload();
	virtual const char *GetName();
};

#endif
