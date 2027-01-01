#include "mcgame/layermgr.h"

#include "core/new.h"
#include "core/output.h"
#include "core/time.h"
#include "data/args.h"
#include "data/memory.h"
#include "gfx/model.h"
#include "gfx/texmovie.h"
#include "gfx/texture.h"
#include "memory/allocator.h"
#include "ph/archmgr.h"
#include "text/fonttex.h"


mcLayerMgr *mcLayerMgr::Instance;

int LayerDebug = 2;                                      // 0x006622B8
int LayerHeapSanity = 1;                                 // 0x006622BC

// Names from the message in EndLoad. No other code in the exe touches them, so it always prints zeros. They stand
// behind the variables of zipfile.c; which file owns them is unknown. They are not the times of zipFile.
float FileSeekTime;                                      // 0x0085D1CC
float FileReadTime;                                      // 0x0085D1D0

static unsigned int LoadTime;

// From the top of the heap down.
static int UnloadOrder[mcLayerMgr::LayerCount] = {
	mcLayerMgr::LAYER_RACE_EDITOR,
	mcLayerMgr::LAYER_CAR_VIEWER,
	mcLayerMgr::LAYER_MOVIE,
	mcLayerMgr::LAYER_FRONTEND,
	mcLayerMgr::LAYER_RACE,
	mcLayerMgr::LAYER_CONDITIONS,
	mcLayerMgr::LAYER_AMBIENTS,
	mcLayerMgr::LAYER_CPVS,
	mcLayerMgr::LAYER_CITY
};

// 0x00402590
void mcLayerMgr::Destroy()
{
	delete Instance;
	Instance = 0;
}

// 0x004025B0
mcLayerMgr *mcLayerMgr::Get()
{
	return Instance;
}

// 0x004025C0
mcLayer *mcLayerMgr::GetLayer(int layer)
{
	return Layers[layer];
}

// 0x004025D0
void mcLayerMgr::BeginLoad(int layer)
{
	FileSeekTime = 0.0f;
	FileReadTime = 0.0f;
	LoadTime = coreGetTime();
	Displayf("\n\nStart loading %s", Layers[layer]->GetName());
	Layers[layer]->PreLoad();
	if (layer >= LAYER_RACE && layer <= LAYER_RACE_EDITOR && !datArgParser::Get("leaktest"))
		datMarkAllocations();
	if (LayerDebug >= 1)
		txtPrintFonts();
	Displayf("Available memory: %3.3f M", memMemoryAllocator::GetCurrent()->GetAvailable() / (1024.0f * 1024.0f));
}

// 0x00402680
void mcLayerMgr::EndLoad(int layer)
{
	Displayf("Available memory: %3.3f M", memMemoryAllocator::GetCurrent()->GetAvailable() / (1024.0f * 1024.0f));
	LoadTime = coreGetTime() - LoadTime;
	Displayf("\n\nDone loading %s - %.2f+%.2fms read+seek, %dms total", Layers[layer]->GetName(),
		FileReadTime, FileSeekTime, LoadTime);
	if (LayerDebug >= 1)
		txtPrintFonts();
	gfxPruneTextures();
	gfxPruneTextureMovies();
	gfxPruneModels();
	if (phArchetypeMgr::Exists())
		phArchetypeMgr::GetInstance()->Prune();
}

// 0x00402740
void mcLayerMgr::BeginUnload(int layer)
{
	Displayf("\n\nStart unloading %s", Layers[layer]->GetName());
	if (LayerDebug >= 1)
		txtPrintFonts();
}

// 0x00402770
void mcLayerMgr::EndUnload(int layer)
{
	Displayf("\n\nDone unloading %s", Layers[layer]->GetName());
	Layers[layer]->PostUnLoad();
	if (LayerDebug >= 1)
		txtPrintFonts();
	if (layer >= LAYER_RACE && layer <= LAYER_RACE_EDITOR && !datArgParser::Get("leaktest"))
		datReportLeaks();
}

// 0x00402800
mcLayerMgr::mcLayerMgr()
{
	datArgParser::Get("layerDebug", 0, LayerDebug);
	datArgParser::Get("layerHeapSanity", 0, LayerHeapSanity);

	Layers[LAYER_CITY] = &City;
	Layers[LAYER_CPVS] = &Cpvs;
	Layers[LAYER_CONDITIONS] = &Conditions;
	Layers[LAYER_AMBIENTS] = &Ambients;
	Layers[LAYER_RACE] = &Race;
	Layers[LAYER_MOVIE] = &Movie;
	Layers[LAYER_FRONTEND] = &FrontEnd;
	Layers[LAYER_RACE_EDITOR] = &RaceEditor;
	Layers[LAYER_CAR_VIEWER] = &CarViewer;
}

// 0x004028E0
mcLayerMgr *mcLayerMgr::Create()
{
#line 53
	return Instance = NEW mcLayerMgr;
}

// 0x00402910
void mcLayerMgr::UnloadAllButCity()
{
	for (int i = 0; i < LayerCount; i++) {
		int layer = UnloadOrder[i];
		if (layer != LAYER_CPVS && layer != LAYER_CITY)
			UnloadIfLoaded(layer);
	}
}

// 0x00402970
void mcLayerMgr::UnloadAll()
{
	for (int i = 0; i < LayerCount; i++)
		UnloadIfLoaded(UnloadOrder[i]);
}

// 0x004029D0
mcLayerMgr::~mcLayerMgr()
{
	UnloadAll();
}
