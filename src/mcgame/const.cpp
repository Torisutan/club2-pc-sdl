// The file name is in the exe, next to its allocations.
#include "mcgame/const.h"

#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "mcgame/mcdata.h"


// #line gives an allocation its original line number, which the exe holds.

// The names that the files and the command line use, in the order of the numbers.
const char *GameModeNames[] = { "cruise", "arcade", "adventure", "frontend", "raceeditor" }; // 0x00663160
// 0x00663174
const char *CityNames[] = {
	"losangeles", "paris", "tokyo", "qualcomm", "test2", "testphysics", "stunt1", "stunt2", "stunt3", "arena1", "arena2",
	"arena3", "bangertest", "no_city"
};
// 0x006631B0
const char *LogoNames[] = {
	"act", "aem", "american_products", "area51", "autometer", "compcams", "edelbrock", "enkei", "intrax", "jepistons",
	"powertone", "stillen", "tenzo", "weld", "zex", "baurtwell"
};
// 0x006631F0
const char *CarNames[] = {
	"vp_escort", "vp_civica", "vp_jetta", "vp_integraa", "vp_gto", "vp_s2000", "vp_cbr929a", "vp_civicb", "vp_rx7",
	"vp_viper", "vp_puma", "vp_cosworth", "vp_m5", "vp_elise", "vp_golfa", "vp_ducati", "vp_clio", "vp_vanquish", "vp_911",
	"vp_lexus", "vp_nissanz", "vp_mr2", "vp_supraa", "vp_lancer", "vp_yamaha", "vp_suprab", "vp_skylinea", "vp_saleen",
	"vp_slf450x", "vp_cop_l", "vp_pariscop", "vp_tokyocop"
};
const char *TimeOfDayNames[] = { "dawn", "midnight", "dusk" }; // 0x00663270
const char *WeatherNames[] = { "clear", "cloudy", "rainy" }; // 0x0066327C
const char *CopNames[] = { "no", "yes" };                // 0x006632B0
const char *TeamModeNames[] = { "melee", "cooperative", "opposing_balanced", "opposing_unbalanced" }; // 0x006632E0
const char *WeaponModeNames[] = { "none", "player", "instant", "smash" }; // 0x006632F0
// 0x00663300
const char *RaceTypeNames[] = {
	"roam", "find_hook", "hookman_cruise", "follow", "cp_unordered", "cp_unordered_time_local", "cp_unordered_time_global",
	"cp_ordered", "cp_ordered_time_local", "cp_ordered_time_global", "capture_the_flag", "bomb_tag", "lose_the_cops",
	"destroy"
};
const char *LayoutNames[] = { "single", "side-by-side", "top-and-bottom", "quad" }; // 0x00663338
const char *ResolutionNames[] = { "640x480", "640x448", "512x448", "640x576", "720x576", "720x480", "640x480p", "720x480p", "1280x720p", "1920x1080i" }; // 0x00663370

