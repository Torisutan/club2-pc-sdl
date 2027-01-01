// The file name follows the messages "mcData: ..."; the exe does not have it. The borders are a guess: pcoptions.c starts at 0x0053B340.
#include "mcgame/mcdata.h"

#include <string.h>
#include "core/heap.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/random.h"
#include "data/regress.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/timemgr.h"
#include "data/tokenizer.h"
#include "gfx/font.h"
#include "gfx/pipeline.h"
#include "memory/allocator.h"
#include "mcgame/const.h"
#include "mcgame/options.h"
#include "mcgame/pcoptions.h"
#include "text/language.h"


void FUN_005c3560(int);                                  // empty
void InitVideoMode();                                    // 0x0053B9E0

extern const char *TextureFolder;                        // 0x006754AC, in loadimg.c
extern const char *ModelFolder;                          // 0x00675518, our name

mcRaceConfig CurrentRace;                                // 0x006C32C8
mcRaceConfig NextRace;                                   // 0x006C2E88

float AIDifficulty = -1.0f;                              // 0x006630C8
bool DevProps = true;                                    // 0x00663154
bool DevTraffic = true;                                  // 0x00663155
bool DevAI = true;                                       // 0x00663156
bool DevPeds = true;                                     // 0x00663157
bool DevCpvs = true;                                     // 0x00663158

int Sku;                                                 // 0x006C2C58
int LanguageID;                                          // 0x006C2C5C
int GameMode;                                            // 0x006C2C60
bool FromConfigurator;                                   // 0x006C2C64
static bool HasRenderTargets;
bool AllRacesOpen;                                       // 0x006C2C66
bool AllCitiesOpen;                                      // 0x006C2C67
bool AllVehiclesOpen;                                    // 0x006C2C68
bool AllCustomizationOpen;                               // 0x006C2C69
bool AllAbilitiesOpen;                                   // 0x006C2C6A
bool DifficultyOpen;                                     // 0x006C2C6B
bool AutoProgress;                                       // 0x006C3248
bool CycleGameFrontEnd;                                  // 0x006C3249
mcGameStateBase *GAMESTATE;                              // 0x006C3890
mcGameStateBase *GameStateOwner;                         // 0x006C3894
static char Args[512];

// 0x00539D70
void mcConfig::CreateRenderTargets()
{
	if (PCOptions.GetFullScreenEffects() && !HasRenderTargets) {
		HasRenderTargets = true;
		gfxBeginFrameBlending();
	}
}

// 0x00539DA0
void mcConfig::FreeRenderTargets()
{
	if (HasRenderTargets) {
		gfxEndFrameBlending();
		HasRenderTargets = false;
	}
}

// 0x00539DC0
const char *mcConfig::GetProductCode()
{
	switch (Sku) {
	case SKU_USA:
		return "SLUS-20209";
	case SKU_EUROPE1:
		return "SLES-51054";
	case SKU_EUROPE2:
		return "SLES-51054";
	case SKU_JAPAN:
		return "SLPM-20209";
	}
	Quitf("Unhandled sku");
	return "";
}

// 0x00539E10
void mcConfig::SetMode(const char *name)
{
	for (int i = 0; i < 5; i++) {
		if (!stricmp(GameModeNames[i], name)) {
			GameMode = i;
			return;
		}
	}
	Quitf("mcConfig::SetMode() failed");
}

// 0x00539E60
void mcConfig::StartRace()
{
	NextRace.AdjustViews();
	CurrentRace = NextRace;
	CurrentRace.Print();
	NextRace.Unknown161 = DevProps;
	NextRace.Unknown162 = DevTraffic;
	NextRace.Unknown163 = DevAI;
	NextRace.Unknown164 = DevPeds;
	NextRace.UseCpvs = DevCpvs;
}

// 0x00539ED0
void FUN_00539ed0()
{
	NextRace.Unknown161 = CurrentRace.Unknown161;
	NextRace.Unknown162 = CurrentRace.Unknown162;
	NextRace.Unknown163 = false;
	NextRace.MaxOpponents = 0;
	NextRace.Unknown164 = CurrentRace.Unknown164;
	NextRace.UseCpvs = CurrentRace.UseCpvs;
	NextRace.WeaponMode = CurrentRace.WeaponMode;
}

