#include "mcgame/layerfrontend.h"

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/memory.h"
#include "gfx/texmovie.h"
#include "gfx/texture.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcgame/game.h"
#include "mcgame/mcdata.h"
#include "text/stringtable.h"


// 0x00409AA0
mcLayerFrontEnd::mcLayerFrontEnd()
{
	Hub = 0;
}

// 0x00409AC0
const char *mcLayerFrontEnd::GetName()
{
	return "frontend";
}

// 0x00409AD0
mcLayerFrontEnd::~mcLayerFrontEnd()
{
	delete Hub;
}

// 0x00409AF0
void mcLayerFrontEnd::Load()
{
	if (!DisclaimerShown)
		DisplayLoadingScreen(TEXT_NONE, false);

	DefaultFontName = "navigator_largest";
	STRINGTABLE.Load("mcstrings", LanguageID, 1, false);
	mcFeInternet::Create();
	AUDIOMGR->StartFrontEnd();
	Hub = NEW mcFEHub;
	Hub->Init();
	gfxPruneTextures();
	datDisplayUsed("front-end");
	Loaded = true;
}

// 0x00409C00
void mcLayerFrontEnd::Unload()
{
	mcFeInternet::Destroy();
	if (Hub) {
		Hub->Shutdown();
		delete Hub;
		Hub = 0;
	}
	STRINGTABLE.Kill();
	gfxResetTextureHash();
	gfxTextureMovie::KillAll();
	gfxPruneTextureMovies();
	mcLayer::Unload();
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void mcLayerFrontEnd::FUN_005c3560()
{
}
