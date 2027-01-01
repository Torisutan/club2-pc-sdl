#ifndef MCGAME_LAYERCARVIEWER_H
#define MCGAME_LAYERCARVIEWER_H

#include "mcgame/layer.h"

// The class name is ours.
class mcLayerCarViewer : public mcLayer {
public:
	mcLayerCarViewer();
	virtual ~mcLayerCarViewer();

	virtual void Load();
	virtual void Unload();
	virtual const char *GetName();
};

#endif