// 0x00539F20
void FUN_00539f20()
{
	NextRace.Unknown161 = CurrentRace.Unknown161;
	NextRace.Unknown162 = CurrentRace.Unknown162;
	NextRace.Unknown163 = CurrentRace.Unknown163;
	NextRace.Unknown164 = CurrentRace.Unknown164;
	NextRace.UseCpvs = CurrentRace.UseCpvs;
	NextRace.WeaponMode = CurrentRace.WeaponMode;
	NextRace.TimeOfDay = CurrentRace.TimeOfDay;
	NextRace.Weather = CurrentRace.Weather;
	NextRace.Cops = CurrentRace.Cops;
}

// 0x00539F90
void FUN_00539f90()
{
	NextRace.MaxOpponents = 100;
	NextRace.Unknown162 = false;
	NextRace.WeaponMode = mcRaceConfig::WEAPONS_NONE;
}

// 0x00539FB0
void mcConfig::OpenAll(bool open)
{
	AllRacesOpen = open;
	AllCitiesOpen = open;
	AllVehiclesOpen = open;
	AllCustomizationOpen = open;
	AllAbilitiesOpen = open;
}

// 0x00539FD0
bool mcConfig::IsAllOpen()
{
	if (!AllRacesOpen)
		return false;
	if (!AllCitiesOpen)
		return false;
	if (!AllVehiclesOpen)
		return false;
	if (!AllCustomizationOpen)
		return false;
	if (!AllAbilitiesOpen)
		return false;
	return true;
}

// 0x0053A010
void mcConfig::AutoDetectSku()
{
	Sku = SKU_USA;
	Displayf("mcConfig:AutoDetectSku - product code '%s'", GetProductCode());
}

// 0x0053A030
void mcConfig::InitArgs()
{
	AutoDetectSku();
	InitVideoMode();
	if (datArgParser::Get("unlockall")) {
		AllRacesOpen = true;
		AllCitiesOpen = true;
		AllVehiclesOpen = true;
		AllCustomizationOpen = true;
		AllAbilitiesOpen = true;
		DifficultyOpen = true;
	} else {
		if (datArgParser::Get("unlockraces"))
			AllRacesOpen = true;
		if (datArgParser::Get("unlockcities"))
			AllCitiesOpen = true;
		if (datArgParser::Get("unlockvehicles"))
			AllVehiclesOpen = true;
		if (datArgParser::Get("unlockcustomization"))
			AllCustomizationOpen = true;
		if (datArgParser::Get("unlockabilities"))
			AllAbilitiesOpen = true;
		if (datArgParser::Get("unlockinsanity") || datArgParser::Get("unlockdifficulty"))
			DifficultyOpen = true;
	}
	if (datArgParser::Get("lang") && datArgParser::GetNum("lang") > 0) {
		const char *code = 0;
		datArgParser::Get("lang", 0, &code);
		int language = txtLanguage::Find(code);
		if (language == -1)
			Quitf("Invalid language");
		Displayf("Setting language to %s (%d)", txtLanguage::GetCode(language), language);
		LanguageID = language;
	}
	PCOptions.Init();
	if (datArgParser::Get("fromconfigurator"))
		FromConfigurator = true;
	const char *mode = 0;
	if (datArgParser::Get("mode", 0, &mode))
		SetMode(mode);
}

