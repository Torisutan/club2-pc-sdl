#include "mcgame/layerrace.h"

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/memory.h"
#include "data/resource.h"
#include "data/shiplist.h"
#include "gfx/model.h"
#include "gfx/texture.h"
#include "mcai/ambienttraffic.h"
#include "mcai/manager.h"
#include "mcai/railnetwork.h"
#include "mcaudio/mcaudiomgr.h"
#include "mceffects/mceffects.h"
#include "mceffects/mcparticlefog.h"
#include "mcgame/carmodel.h"
#include "mcgame/checkpoint.h"
#include "mcgame/game.h"
#include "mcgame/mcdata.h"
#include "mcgame/mcresource.h"
#include "mcgame/opponenticon.h"
#include "mcgame/pausemenu.h"
#include "mcgame/pickupmgr.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racer.h"
#include "mcgame/replaymgr.h"
#include "mchud/popupmgr.h"
#include "mclevel/level.h"
#include "mcped/pedmgr.h"
#include "memory/allocator.h"
#include "model/getpivot.h"
#include "ph/archmgr.h"
#include "text/fonttex.h"
#include "text/stringtable.h"

#include <new>


// Several functions without code, which LINK merged into one.
void FUN_005c3560();

enum { NumRaceFonts = 4 };

static const char *RaceFontNames[NumRaceFonts] = { "criminal", "digital", "crystalclear", "popup" };

// 0x00409F00
mcLayerRace::mcLayerRace()
{
	Resources = 0;
}

// 0x00409F20
const char *mcLayerRace::GetName()
{
	return "race";
}

// 0x00409F30
mcLayerRace::~mcLayerRace()
{
}

