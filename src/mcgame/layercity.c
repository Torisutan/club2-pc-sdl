#include "mcgame/layercity.h"

#include "core/file.h"
#include "core/new.h"
#include "core/output.h"
#include "cranimation/animation.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/memory.h"
#include "data/replay.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "fx/ptx.h"
#include "fx/track.h"
#include "gfx/model.h"
#include "gfx/texmovie.h"
#include "gfx/texture.h"
#include "mcai/railnetwork.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/surfacesound.h"
#include "mcbanger/bangermgr.h"
#include "mcbanger/levelsimple.h"
#include "mceffects/chunks.h"
#include "mceffects/glass.h"
#include "mceffects/mceffects.h"
#include "mceffects/swptx.h"
#include "mcgame/mcdata.h"
#include "mcgame/mcresource.h"
#include "mcgame/options.h"
#include "mclevel/cullable.h"
#include "mclevel/level.h"
#include "mclevel/glows.h"
#include "mclevel/occluder.h"
#include "mcraceed/raceeditor.h"
#include "ph/archmgr.h"
#include "ph/contact.h"
#include "ph/octree.h"
#include "ph/sleep.h"
#include "ph/surface.h"
#include "snd_control/bank.h"
#include "vehicle/wheelptx.h"
#include "zipfile/zipfile.h"

#include <string.h>


// 0x0040AEA0
mcLayerCity::mcLayerCity()
{
	Resources = 0;
	TextureResources = 0;
	TextureNames = 0;
	PhysLevel = 0;
	Simulator = 0;
	Ground = 0;
	FarGround = 0;
	TextureArchive = 0;
}

// 0x0040AED0
const char *mcLayerCity::GetName()
{
	return "city";
}

// 0x0040AEE0
mcLayerCity::~mcLayerCity()
{
}

// 0x0040AEF0
void mcLayerCity::LoadOctreeLimits(int &maxVerts, int &maxPolys, int &maxEdges)
{
	Stream *stream = ASSETP->Open("bound", CurrentRace.GetCityName(), "bndmax", false, true);
	if (!stream)
		Errorf("mcLayerCity:LoadOctreeLimits - failed to load limits for city '%s'", CurrentRace.GetCityName());
	datTokenizer tokenizer(CurrentRace.GetCityName(), stream);
	tokenizer.MatchToken("maxOtEdges:");
	maxEdges = tokenizer.GetInt();
	tokenizer.MatchToken("maxOtPolys:");
	maxPolys = tokenizer.GetInt();
	tokenizer.MatchToken("maxOtVerts:");
	maxVerts = tokenizer.GetInt();
	stream->Close();
}

// 0x0040AFD0
void mcLayerCity::Reload()
{
	if (CurrentRace.UseResources && TextureResources) {
		char path[256];
		formatf(path, sizeof(path), "%s/%s/textures_%s_%s", "resource_x", CurrentRace.GetCityName(), TimeOfDayNames[Options.TimeOfDay], CurrentRace.GetWeatherName());
		GetResourceLoader()->Reload(TextureResources, path, 3);

		// Only so that the reads are the same as in Load.
		Stream *stream = ASSETP->Open(path, "rnt", false, true);
		if (stream)
			stream->Close();
		else
			Warningf("mcLayerCity::Reload -- dummy nametable open didn't work right?");
	}
}