// 0x0053A1E0
void mcConfig::InitRace()
{
	Options.ReadCommandLine();
	if (datArgParser::Get("noprops")) {
		DevProps = false;
		NextRace.Unknown161 = false;
	}
	if (datArgParser::Get("noambients") || datArgParser::Get("notraffic")) {
		DevTraffic = false;
		NextRace.Unknown162 = false;
	}
	// The original clears DevPeds here too, not DevAI.
	if (datArgParser::Get("noai")) {
		DevPeds = false;
		NextRace.Unknown163 = false;
	}
	if (datArgParser::Get("nopeds")) {
		DevPeds = false;
		NextRace.Unknown164 = false;
	}
	if (datArgParser::Get("preracesnapshot"))
		NextRace.Unknown168 = true;
	if (datArgParser::Get("preracesnapshotquit"))
		NextRace.FlythroughScreenShot = true;
	NextRace.UseResources = false;
	if (datArgParser::Get("devmenus"))
		NextRace.Unknown167 = true;
	if (datArgParser::Get("nocpvs")) {
		DevCpvs = false;
		NextRace.UseCpvs = false;
	}

	const char *locale = 0;
	if (datArgParser::Get("locale", 0, &locale))
		LoadCityData(locale, true);

	const char *level = 0;
	if (datArgParser::Get("level", 0, &level)) {
		NextRace.SetCity(level);
		if (datArgParser::Get("hood")) {
			for (int i = 0; i < mcRaceConfig::MaxHoods; i++)
				NextRace.Hoods[i] = false;
			int count = datArgParser::GetNum("hood");
			for (int j = 0; j < count; j++) {
				const char *hood = 0;
				datArgParser::Get("hood", j, &hood);
				if (hood && *hood)
					NextRace.SetHood(hood, true);
			}
		}
		if (datArgParser::Get("nohood")) {
			int count = datArgParser::GetNum("nohood");
			for (int j = 0; j < count; j++) {
				const char *hood = 0;
				datArgParser::Get("nohood", j, &hood);
				if (hood && *hood)
					NextRace.SetHood(hood, false);
			}
		}
	} else if (datArgParser::Get("hood")) {
		Quitf("You must specify a -level to use -hood");
	}

	const char *race = 0;
	if (datArgParser::Get("race", 0, &race)) {
		NextRace.SetRaceName(race);
		GameMode = MODE_1;
	}
	NextRace.LoadRaceInfo();

	const char *tod = 0;
	if (datArgParser::Get("tod", 0, &tod))
		NextRace.SetTOD(tod);
	const char *weather = 0;
	if (datArgParser::Get("weather", 0, &weather))
		NextRace.SetWeather(weather);
	const char *weaponMode = 0;
	if (datArgParser::Get("weaponmode", 0, &weaponMode))
		NextRace.SetWeaponMode(weaponMode);
	const char *teamMode = 0;
	if (datArgParser::Get("teammode", 0, &teamMode))
		NextRace.SetTeamMode(teamMode);

	int players = 1;
	if (datArgParser::Get("players", 0, players))
		NextRace.NumPlayers = players;
	const char *layout = 0;
	if (datArgParser::Get("layout", 0, &layout))
		NextRace.SetLayout(layout);
	else if (players == 1)
		NextRace.Layout = mcRaceConfig::LAYOUT_SINGLE;
	else if (players == 2)
		NextRace.Layout = mcRaceConfig::LAYOUT_TOPANDBOTTOM;
	else if (players > 2)
		NextRace.Layout = mcRaceConfig::LAYOUT_QUAD;
	// The number of views does not matter any more: the PC version has one.
	int views = 0;
	datArgParser::Get("numviews", 0, views);
	for (int i = 0; i < mcRaceConfig::MaxPlayers; i++) {
		if (i < 1)
			NextRace.Players[i].View = i;
		else
			NextRace.Players[i].View = -1;
		if (i < 1)
			NextRace.Players[i].Unknown18 = NextRace.Players[i].Unknown20 = i;
		else
			NextRace.Players[i].Unknown18 = NextRace.Players[i].Unknown20 = -1;
		NextRace.Players[i].Controller = i;
	}
	NextRace.Layout = players > 1 ? mcRaceConfig::LAYOUT_TOPANDBOTTOM : mcRaceConfig::LAYOUT_SINGLE;
	NextRace.NumViews = players > 1 ? 1 : players;

	const char *car = 0;
	if (datArgParser::Get("carname1", 0, &car))
		NextRace.Players[0].SetCar(car);
	else if (datArgParser::Get("car1", 0, &car))
		NextRace.Players[0].SetCar(car);
	else if (datArgParser::Get("car", 0, &car))
		NextRace.Players[0].SetCar(car);
	if (datArgParser::Get("carname2", 0, &car))
		NextRace.Players[1].SetCar(car);
	else if (datArgParser::Get("car2", 0, &car))
		NextRace.Players[1].SetCar(car);
	else if (datArgParser::Get("car", 0, &car))
		NextRace.Players[1].SetCar(car);
	if (datArgParser::Get("carname3", 0, &car))
		NextRace.Players[2].SetCar(car);
	else if (datArgParser::Get("car3", 0, &car))
		NextRace.Players[2].SetCar(car);
	else if (datArgParser::Get("car", 0, &car))
		NextRace.Players[2].SetCar(car);
	if (datArgParser::Get("carname4", 0, &car))
		NextRace.Players[3].SetCar(car);
	else if (datArgParser::Get("car4", 0, &car))
		NextRace.Players[3].SetCar(car);
	else if (datArgParser::Get("car", 0, &car))
		NextRace.Players[3].SetCar(car);

	if (datArgParser::Get("autoprogress"))
		AutoProgress = true;
	if (datArgParser::Get("cyclegamefe"))
		CycleGameFrontEnd = true;
	StartRace();
}

