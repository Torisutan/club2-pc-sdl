#ifndef MCGAME_LAYERMOVIE_H
#define MCGAME_LAYERMOVIE_H

#include "mcgame/layer.h"

// The class name is ours.
class mcLayerMovie : public mcLayer {
public:
	mcLayerMovie();
	virtual ~mcLayerMovie();

	virtual void Load();
	virtual void Unload();
	virtual const char *GetName();
};

#endif