// 0x0040B0B0
void mcLayerCity::InitPhys()
{
	phArchetypeMgr::CreateInstance(400);
	phArchetype::DefaultDensity = 0.15f;
	phArchetype::DefaultGravityFactor = 2.0f;
	phArchetype::SetDefaultFolder("tune/phys");

#line 139
	PhysLevel = NEW mcLevelSimple;
	PhysLevel->InitRooms(Vector3(LEVEL->Min.x - 50.0f, LEVEL->Min.y, LEVEL->Min.z - 50.0f), Vector3(LEVEL->Max.x + 50.0f, LEVEL->Max.y, LEVEL->Max.z + 50.0f), 50.0f);

	int numStatic, numFixed, unknown;
	FUN_004785d0(LEVEL->Name, numStatic, numFixed, unknown);
	int maxFixed = numFixed + 10;
	int maxStatic = numStatic + 326;
	int maxActive = 96;
	int maxInactive = 512;
	Displayf("mcLayerCity:InitPhys - object limits: fixed %d, static %d, active %d, inactive %d", maxFixed, maxStatic, maxActive, maxInactive);
	PhysLevel->MaxActive = maxActive;
	PhysLevel->MaxInactive = maxInactive;
	PhysLevel->MaxStatic = maxStatic;
	PhysLevel->MaxFixed = maxFixed;
	PhysLevel->Init();
	PHLEVEL = PhysLevel;

#line 168
	Simulator = NEW mcSimulator;
	PHSIM = Simulator;
	Simulator->Init(PhysLevel);
	phContact::SetSamples(3, 10.0f);

	char name[256];
	formatf(name, sizeof(name), "%s_quad_0", CurrentRace.GetCityName());
	phBound *bound = LoadBound(name);
	if (bound) {
#line 187
		phArchetype *archetype = NEW phArchetype;
		archetype->SetBound(bound);
		archetype->SetTypeFlags(0x10000, true);
#line 191
		FarGround = NEW phInst;
		FarGround->SetArchetype(archetype);
		FarGround->Matrix.Set(M34_IDENTITY);
		PhysLevel->AddFixedObject(FarGround);
	}

	bound = LoadBound(CurrentRace.GetCityName());
#line 201
	phArchetype *archetype = NEW phArchetype;
	archetype->SetBound(bound);
	archetype->SetTypeFlags(0x10000, true);
#line 204
	Ground = NEW phInst;
	Ground->SetArchetype(archetype);
	Ground->Matrix.Set(M34_IDENTITY);
	PhysLevel->AddFixedObject(Ground);

	phSleep::MaxSpeed2 = 0.05f;
	phSleep::MaxAngSpeed2 = 0.05f;
}