// 0x0053A7E0
void mcConfig::InitHeap(const char *path, int heapSize, bool setRes, bool hierarchical, bool addExtension)
{
	datArgParser::SaveToArchive(Args);
	::InitHeap(path, heapSize, setRes, hierarchical, addExtension);
}

// 0x0053A800
void mcConfig::ShutdownHeap()
{
	::ShutdownHeap();
}

// 0x0053A810
void mcConfig::Begin(const char *archive)
{
	Displayf("ARGS: %s", Args);
	datArgParser::RestoreFromArchive(Args);
	if (datArgParser::Get("nosmallocator")) {
		Displayf("Disabling smallocator");
		memMemoryAllocator::GetCurrent()->DisableSmallocator();
	}
	InitArchives(archive);
	TextureFolder = "texture_x";
	ModelFolder = "xmod";
	gfxCreateFont();
	if (datArgParser::Get("memorylog"))
		FUN_005c3560(6);
}

// 0x0053A8A0
void mcConfig::End()
{
	gfxReleaseFont();
	datArgParser::SaveToArchive(Args);
	datArgParser::Kill();
	ShutdownArchives();
}

// 0x0053A8C0
void mcConfig::SetArgs(const char *args)
{
	datArgParser::SaveToArchive(Args);
	strcpy(Args, args);
	if (datRegress::IsActive()) {
		strcat(Args, " ");
		strcat(Args, datRegress::GetArgs());
	}
	datArgParser::Kill();
	datArgParser::RestoreFromArchive(Args);
}

// 0x0053A900
unsigned int GetFreeMemory()
{
	return memMemoryAllocator::GetCurrent()->GetAvailable();
}

// 0x0053A910
mcGameStateBase::~mcGameStateBase()
{
}

// 0x0053A920
void mcGameStateBase::Destroy()
{
	delete GameStateOwner;
	GameStateOwner = 0;
	GAMESTATE = 0;
}

// 0x0053A950
mcGameStateBase::mcGameStateBase()
{
	State = STATE_NONE;
	SimulationPaused = false;
	PausedLocally = false;
	StepReplay = false;
	Unknown0B = false;
}

// 0x0053A990
void mcRaceConfig::SetTOD(const char *name)
{
	for (int i = 0; i < NUM_TIMES_OF_DAY; i++) {
		if (!stricmp(TimeOfDayNames[i], name)) {
			TimeOfDay = i;
			return;
		}
	}
	Quitf("mcData: Unknown TOD!");
}

// 0x0053A9E0
void mcRaceConfig::SetRaceType(const char *name)
{
	for (int i = 0; i < NUM_RACE_TYPES; i++) {
		if (!stricmp(RaceTypeNames[i], name)) {
			RaceType = i;
			return;
		}
	}
	Quitf("mcData: Unknown Race Type!");
}

// 0x0053AA30
void mcRaceConfig::SetWeather(const char *name)
{
	for (int i = 0; i < NUM_WEATHERS; i++) {
		if (!stricmp(WeatherNames[i], name)) {
			Weather = i;
			return;
		}
	}
	Quitf("mcData: Unknown Weather!");
}

// 0x0053AA80
void mcRaceConfig::SetCity(const char *name)
{
	for (int i = 0; i < NUM_CITY_NAMES; i++) {
		if (!stricmp(CityNames[i], name)) {
			City = i;
			return;
		}
	}
	Quitf("mcData: Unknown cityname!");
}

// 0x0053AAD0
void mcRaceConfig::SetWeaponMode(const char *name)
{
	for (int i = 0; i < 4; i++) {
		if (!stricmp(WeaponModeNames[i], name)) {
			WeaponMode = i;
			return;
		}
	}
	Quitf("mcData: Unknown WeaponMode!");
}

