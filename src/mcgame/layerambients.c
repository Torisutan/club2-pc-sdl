#include "mcgame/layerambients.h"

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/memory.h"
#include "data/resource.h"
#include "gfx/model.h"
#include "gfx/texture.h"
#include "mcai/ambienttraffic.h"
#include "mcai/ambientvehicle.h"
#include "mcai/trainmanager.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcbanger/bangermgr.h"
#include "mcbanger/forcefield.h"
#include "mceffects/glass.h"
#include "mcgame/mcdata.h"
#include "mcgame/mcresource.h"
#include "mcped/pedmgr.h"
#include "model/getpivot.h"
#include "ph/archmgr.h"
#include "ph/ragdollmgr.h"
#include "snd_control/bank.h"


// 0x0040A4D0
mcLayerAmbients::mcLayerAmbients()
{
	Texture = 0;
	Bank = 0;
	Resources = 0;
	ResourceNames = 0;
}

// 0x0040A4F0
const char *mcLayerAmbients::GetName()
{
	return "ambients";
}

// 0x0040A500
mcLayerAmbients::~mcLayerAmbients()
{
}

// 0x0040A510
void mcLayerAmbients::Load()
{
	if (CurrentRace.UseResources && !datArgParser::Get("tunelights") && !datArgParser::Get("noambientresources")) {
		char path[256];
		formatf(path, sizeof(path), "%s\\%s\\ambients_%s", "resource_x", CityNames[CurrentRace.City], TimeOfDayNames[CurrentRace.TimeOfDay]);
		LogResourceForShiplist(path);
		formatf(path, sizeof(path), "%s\\%s\\ambients_%s_notraffic", "resource_x", CityNames[CurrentRace.City], TimeOfDayNames[CurrentRace.TimeOfDay]);
		LogResourceForShiplist(path);
		formatf(path, sizeof(path), "%s\\%s\\ambients_%s_nopeds", "resource_x", CityNames[CurrentRace.City], TimeOfDayNames[CurrentRace.TimeOfDay]);
		LogResourceForShiplist(path);
		formatf(path, sizeof(path), "%s\\%s\\ambients_%s_notraffic_nopeds", "resource_x", CityNames[CurrentRace.City], TimeOfDayNames[CurrentRace.TimeOfDay]);
		LogResourceForShiplist(path);

		// Only a network game may be without traffic or pedestrians.
		formatf(path, sizeof(path), "%s\\%s\\ambients_%s%s%s", "resource_x", CityNames[CurrentRace.City], TimeOfDayNames[CurrentRace.TimeOfDay],
			CurrentRace.Unknown159 && !CurrentRace.Unknown162 ? "_notraffic" : "", CurrentRace.Unknown159 && !CurrentRace.Unknown164 ? "_nopeds" : "");
		Resources = GetResourceLoader()->FUN_00614fc0(path, 2);
		ResourceNames = FUN_006150a0(path, Resources);
	}

	RAGDOLLMGR->InitTypes(5);
	RAGDOLLMGR->Init(12, 1, 0, 0, 10, 9);
	Texture = gfxGetTexture("fx_smoke_particle", true, false);

	char bank[64];
	formatf(bank, sizeof(bank), "%c_ambient", CityNames[CurrentRace.City][0]);
	Bank = BANKMGR->Load(bank, sndBank::Samples, false, false);

	mcTrainManager::Create();
	if (!CurrentRace.Unknown159)
		TRAINMGR->LoadCityTrains(CityNames[CurrentRace.City]);
	else
		Displayf("Not Loading City %s Trains - Since its Network Mode", CityNames[CurrentRace.City]);

	if (CurrentRace.Unknown164 && CurrentRace.PedestrianDensity) {
#line 190
		NEW mcPedMgr;
		PEDMGR->Load();
	}

	aiAmbientTraffic::Create();
	TRAFFIC->Load(CityNames[CurrentRace.City], 0);

#line 214
	NEW mcGlassMgr;

	if (CurrentRace.Unknown161)
		mcBangerManager::Get()->Load();
	gfxPruneTextures();
	gfxPruneModels();
	FUN_00574d20();
	Loaded = true;
}

// 0x0040A860
void mcLayerAmbients::Unload()
{
	delete PEDMGR;
	PEDMGR = 0;
	mcBangerManager::Get()->Unload();
	mcForceFieldManager::Get()->Reset();
	GLASSMGR->Destroy();
	aiAmbientTraffic::Destroy();
	mcTrainManager::Destroy();
	aiAmbientCollider::ClearFree();
	phArchetypeMgr::GetInstance()->RemoveUnused(false);
	if (ResourceNames) {
		ResourceNames->FUN_00614d90();
		ResourceNames = 0;
	}
	if (Resources) {
		FreeAligned(Resources);
		Resources = 0;
	}
	if (Bank)
		BANKMGR->Unload(Bank->GetName());
	Bank = 0;
	if (Texture) {
		gfxReleaseTexture(Texture);
		Texture = 0;
	}
	RAGDOLLMGR->Kill();
	RAGDOLLMGR->KillTypes();
	mcLayer::Unload();
}