// Until the files are read a city has one race and one hookman. The races start with the car ANY_CAR; the one of qualcomm has the number four
// members too early, as in the exe.
// 0x006633B0
mcCityData CityData[] = {
	{ "losangeles", "losangeles", 12,
		{ "l_santamonica", "l_lax", "l_industrial", "l_i10", "l_i105", "l_i101", "l_i05", "l_hollywood", "l_hills", "l_ghetto",
			"l_downtown", "l_beverlyhills" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "paris", "paris", 6,
		{ "p_river", "p_rb", "p_mont", "p_lb", "p_fwy", "p_champ" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "tokyo", "tokyo", 6,
		{ "t_wharf", "t_shinjuku", "t_shibuya", "t_imperialpalace", "t_ginza", "t_asakusa" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "qualcomm", "qualcomm", 1,
		{ "q_std" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "test2", "test2", 4,
		{ "test2_west", "test2_south", "test2_north", "test2_east" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "testphysics", "testphysics", 1,
		{ "testphysics_terrain" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "stunt1", "stunt1", 3,
		{ "stunt1_hood01", "stunt1_hood02", "stunt1_fwy" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "stunt2", "stunt2", 0,
		{ "stunt2_hood01", "stunt2_hood02", "stunt2_fwy" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "stunt3", "stunt3", 0,
		{ "stunt3_hood01", "stunt3_hood02", "stunt3_fwy" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "arena1", "arena1", 1,
		{ "arena1_terrain" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "arena2", "arena2", 1,
		{ "arena2_terrain" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "arena3", "arena3", 1,
		{ "arena3_terrain" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "bangertest", "bangertest", 1,
		{ "bangertest_terrain" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } },
	{ "no_city", "no_city", 1,
		{ "no_city_terrain" },
		1, { "locale_not_loaded" }, { { 0, 0.0f, 0.0f, 0, 0, 0, 0, { 0, 0, 0 }, mcRaceInfo::ANY_CAR } },
		1, { "locale_not_loaded" }, { { "no_description", 1, -1 } } }
};

// 0x0053CB60
int mcCityData::LookupHookmanRace(int hookman, const char *name)
{
	for (int i = 0; i < HookmanRaces[hookman].NumRaces; i++)
		if (stricmp(RaceNames[HookmanRaces[hookman].Races[i]], name) == 0)
			return i;
	Quitf("mcCityData::LookupHookmanRace - failed to find '%s' in hookman %d", name, hookman);
	return -1;
}

// 0x0053CBE0
bool mcCityData::LookupRace(const char *name, int &race)
{
	for (race = 0; race < NumRaces; race++)
		if (stricmp(RaceNames[race], name) == 0)
			return true;
	return false;
}

// The road network names the hood of every road, so the last one found is tried first.
// 0x0053CC40
unsigned char mcCityData::LookupHood(const char *name)
{
	static unsigned char Last;
	if (strcmp(name, HoodNames[Last % NumHoods]) == 0)
		return Last;
	for (unsigned char i = 0; i < NumHoods; i++)
		if (strcmp(name, HoodNames[i]) == 0) {
			Last = i;
			return i;
		}
	return 255;
}

// 0x0053CD00
unsigned char mcConfig::LookupHood(int city, const char *name)
{
	return CityData[city].LookupHood(name);
}

// 0x0053CD20
void mcCityData::LoadMovieData(datBaseTokenizer &tokenizer)
{
	MovieBeforeCity = 0;
	for (int i = 0; i < MaxRaces; i++) {
		MoviesBeforeRace[i] = 0;
		MoviesAfterRace[i] = 0;
		OtherMoviesAfterRace[i] = 0;
	}
	tokenizer.MatchIToken("movies");
	tokenizer.MatchToken("{");
	int numMovies = tokenizer.MatchIInt("nummovies");
	for (int movie = 0; movie < numMovies; movie++) {
		char token[128];
		tokenizer.GetToken(token, sizeof(token));
		if (stricmp("pre_city", token) == 0) {
			tokenizer.GetToken(token, sizeof(token));
#line 685
			MovieBeforeCity = NEW char[strlen(token) + 1];
			strcpy(MovieBeforeCity, token);
		} else if (stricmp("pre_race", token) == 0) {
			tokenizer.GetToken(token, sizeof(token));
			int race;
			LookupRace(token, race);
			tokenizer.GetToken(token, sizeof(token));
#line 698
			MoviesBeforeRace[race] = NEW char[strlen(token) + 1];
			strcpy(MoviesBeforeRace[race], token);
		} else if (stricmp("post_race", token) == 0) {
			tokenizer.GetToken(token, sizeof(token));
			int race;
			LookupRace(token, race);
			tokenizer.GetToken(token, sizeof(token));
#line 711
			MoviesAfterRace[race] = NEW char[strlen(token) + 1];
			strcpy(MoviesAfterRace[race], token);
		} else if (stricmp("alt_post_race", token) == 0) {
			tokenizer.GetToken(token, sizeof(token));
			int race;
			LookupRace(token, race);
			tokenizer.GetToken(token, sizeof(token));
#line 724
			OtherMoviesAfterRace[race] = NEW char[strlen(token) + 1];
			strcpy(OtherMoviesAfterRace[race], token);
		} else {
			Quitf("mcCityData::LoadMovieData: Unhandled token: %s, bailing out to avoid ambigous fatal error later on", token);
		}
	}
	tokenizer.MatchToken("}");
}

// 0x0053CFE0
int mcConfig::LookupCity(const char *name)
{
	for (int i = 0; i < NUM_CITY_NAMES; i++)
		if (stricmp(CityNames[i], name) == 0)
			return i;
	Quitf("mcConfig::LookupCity() failed - %s", name);
	return 0;
}

// 0x0053D030
int mcConfig::LookupCar(const char *name)
{
	for (int i = 0; i < NUM_CARS; i++)
		if (stricmp(CarNames[i], name) == 0)
			return i;
	Quitf("mcConfig::LookupCar() failed - %s", name);
	return 0;
}

// 0x0053D080
int mcConfig::LookupWeather(const char *name)
{
	for (int i = 0; i < NUM_WEATHERS; i++)
		if (stricmp(WeatherNames[i], name) == 0)
			return i;
	Quitf("mcConfig::LookupWeather() failed");
	return 0;
}

// 0x0053D0D0
int mcConfig::LookupTOD(const char *name)
{
	for (int i = 0; i < NUM_TIMES_OF_DAY; i++)
		if (stricmp(TimeOfDayNames[i], name) == 0)
			return i;
	Quitf("mcConfig::LookupTOD() failed");
	return 0;
}

// 0x0053D120
int mcConfig::LookupRaceType(const char *name)
{
	for (int i = 0; i < NUM_RACE_TYPES; i++)
		if (stricmp(RaceTypeNames[i], name) == 0)
			return i;
	Quitf("mcConfig::LookupRaceType() failed");
	return 0;
}

// 0x0053D170
bool mcConfig::FindRace(const char *name, int &city, int &race)
{
	for (int i = 0; i < NUM_CITY_NAMES; i++)
		if (CityData[i].LookupRace(name, race)) {
			city = i;
			return true;
		}
	return false;
}

// 0x0053D1C0
bool mcConfig::LookupRace(int city, const char *name, int &race)
{
	for (race = 0; race < CityData[city].NumRaces; race++)
		if (stricmp(CityData[city].RaceNames[race], name) == 0)
			return true;
	return false;
}

// 0x0053D230
bool mcConfig::LookupHookman(int city, const char *name, int &hookman)
{
	for (hookman = 0; hookman < CityData[city].NumHookmen; hookman++)
		if (stricmp(CityData[city].HookmanNames[hookman], name) == 0)
			return true;
	return false;
}

// 0x0053D2A0
bool mcConfig::FindHookman(int city, int race, int &hookman)
{
	for (hookman = 0; hookman < CityData[city].NumHookmen; hookman++) {
		mcRaceList &races = CityData[city].HookmanRaces[hookman];
		if (races.CruiseRace == race)
			return true;
		for (int i = 0; i < races.NumRaces; i++)
			if (races.Races[i] == race || (races.FollowRaces[i] >= 0 && races.FollowRaces[i] == race))
				return true;
	}
	return false;
}

// 0x0053D330
bool mcConfig::FindArcadeRace(int city, int race, int &index)
{
	for (index = 0; index < CityData[city].Arcade.NumRaces; index++)
		if (race == CityData[city].Arcade.Races[index])
			return true;
	return false;
}

// 0x0053D390
bool mcConfig::FindOtherRace(int city, int race, int &index)
{
	for (index = 0; index < CityData[city].OtherRaces.NumRaces; index++)
		if (race == CityData[city].OtherRaces.Races[index])
			return true;
	return false;
}

// 0x0053D3F0
bool mcConfig::FindFollowRace(int city, int race, int &follow)
{
	int hookman;
	if (!FindHookman(city, race, hookman))
		return false;
	mcRaceList &races = CityData[city].HookmanRaces[hookman];
	for (int i = 0; i < races.NumRaces; i++)
		if (races.Races[i] == race) {
			if (races.FollowRaces[i] < 0)
				return false;
			follow = races.FollowRaces[i];
			return true;
		}
	return false;
}

// 0x0053D460
float PercentToFraction(float percent)
{
	if (percent >= 0.0f && percent < 100.0f)
		return percent * 0.01f;
	return 1.0f;
}

// 0x0053D4A0
float GetAmbientDensity(int density)
{
	switch (density) {
	case 0:
		return 0.0f;
	case 1:
		return 0.01f;
	case 2:
		return 0.02f;
	case 3:
		return 0.04f;
	}
	return -1.0f;
}

// 0x0053D4F0
int GetAmbientSetting(int city, float density)
{
	if (density > 0.1f)
		Errorf("Traffic density is unusually high (%f)", density);
	if (density < 0.0f)
		return 4;
	if (density < 0.009999f)
		return 0;
	if (density < 0.019999f)
		return 1;
	if (density < 0.039999f)
		return 2;
	return 3;
}

// 0x0053D580
float GetPedestrianDensity(int density)
{
	switch (density) {
	case 0:
		return 0.0f;
	case 1:
		return 0.05f;
	case 2:
		return 0.1f;
	case 3:
		return 0.2f;
	}
	return -1.0f;
}

// 0x0053D5D0
int GetPedestrianSetting(int city, float density)
{
	if (density < 0.0f)
		return 4;
	if (density == 0.0f)
		return 0;
	if (density < 0.1f)
		return 1;
	if (density < 0.2f)
		return 2;
	return 3;
}

// 0x0053D630
bool IsCopCar(int car)
{
	if (car >= CAR_COP_LA && car <= CAR_COP_TOKYO)
		return true;
	return false;
}

// 0x0053D650
bool IsBike(int car)
{
	if (car == CAR_CBR929 || car == CAR_DUCATI || car == CAR_YAMAHA)
		return true;
	return false;
}

// 0x0053D670
bool IsLACar(int car)
{
	return car >= CAR_ESCORT && car <= CAR_VIPER;
}

// 0x0053D690
bool IsParisCar(int car)
{
	return car >= CAR_PUMA && car <= CAR_911;
}

// 0x0053D6B0
bool IsTokyoCar(int car)
{
	return car >= CAR_LEXUS && car <= CAR_SLF450X;
}

// 0x0053D6D0
bool IsCheckpointRace(int type)
{
	if (type >= mcRaceConfig::TYPE_UNORDERED && type <= mcRaceConfig::TYPE_ORDERED_TIME_GLOBAL)
		return true;
	return false;
}

// 0x0053D6F0
bool IsOrderedRace(int type)
{
	if (type >= mcRaceConfig::TYPE_ORDERED && type <= mcRaceConfig::TYPE_ORDERED_TIME_GLOBAL)
		return true;
	return false;
}

// 0x0053D710
bool IsUnorderedRace(int type)
{
	if (type >= mcRaceConfig::TYPE_UNORDERED && type <= mcRaceConfig::TYPE_UNORDERED_TIME_GLOBAL)
		return true;
	return false;
}

// 0x0053D730
bool IsDropRace(int type)
{
	if (type >= mcRaceConfig::TYPE_CTF && type <= mcRaceConfig::TYPE_DETONATE)
		return true;
	return false;
}

// Races against a hookman, then those of the two other modes, stand in the file as if each group had a hookman.
// 0x0053D750
void mcCityData::LoadRaces(datBaseTokenizer &tokenizer, datBaseTokenizer &info, bool hasInfo)
{
	NumRaces = 0;
	NumHookmen = tokenizer.MatchIInt("numhookmen");
	int hookman = 0;
	for (int group = 0, race = 0; group < NumHookmen; group++) {
		tokenizer.MatchIToken("hookman");
		tokenizer.MatchToken("{");
		HookmanRaces[hookman].Description = 0;
		HookmanRaces[hookman].NumRaces = 0;
		HookmanRaces[hookman].CruiseRace = -1;
		tokenizer.MatchIToken("name");
		char token[128];
		tokenizer.GetToken(token, sizeof(token));
		bool isArcade = stricmp("arcade", token) == 0;
		bool isBattle = stricmp("battle_modes", token) == 0;
		bool isHookman = !isArcade && !isBattle;
		if (isHookman) {
#line 519
			char *name = NEW char[strlen(token) + 1];
			strcpy(name, token);
			HookmanNames[hookman] = name;
		}
		int numRaces = tokenizer.MatchIInt("numraces");
		NumRaces += numRaces;
		int number = 0;
		for (int i = 0; i < numRaces; i++) {
			tokenizer.GetToken(token, sizeof(token));
			RaceInfo[race].Type = mcConfig::LookupRaceType(token);
			tokenizer.GetToken(token, sizeof(token));
#line 538
			char *name = NEW char[strlen(token) + 1];
			strcpy(name, token);
			RaceNames[race] = name;
			RaceInfo[race].Weather = 0;
			RaceInfo[race].TimeOfDay = 1;
			RaceInfo[race].AmbientDensity = 0.01f;
			RaceInfo[race].PedestrianDensity = 0.1f;
			RaceInfo[race].Unknown0C = 0;
			RaceInfo[race].Unknown0F = 0;
			if (RaceInfo[race].Type == mcRaceConfig::TYPE_CRUISE) {
				if (isHookman)
					HookmanRaces[hookman].CruiseRace = race;
			} else if (RaceInfo[race].Type == mcRaceConfig::TYPE_FOLLOW) {
				// The name of the race that it leads to.
				tokenizer.GetToken(token, sizeof(token));
				if (isHookman)
					HookmanRaces[hookman].FollowRaces[LookupHookmanRace(hookman, token)] = race;
			} else if (isHookman) {
				HookmanRaces[hookman].Races[number] = race;
				HookmanRaces[hookman].FollowRaces[number] = -1;
				HookmanRaces[hookman].NumRaces++;
				number++;
			} else if (isArcade) {
				Arcade.Races[i] = race;
				Arcade.FollowRaces[i] = -1;
				Arcade.NumRaces++;
			} else {
				OtherRaces.Races[i] = race;
				OtherRaces.FollowRaces[i] = -1;
				OtherRaces.NumRaces++;
			}
			if (hasInfo && RaceInfo[race].Type != mcRaceConfig::TYPE_FOLLOW) {
				char value[128];
				info.GetToken(value, sizeof(value));
				info.MatchToken("{");
				info.GetToken(value, sizeof(value));
				RaceInfo[race].TimeOfDay = mcConfig::LookupTOD(value);
				info.GetToken(value, sizeof(value));
				RaceInfo[race].Weather = mcConfig::LookupWeather(value);
				info.GetToken(value, sizeof(value));
				if (info.CheckIToken("AmbientDensity:", false)) {
					info.GetToken(value, sizeof(value));
					float density = PercentToFraction(info.GetFloat());
					RaceInfo[race].AmbientDensity = density;
					info.GetToken(value, sizeof(value));
					RaceInfo[race].PedestrianDensity = info.GetFloat();
				}
				if (info.CheckIToken("ForcedVehicle:")) {
					info.GetToken(value, sizeof(value));
					RaceInfo[race].Car = mcConfig::LookupCar(value);
				} else {
					RaceInfo[race].Car = mcRaceInfo::ANY_CAR;
				}
				info.MatchToken("}");
			}
			race++;
		}
		if (isHookman)
			hookman++;
		tokenizer.MatchToken("}");
	}
	NumHookmen = hookman;
}

// 0x0053DC60
bool mcConfig::FindHookmanByName(const char *name, int &city, int &hookman)
{
	for (int i = 0; i < NUM_CITY_NAMES; i++)
		if (LookupHookman(i, name, hookman)) {
			city = i;
			return true;
		}
	return false;
}

// 0x0053DCA0
bool IsCareerCar(int car)
{
	return !IsCopCar(car) && car != CAR_SLF450X;
}

// Reads the races of the city that the file names.
// 0x0053DCC0
void LoadCityRaces(datBaseTokenizer &tokenizer, datBaseTokenizer &info, bool hasInfo)
{
	tokenizer.MatchIToken("city");
	char name[128];
	tokenizer.GetToken(name, sizeof(name));
	bool found = false;
	for (int i = 0; i < NUM_CITY_NAMES; i++) {
		if (found)
			break;
		if (stricmp(name, CityNames[i]) == 0) {
			CityData[i].LoadRaces(tokenizer, info, hasInfo);
			CityData[i].LoadMovieData(tokenizer);
			found = true;
		}
	}
}

// 0x0053DD60
void LoadCityData(const char *locale, bool warn)
{
	Stream *infoStream = 0;
	bool hasInfo = false;
	Stream *stream = ASSETP->Open("tune/race", locale, "loc", false, true);
	if (!stream) {
		if (warn)
			Warningf("LoadCityData - locale file not found '%s'", locale);
		return;
	}
	if (ASSETP->Exists("tune/race", locale, "locinf")) {
		infoStream = ASSETP->Open("tune/race", locale, "locinf", false, true);
		if (infoStream)
			hasInfo = true;
	}
	datAsciiTokenizer tokenizer;
	tokenizer.Init(locale, stream);
	datAsciiTokenizer info;
	if (hasInfo)
		info.Init("theInfo", infoStream);
	LoadCityRaces(tokenizer, info, hasInfo);
	stream->Close();
	if (hasInfo)
		infoStream->Close();
}

// 0x0053DE90
void LoadAllCityData()
{
	for (int i = 0; i < NUM_CITY_NAMES; i++)
		LoadCityData(CityData[i].LocaleName, false);
}