// 0x00409F40
void mcLayerRace::Load()
{
	datShiplist::SetSection(":RL_RESOURCES");
	datResourceNames *names = 0;
	if (CurrentRace.UseResources && !datArgParser::Get("noraceresources")) {
		char path[256];
		if (!CurrentRace.Unknown159) {
			// Network games use the file of one race of each city.
			const char *network = 0;
			switch (CurrentRace.City) {
			case mcRaceConfig::CITY_LA:
				network = "lamauro_arcade_net";
				break;
			case mcRaceConfig::CITY_PARIS:
				network = "paris_arcade_net";
				break;
			case mcRaceConfig::CITY_TOKYO:
				network = "tokyoarcade_arcade_net";
				break;
			}
			formatf(path, sizeof(path), "%s/%s/race/%s", "resource_x", CityNames[CurrentRace.City], network);
			LogResourceForShiplist(path);

			formatf(path, sizeof(path), "%s/%s/race/%s", "resource_x", CityNames[CurrentRace.City], CurrentRace.RaceName);
			Resources = GetResourceLoader()->FUN_00614fc0(path, 3);
			names = FUN_006150a0(path, Resources);
		}
		if (!Resources) {
			const char *network;
			switch (CurrentRace.City) {
			case mcRaceConfig::CITY_LA:
				network = "lamauro_arcade_net";
				break;
			case mcRaceConfig::CITY_PARIS:
				network = "paris_arcade_net";
				break;
			case mcRaceConfig::CITY_TOKYO:
				network = "tokyoarcade_arcade_net";
				break;
			default:
				Warningf("No '_net' race resource file for %s", CityNames[CurrentRace.City]);
				network = CityNames[CurrentRace.City];
				break;
			}
			formatf(path, sizeof(path), "%s/%s/race/%s", "resource_x", CityNames[CurrentRace.City], network);
			Resources = GetResourceLoader()->FUN_00614fc0(path, 3);
			names = FUN_006150a0(path, Resources);
		}
	}

	datShiplist::SetSection(":RL_AUDIO");
	AUDIOMGR->LoadBanks();

	datShiplist::SetSection(":RL_STRINGTABLE");
	DefaultFontName = "popup";
	STRINGTABLE.Load("mcstrings", LanguageID, 2, false);
#line 271
	Fonts = NEW txtFontTex *[NumRaceFonts];
	for (int i = 0; i < NumRaceFonts; i++)
		Fonts[i] = txtGetFontTex(RaceFontNames[i], false);

	datShiplist::SetSection(":RL_PARSER");
	FUN_005c3560();

	datShiplist::SetSection(":RL_COPMGR");
	aiCopMgr::Init();

	datShiplist::SetSection(":RL_HANDOFGOD");
	LoadHandOfGod();

	datShiplist::SetSection(":RL_RACEMANAGER");
	mcRaceMgr::Create();
	RACEMGR->Load();

	datShiplist::SetSection(":RL_POWERUPS");
	mcPowerUpMgr::Create();
	POWERUPMGR->Load("weapons");

	datShiplist::SetSection(":RL_CARICON");
	LoadCarModelIcons();
	CreateOpponentIcon();
	LoadWaterSpray();
	LoadCarShadows();

	datShiplist::SetSection(":RL_EFFECTS");
	FUN_005c3560();
	LoadSparks();
	LoadLightning();
	LoadCheckpointModels();

	datShiplist::SetSection(":RL_OPPONENTS");
	aiOpponentManager::Create();
	OPPONENTMGR->Init(names != 0);

	datShiplist::SetSection(":RL_TRAFFICLIGHTS");
	RAILNETWORK->LoadTrafficControls();

	datShiplist::SetSection(":RL_POPUPMANAGER");
	mcPopupMgr::Create(7);

	datShiplist::SetSection(":RL_PAUSEMENU");
	mcPauseMenu::Create();
	if (names)
		names->FUN_00614d90();

	datShiplist::SetSection(":RL_PLAYERMANAGER");
	mcPlayerManager::Create();

	datShiplist::SetSection(":RL_HUDS");
	PLAYERMGR->Init();
	mcRacerList::Create();
	RACERS->Init();

	datShiplist::SetSection(":RL_POSTLOADAUDIO");
	AUDIOMGR->LoadRace();
	RACEMGR->PostLoad();
	mcParticleFog::UpdateAll();
	gfxPruneTextures();
	gfxPruneModels();
	mcReplayMgr::Create();
	FUN_00574d20();
	GAME->CreateTransition();
	FUN_005c3560();
	Loaded = true;
}

// 0x0040A320
void mcLayerRace::Unload()
{
	FUN_005c3560();
	FUN_005c3560();
	mcReplayMgr::Destroy();
	mcPauseMenu::Destroy();
	LEVEL->Reset();
	AUDIOMGR->StopAll();
	TRAFFIC->FUN_004e7f30();
	mcRaceMgr::Destroy();
	mcPopupMgr::Destroy();
	FreeHandOfGod();
	FUN_005c3560();
	mcRacerList::Destroy();
	mcPlayerManager::Destroy();
	OPPONENTMGR->Shutdown();
	aiOpponentManager::Destroy();
	FreeCheckpointModels();
	FreeLightning();
	FreeSparks();
	FreeSpotlights();
	FreeWaterSpray();
	DestroyOpponentIcon();
	FreeCarModelIcons();
	FreeCarShadows();
	mcPowerUpMgr::Destroy();
	TRAFFIC->FUN_004e6540();
	if (PEDMGR)
		PEDMGR->ReleaseRace();
	phArchetypeMgr::GetInstance()->RemoveUnused(false);
	for (int i = 0; i < NumRaceFonts; i++)
		txtFreeFontTex(Fonts[i]);
	delete[] Fonts;
	STRINGTABLE.Kill();
	if (Resources)
		FreeAligned(Resources);
	Resources = 0;
	FUN_005c3560();
	AUDIOMGR->UnloadRace();
	if (datArgParser::Get("memsummary"))
		memMemoryAllocator::GetCurrent()->WriteSummary(0);
	mcLayer::Unload();
	GAME->DestroyTransition();
	mcConfig::FreeRenderTargets();
}