// 0x0053AB20
void mcRaceConfig::SetTeamMode(const char *name)
{
	for (int i = 0; i < 4; i++) {
		if (!stricmp(TeamModeNames[i], name)) {
			Teams = i;
			return;
		}
	}
	Quitf("mcData: Unknown MultiplayerTeamMode!");
}

// 0x0053AB70
void mcRaceConfig::SetHookman(int index, int hookman, int cruiseRace, int followRace)
{
	Hookmen[index] = hookman;
	CruiseRaces[index] = cruiseRace;
	FollowRaces[index] = followRace;
}

// 0x0053ABA0
void mcRaceConfig::SetLayout(const char *name)
{
	for (int i = 0; i < 4; i++) {
		if (!stricmp(LayoutNames[i], name)) {
			Layout = i;
			return;
		}
	}
	Quitf("mcData: Unknown Layout!");
}

// 0x0053ABF0
void mcRaceConfig::SetHood(const char *name, bool open)
{
	for (int i = 0; i < CityData[City].NumHoods; i++) {
		if (!stricmp(CityData[City].HoodNames[i], name)) {
			Hoods[i] = open;
			return;
		}
	}
	Quitf("Couldn't find hood %s", name);
}

// 0x0053AC70
void mcRaceConfig::SetRaceName(const char *name)
{
	strcpy(RaceName, name);
}

// 0x0053AC90
void mcRaceConfig::FUN_0053ac90(int index, int car)
{
	OpponentCars[index] = car;
}

// 0x0053ACB0
int mcRaceConfig::FUN_0053acb0(int index)
{
	return OpponentCars[index];
}

// 0x0053ACC0
void mcRaceConfig::SetLoadingScreen(const char *name)
{
	strcpy(LoadingScreen, name);
}

// 0x0053ACE0
void mcRaceConfig::SetMovieName(const char *name)
{
	strcpy(MovieName, name);
}

// 0x0053AD00
void mcRaceConfig::AdjustViews()
{
	int views = 0;
	for (int i = 0; i < NumPlayers; i++) {
		if (Players[i].View >= 0)
			views++;
	}
	if (views != NumViews) {
		Warningf("Adjusting mcRaceConfig::mNumViews to %d", views);
		NumViews = views;
	}
	if (Layout == LAYOUT_SINGLE && NumViews > 1) {
		Warningf("changing layout to TOPANDBOTTOM");
		Layout = LAYOUT_TOPANDBOTTOM;
	} else if (NumViews > 2 && Layout != LAYOUT_QUAD) {
		Warningf("changing layout to QUAD");
		Layout = LAYOUT_QUAD;
	}
}

// 0x0053AD80
void mcRaceConfig::Print()
{
	Displayf("\nCity=%s  TOD=%s  Weather=%s", CityNames[City], TimeOfDayNames[TimeOfDay], WeatherNames[Weather]);
	Displayf("  RaceName=%s  RaceType=%s  TeamMode=%s  WeaponMode=%s", RaceType == TYPE_HOOKMEN ? "(invalid)" : RaceName[0] ? RaceName : "(none)",
		RaceTypeNames[RaceType], TeamModeNames[Teams], WeaponModeNames[WeaponMode]);
	Displayf("  Traffic=%d  Peds=%d  Cops=%s  Layout=%s", AmbientDensity, PedestrianDensity, CopNames[Cops], LayoutNames[Layout]);
	Displayf("  Props %s, Traffic %s, AI %s, Peds %s, CPVs %s, Resources %s", Unknown161 ? "on" : "off", Unknown162 ? "on" : "off",
		Unknown163 ? "on" : "off", Unknown164 ? "on" : "off", UseCpvs ? "on" : "off", UseResources ? "on" : "off");
	for (int i = 0; i < NumPlayers; i++) {
		Displayf("  Player #%d: %s  Palette: %d  Team: %s  Controller: %d  Local Controller: %d  View: %d", i + 1, CarNames[Players[i].Car],
			Players[i].Paint, Players[i].Team == 0 ? "undecided" : Players[i].Team == 1 ? "red" : "blue", Players[i].Controller,
			Players[i].Unknown18, Players[i].View);
	}
	Displayf(" ");
}

