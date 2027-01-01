// The class name is from the community list of names (docs/evidence/names.tsv). Its method names are ours.
#ifndef MCGAME_LAYERMGR_H
#define MCGAME_LAYERMGR_H

#include "data/base.h"
#include "mcgame/layerambients.h"
#include "mcgame/layercarviewer.h"
#include "mcgame/layercity.h"
#include "mcgame/layerconditions.h"
#include "mcgame/layercpvs.h"
#include "mcgame/layerfrontend.h"
#include "mcgame/layermovie.h"
#include "mcgame/layerrace.h"
#include "mcgame/layerraceeditor.h"

class mcLayerMgr : public datBase {
public:
	enum {
		LAYER_CITY,
		LAYER_CPVS,
		LAYER_CONDITIONS,
		LAYER_AMBIENTS,
		LAYER_RACE,
		LAYER_MOVIE,
		LAYER_FRONTEND,
		LAYER_RACE_EDITOR,
		LAYER_CAR_VIEWER,
		LayerCount
	};

	mcLayerMgr();
	virtual ~mcLayerMgr();

	static mcLayerMgr *Create();
	static void Destroy();
	static mcLayerMgr *Get();

	mcLayer *GetLayer(int layer);

	void Load(int layer)
	{
		BeginLoad(layer);
		GetLayer(layer)->Load();
		EndLoad(layer);
	}

	void Unload(int layer)
	{
		BeginUnload(layer);
		GetLayer(layer)->Unload();
		EndUnload(layer);
	}

	void LoadIfNeeded(int layer)
	{
		if (!GetLayer(layer)->IsLoaded())
			Load(layer);
	}

	void UnloadIfLoaded(int layer)
	{
		if (GetLayer(layer)->IsLoaded())
			Unload(layer);
	}

	void UnloadAll();
	void UnloadAllButCity();

	void BeginLoad(int layer);
	void EndLoad(int layer);
	void BeginUnload(int layer);
	void EndUnload(int layer);

private:
	static mcLayerMgr *Instance;

	mcLayer *Layers[LayerCount];                         // +0x004
	mcLayerCity City;                                    // +0x028
	mcLayerCpvs Cpvs;                                    // +0x05C
	mcLayerConditions Conditions;                        // +0x078
	mcLayerAmbients Ambients;                            // +0x094
	mcLayerRace Race;                                    // +0x0B8
	mcLayerMovie Movie;                                  // +0x0D4
	mcLayerFrontEnd FrontEnd;                            // +0x0E8
	mcLayerRaceEditor RaceEditor;                        // +0x104
	mcLayerCarViewer CarViewer;                          // +0x118
};

#endif
