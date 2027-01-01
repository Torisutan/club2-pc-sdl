#include "mcgame/layerconditions.h"

#include "core/output.h"
#include "data/memory.h"
#include "data/resource.h"
#include "gfx/model.h"
#include "gfx/texture.h"
#include "mcbanger/levelsimple.h"
#include "mcgame/mcdata.h"
#include "mcgame/mcresource.h"
#include "mclevel/cullable.h"
#include "mclevel/level.h"
#include "mclevel/glows.h"
#include "mcped/pedmgr.h"
#include "ph/simulator.h"


// 0x0040A970
mcLayerConditions::mcLayerConditions()
{
	Resources = 0;
	ResourceNames = 0;
}

// 0x0040A990
const char *mcLayerConditions::GetName()
{
	return "conditions";
}

// 0x0040A9A0
mcLayerConditions::~mcLayerConditions()
{
}

// 0x0040A9B0
void mcLayerConditions::Load()
{
	if (CurrentRace.UseResources) {
		char path[256];
		formatf(path, sizeof(path), "%s/%s/%s_%s", "resource_x", CityNames[CurrentRace.City], TimeOfDayNames[CurrentRace.TimeOfDay], WeatherNames[CurrentRace.Weather]);
		Resources = GetResourceLoader()->FUN_00614fc0(path, 3);
		ResourceNames = FUN_006150a0(path, Resources);
	}

	LEVEL->LoadConditions();
	PHSIM->Level->FUN_00479420();
	if (CurrentRace.Weather == mcRaceConfig::WEATHER_RAIN)
		PHSIM->Level->FUN_00479280();
	LoadNeonGlow();
	GLOWS->LoadConditions(CityNames[CurrentRace.City], TimeOfDayNames[CurrentRace.TimeOfDay], WeatherNames[CurrentRace.Weather]);
	if (PEDMGR) {
		int density = 26;
		if (CurrentRace.Weather == mcRaceConfig::WEATHER_RAIN)
			density = 13;
		PEDMGR->SetDensity(density);
	}
	gfxPruneTextures();
	gfxPruneModels();
	if (ResourceNames) {
		ResourceNames->FUN_00614d90();
		ResourceNames = 0;
	}
	Loaded = true;
}

// 0x0040AAF0
void mcLayerConditions::Unload()
{
	LEVEL->FreeConditions();
	FreeNeonGlow();
	GLOWS->FreeConditions();
	if (Resources) {
		FreeAligned(Resources);
		Resources = 0;
	}
	PHSIM->Level->FUN_00479680();
	mcLayer::Unload();
}