// 0x0053AF30
mcRaceConfig::mcRaceConfig()
{
	int i;
	City = CITY_NONE;
	TimeOfDay = 1;
	Weather = 0;
	AmbientDensity = 4;
	PedestrianDensity = 4;
	Cops = 1;
	RaceType = TYPE_ROAM;
	WeaponMode = WEAPONS_NONE;
	Unknown038 = 255;
	NumPlayers = 1;
	NumViews = 1;
	Unknown158 = false;
	MaxOpponents = 100;
	Layout = LAYOUT_SINGLE;
	for (i = 0; i < MaxHoods; i++)
		Hoods[i] = true;
	for (i = 0; i < MaxOpponentCars; i++)
		OpponentCars[i] = mcRaceInfo::ANY_CAR;
	Unknown161 = true;
	Unknown162 = true;
	Unknown163 = true;
	Unknown164 = true;
	UseCpvs = true;
	RaceName[0] = 0;
	Unknown159 = false;
	Unknown15C = -1;
	Unknown160 = false;
	UseResources = false;
	Unknown167 = false;
	Unknown168 = false;
	FlythroughScreenShot = false;
	MovieName[0] = 0;
	Unknown3C0 = false;
	Unknown3C1 = false;
}

// 0x0053B020
bool mcRaceConfig::Load(datBaseTokenizer &tokenizer)
{
	char buffer[128];
	tokenizer.MatchIToken("city");
	tokenizer.GetToken(buffer, sizeof(buffer));
	SetCity(buffer);
	tokenizer.MatchIToken("time");
	tokenizer.GetToken(buffer, sizeof(buffer));
	SetTOD(buffer);
	tokenizer.MatchIToken("weather");
	tokenizer.GetToken(buffer, sizeof(buffer));
	SetWeather(buffer);
	tokenizer.MatchIToken("racetype");
	tokenizer.GetToken(buffer, sizeof(buffer));
	SetRaceType(buffer);
	// The files still have these, but nothing uses them.
	if (tokenizer.CheckIToken("AmbientDensity"))
		tokenizer.GetFloat();
	if (tokenizer.CheckIToken("PedDensity"))
		tokenizer.GetFloat();
	if (tokenizer.CheckIToken("ForcedCar"))
		tokenizer.GetToken(buffer, sizeof(buffer));
	Unknown038 = 255;
	Unknown039 = false;
	if (IsDropRace())
		WeaponMode = WEAPONS_PLAYER;
	Cops = 1;
	return true;
}

// 0x0053B160
void mcRaceConfig::SetRace(int city, int race)
{
	City = city;
	mcRaceInfo &info = CityData[city].RaceInfo[race];
	SetRaceName(CityData[city].RaceNames[race]);
	TimeOfDay = info.TimeOfDay;
	Weather = info.Weather;
	RaceType = info.Type;
	Unknown038 = 255;
	Unknown039 = false;
	if (IsDropRace())
		WeaponMode = WEAPONS_PLAYER;
	Cops = 1;
}

// 0x0053B1E0
void mcRaceConfig::ChooseLoadingScreen()
{
	char name[80];
	LocalRandom.SetSeed(datTimeManager::GetFrameCount());
	int index = LocalRandom.irand() % 7;
	if (City == CITY_LA)
		formatf(name, sizeof(name), "ui_loadscreen_la_0%d", index);
	else if (City == CITY_PARIS)
		formatf(name, sizeof(name), "ui_loadscreen_paris_0%d", index);
	else
		formatf(name, sizeof(name), "ui_loadscreen_tokyo_0%d", index);
	NextRace.SetLoadingScreen(name);
}

// 0x0053B260
bool mcRaceConfig::LoadRaceInfo()
{
	const char *name = RaceName;
	if (name && strlen(name)) {
		char folder[256];
		formatf(folder, sizeof(folder), "tune/race/%s", CityNames[City]);
		Stream *stream = ASSETP->Open(folder, name, "rinf", true, true);
		if (stream) {
			datAsciiTokenizer tokenizer;
			tokenizer.Init(name, stream);
			bool result = Load(tokenizer);
			stream->Close();
			return result;
		}
		Errorf("mcRaceConfig:LoadRaceInfo - race file not found '%s'", name);
	}
	return false;
}