// 0x0040B4B0
void mcLayerCity::Load()
{
	datDisplayUsed("first");
	datResourceNames *names = 0;
	int maxVerts = 0;
	int maxPolys = 0;
	int maxEdges = 0;
	LoadOctreeLimits(maxVerts, maxPolys, maxEdges);
	phOctreeCell::CreateBuffers(maxPolys, maxEdges, maxVerts);
	phQuadtreeCell::CreateBuffers(2000, 2000, 2000);
	lvlMaterialMgr::CreateInstance(100);

	char path[256];
	if (CurrentRace.UseResources) {
		formatf(path, sizeof(path), "%s/%s/textures_%s_%s", "resource_x", CurrentRace.GetCityName(), TimeOfDayNames[Options.TimeOfDay], CurrentRace.GetWeatherName());
		TextureResources = GetResourceLoader()->FUN_00614fc0(path, RESOURCE_CITY);
		formatf(path, sizeof(path), "%s/%s/textures_original", "resource_x", CurrentRace.GetCityName());
		if (!TextureResources)
			TextureResources = GetResourceLoader()->FUN_00614fc0(path, RESOURCE_CITY);
		TextureNames = FUN_006150a0(path, TextureResources);
		datDisplayUsed("third");
		formatf(path, sizeof(path), "%s/%s/%s", "resource_x", CurrentRace.GetCityName(), CurrentRace.GetCityName());
		Resources = GetResourceLoader()->FUN_00614fc0(path, RESOURCE_CITY2);
		names = FUN_006150a0(path, Resources);
		datDisplayUsed("fourth");
	}

	coreFileMethods *methods = CurrentFileMethods;
	if (methods == zipFile::GetMethods()) {
		const char *root = 0;
		datArgParser::Get("path", 0, &root);
		formatf(path, sizeof(path), "%s/texture_x/%s_%s_%s.dat", root, CurrentRace.GetCityName(), CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
#line 321
		TextureArchive = NEW zipFile;
		TextureArchive->InitStandard(path);
	}

	CreateNeonGlow();
	datDisplayUsed("--- MC: Before LEVEL load ---");
#line 345
	NEW mcLevel;
	crAnimation::TranslationRange = 50.0f;
	Printf("-- Loading City --\n");
	datDisplayUsed("--- MC: Before LEVEL load ---");
	LEVEL->Load(CurrentRace.GetCityName());

#line 356
	NEW fxParticlesMgr(100);
	NEW lvlTrackManagerList(128);
	lvlLoadTrackTextures();
	vehWheelPtx::ConstructClass(0);
	vehWheelPtx::TexName = "ptx_wheel";
	mcSurfaceSoundList::Create();
	InitPhys();

#line 373
	NEW mcOccluderSystem;
	Warningf("***********************************");
	Warningf("*** Begin Load Occluder Dataset ***");
	Warningf("***********************************");
	formatf(path, sizeof(path), "city/%s", CurrentRace.GetCityName());
	if (!OCCLUDERS->LoadDataset(CurrentRace.GetCityName(), path))
		Warningf(" Failed to load occluder dataset for city %s ", CurrentRace.GetCityName());
	else
		OCCLUDERS->Loaded = true;
	Warningf(" Occluder data Version %d ", OCCLUDERS->Version);
	Warningf("***********************************");
	Warningf("*** End Load Occluder Dataset ***");
	Warningf("***********************************");

#line 401
	NEW mcGlow;
	mcSwPtx::Create();
	GLOWS->Init();
	GLOWS->LoadConditions(CurrentRace.GetCityName(), CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
	LoadHeadlights();
	LoadExplosions();
#line 426
	NEW mcChunkMgr;
	CHUNKMGR->Load();

#line 435
	NEW aiRailNetwork;
	bool traffic = true;
	if (RaceEditorOpen)
		traffic = false;
	RAILNETWORK->Load(CurrentRace.GetCityName(), true, traffic);
	LoadPickups();

	if (names)
		names->FUN_00614d90();
	gfxPruneTextures();
	gfxPruneModels();

	AUDIOMGR->LoadCity();
	char bank[256];
	strcpy(bank, "impact_ ");
	bank[7] = CurrentRace.GetCityName()[0];
	BANKMGR->Load(bank, 0, false, false);
	Loaded = true;
}

// 0x0040BA10
void mcLayerCity::Unload()
{
	delete RAILNETWORK;
	datReplay::Reset();
	FreePickups();
	CHUNKMGR->Destroy();
	FreeExplosions();
	FreeHeadlights();
	if (GLASSMGR)
		GLASSMGR->Destroy();
	if (OCCLUDERS)
		OCCLUDERS->Destroy();
	if (GLOWS)
		GLOWS->Free();

	delete Ground;
	Ground = 0;
	phOctreeCell::FreeBuffers();
	delete FarGround;
	FarGround = 0;
	if (phQuadtreeCell::HasBuffers())
		phQuadtreeCell::FreeBuffers();
	delete Simulator;
	Simulator = 0;
	delete PhysLevel;
	PhysLevel = 0;
	mcSwPtx::Destroy();
	phArchetypeMgr::DeleteInstance();
	lvlMaterialMgr::DeleteInstance();
	mcSurfaceSoundList::Destroy();
	vehWheelPtx::DestroyClass();
	lvlFreeTrackTextures();
	delete lvlTrackManagerList::Instance;
	delete fxParticlesMgr::GetInstance();
	delete LEVEL;
	DestroyNeonGlow();

	if (TextureNames) {
		TextureNames->FUN_00614d90();
		TextureNames = 0;
	}
	if (TextureResources) {
		FreeAligned(TextureResources);
		TextureResources = 0;
	}
	if (TextureArchive) {
		delete TextureArchive;
		TextureArchive = 0;
	}
	if (Resources) {
		FreeAligned(Resources);
		Resources = 0;
	}

	char bank[256];
	strcpy(bank, "impact_ ");
	bank[7] = CurrentRace.GetCityName()[0];
	BANKMGR->Unload(bank);
	AUDIOMGR->UnloadCity();
	gfxTextureMovie::KillAll();
	mcLayer::Unload();
}
