#include "mcgame/layerfrontend.h"

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/memory.h"
#include "data/resource.h"
#include "gfx/texmovie.h"
#include "gfx/texture.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcgame/game.h"
#include "mcgame/mcdata.h"
#include "mcgame/mcresource.h"
#include "text/stringtable.h"


// 0x00409AA0
mcLayerFrontEnd::mcLayerFrontEnd()
{
	Hub = 0;
	Resources = 0;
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

	datResourceNames *names = 0;
	if (CurrentRace.UseResources && !datArgParser::Get("noferesources")) {
		char path[256];
		formatf(path, sizeof(path), "%s/frontend", "resource_x");
		Resources = GetResourceLoader()->FUN_00614fc0(path, 3);
		names = FUN_006150a0(path, Resources);
	}

	DefaultFontName = "navigator_largest";
	STRINGTABLE.Load("mcstrings", LanguageID, 1, false);
	mcFeInternet::Create();
	AUDIOMGR->StartFrontEnd();
#line 181
	Hub = NEW mcFEHub;
	Hub->Init();
	if (names)
		names->FUN_00614d90();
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
	if (Resources) {
		FreeAligned(Resources);
		Resources = 0;
	}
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
