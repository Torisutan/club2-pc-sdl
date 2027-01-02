// The file name is in the exe, next to its allocation.
#include "mcgame/progressmanager.h"

#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"


mcProgressManager *PROGRESSMGR;

// 0x0053BAC0
mcProgressManager::~mcProgressManager()
{
}

// 0x0053BAE0
void mcProgressManager::Destroy()
{
	delete PROGRESSMGR;
	PROGRESSMGR = 0;
}

// 0x0053BB00
mcProgressData &mcProgressManager::GetData(bool)
{
	return Data;
}

// 0x0053BB10
void mcProgressManager::ForgetRace()
{
	State = STATE_NONE;
	City = mcRaceConfig::CITY_NONE;
	Race = -1;
	Changed = false;
}

// 0x0053BB30
void mcProgressManager::Disable()
{
	State = STATE_DISABLED;
	HookmanWasBeaten = false;
	Warningf("Progress manager is disabled from now on.");
}

// 0x0053BB50
void mcProgressManager::ResetState()
{
	State = STATE_NONE;
	HookmanWasBeaten = false;
}

// 0x0053BB60
void mcProgressManager::StartCity(int city)
{
	Data.City = city;
	Data.NextCity = city;
	Data.Hookman = mcProgressData::NO_HOOKMAN;
	for (int i = 0; i < mcProgressData::MaxHookmen; i++)
		Data.RacesWon[i] = 0;
	Changed = true;
}

// 0x0053BB90
void mcProgressManager::RestartCareer(bool finished)
{
	StartCity(mcRaceConfig::CITY_LA);
	if (Data.TimesFinished < 255)
		Data.TimesFinished++;
	for (int i = 0; i < mcProgressData::NUM_CITIES; i++)
		Data.BeatenHookmen[i] = 0;
	Changed = true;
	State = finished ? STATE_FINISHED : STATE_FRONTEND;
}

// 0x0053BBD0
bool mcProgressManager::IsRaceBeaten(int city, int race)
{
	if (State == STATE_DISABLED)
		return false;
	if (city >= mcProgressData::NUM_CITIES)
		return false;
	return (Data.BeatenRaces[city] & (unsigned long long)1 << race) != 0;
}

// 0x0053BC30
bool mcProgressManager::IsBeatable(int type)
{
	return type != mcRaceConfig::TYPE_ROAM && type != mcRaceConfig::TYPE_HOOKMEN && type != mcRaceConfig::TYPE_CRUISE &&
		type != mcRaceConfig::TYPE_CTF && type != mcRaceConfig::TYPE_DETONATE;
}

// 0x0053BC60
bool mcProgressManager::IsBeatableRace(int city, int race)
{
	return IsBeatable(CityData[city].RaceInfo[race].Type);
}

// 0x0053BC90
bool mcProgressManager::IsProgressType(int type)
{
	return IsBeatable(type);
}

// 0x0053BCA0
bool mcProgressManager::IsProgressRace(int city, int race)
{
	return IsProgressType(CityData[city].RaceInfo[race].Type);
}

// 0x0053BCD0
int mcProgressManager::GetNumRaces()
{
	int count = 0;
	for (int city = 0; city < mcProgressData::NUM_CITIES; city++) {
		int numRaces = CityData[city].NumRaces;
		for (int race = 0; race < numRaces; race++)
			if (IsProgressRace(city, race))
				count++;
	}
	return count;
}

// 0x0053BD20
bool mcProgressManager::IsHookmanBeaten(int city, int hookman, bool thisCareer)
{
	if (State == STATE_DISABLED)
		return false;
	if (city >= mcProgressData::NUM_CITIES)
		return false;
	return (Data.BeatenHookmen[city] & 1 << hookman) || (!thisCareer && Data.TimesFinished > 0);
}

// 0x0053BD70
void mcProgressManager::SetHookmanBeaten(int city, int hookman)
{
	unsigned short beaten = Data.BeatenHookmen[city];
	Data.BeatenHookmen[city] |= (unsigned long long)1 << hookman;
	if (Data.BeatenHookmen[city] != beaten) {
		if (Data.Hookman == hookman)
			Data.Hookman = mcProgressData::NO_HOOKMAN;
		Changed = true;
	}
}

// 0x0053BDC0
void mcProgressManager::SetRace(int city, int race)
{
	if (State != STATE_DISABLED) {
		City = city;
		Race = race;
		State = STATE_SINGLE_RACE;
	}
}

// 0x0053BDE0
void mcProgressManager::PostRequest()
{
	switch (State) {
	case STATE_ROAM:
	case STATE_HOOKMAN_RACE:
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESTART);
		break;
	case STATE_MOVIE_BEFORE_RACE:
	case STATE_MOVIE_AFTER_RACE:
	case STATE_MOVIE_BEFORE_CITY:
	case STATE_FINISHED:
		GAMESTATE->Post(mcGameStateBase::REQUEST_MOVIE);
		break;
	case STATE_FRONTEND:
		GAMESTATE->Post(mcGameStateBase::REQUEST_FRONTEND);
		break;
	}
}

// 0x0053BE40
void mcProgressManager::SetupHookmanRace(int city, int hookman, int number)
{
	int race = CityData[city].HookmanRaces[hookman].Races[number];
	NextRace.SetRace(city, race);
	int car = CityData[city].RaceInfo[race].Car;
	if (car != mcRaceInfo::ANY_CAR)
		NextRace.Players[0].Car = car;
	else
		NextRace.Players[0].Car = NextRace.Players[0].PaintedCar;
	Displayf("rC loaded: %d", NextRace.RaceType);
	NextRace.SetLoadingScreen("");
	City = city;
	Race = race;
	State = STATE_HOOKMAN_RACE;
	if (Data.Hookman != (unsigned char)hookman) {
		Data.Hookman = (unsigned char)hookman;
		Changed = true;
	}
}

// 0x0053BEF0
void mcProgressManager::SetupRoam(int city)
{
	int count = 0;
	bool canCruise = true;
	int hookman = -1;
	NextRace.City = city;
	NextRace.RaceType = mcRaceConfig::TYPE_HOOKMEN;
	NextRace.SetRaceName("");
	NextRace.TimeOfDay = 1;
	NextRace.Weather = 0;
	NextRace.Players[0].Car = NextRace.Players[0].PaintedCar;
	City = city;
	for (int i = 0; i < CityData[city].NumHookmen; i++) {
		if (!IsHookmanBeaten(city, i, true) && Progress.IsHookmanUnlocked(city, i) == true) {
			Displayf("mcProgressManager - hookman '%s' unlocked", CityData[city].HookmanNames[i]);
			mcRaceList &races = CityData[city].HookmanRaces[i];
			if (races.CruiseRace < 0 && races.FollowRaces[Data.RacesWon[i]] < 0) {
				canCruise = false;
				hookman = i;
			}
			NextRace.SetHookman(count, i, races.CruiseRace, races.FollowRaces[Data.RacesWon[i]]);
			count++;
		}
	}
	if (count == 0) {
		State = STATE_MOVIE_AFTER_RACE;
		SetupNextCareerRace();
	} else if (!canCruise) {
		// He is not to be found in the streets.
		Data.Hookman = (unsigned char)hookman;
		Changed = true;
		State = STATE_HOOKMAN_RACE;
		SetupNextCareerRace();
	} else {
		NextRace.NumHookmen = count;
		Race = -1;
		State = STATE_ROAM;
		if (NextRace.NumHookmen == 1 && NextRace.City == mcRaceConfig::CITY_LA && NextRace.Hookmen[0] == 0 &&
			NextRace.CruiseRaces[0] == -1 && NextRace.FollowRaces[0] >= 0)
			NextRace.SetLoadingScreen("moses_first_follow_ls");
		else if (NextRace.City == mcRaceConfig::CITY_LA)
			NextRace.SetLoadingScreen("lamauro_Arcade_Cruise_ls");
		else if (NextRace.City == mcRaceConfig::CITY_PARIS)
			NextRace.SetLoadingScreen("paris_Arcade_Cruise_ls");
		else if (NextRace.City == mcRaceConfig::CITY_TOKYO)
			NextRace.SetLoadingScreen("tokyoarcade_Arcade_Cruise_ls");
		else
			NextRace.SetLoadingScreen("");
	}
}

// 0x0053C110
void mcProgressManager::WinHookmanRace()
{
	mcRaceList &races = CityData[Data.City].HookmanRaces[Data.Hookman];
	Data.RacesWon[Data.Hookman]++;
	Changed = true;
	if (Data.RacesWon[Data.Hookman] >= races.NumRaces) {
		SetHookmanBeaten(Data.City, Data.Hookman);
		HookmanWasBeaten = true;
	} else {
		HookmanWasBeaten = false;
	}
}

// 0x0053C160
void mcProgressManager::SelectHookman(unsigned char index)
{
	if (State != STATE_DISABLED) {
		Data.Hookman = (unsigned char)CurrentRace.Hookmen[index];
		Changed = true;
		Race = CityData[Data.City].HookmanRaces[Data.Hookman].FollowRaces[Data.RacesWon[Data.Hookman]];
	}
}

// 0x0053C1B0
void mcProgressManager::ForgetHookman()
{
	if (State != STATE_DISABLED) {
		Data.Hookman = mcProgressData::NO_HOOKMAN;
		Changed = true;
		Race = -1;
	}
}

// 0x0053C1D0
bool mcProgressManager::GetHookman(unsigned char &hookman)
{
	if (State == STATE_HOOKMAN_RACE) {
		hookman = Data.Hookman;
		return true;
	}
	return false;
}

// The first city with a hookman who can be raced, or CITY_NONE.
// 0x0053C1F0
int mcProgressManager::FindNextCity()
{
	for (int city = 0; city < mcProgressData::NUM_CITIES; city++)
		for (int hookman = 0; hookman < CityData[city].NumHookmen; hookman++)
			if (!IsHookmanBeaten(city, hookman, true) && Progress.IsHookmanUnlocked(city, hookman) == true)
				return city;
	Displayf("Yes, that's the end my friend. Now go back to work. (Or is it just a nasty bug?)");
	return mcRaceConfig::CITY_NONE;
}

// 0x0053C270
int mcProgressManager::GetTimesFinished()
{
	return Data.TimesFinished;
}

// 0x0053C280
static bool NoMovies()
{
	return datArgParser::Get("nomovies") ? true : false;
}

// 0x0053C2A0
int mcProgressData::CountBeatenRaces()
{
	int count = 0;
	for (int city = 0; city < NUM_CITIES; city++)
		for (int race = 0; race < 64; race++)
			if (BeatenRaces[city] & (unsigned long long)1 << race && PROGRESSMGR->IsProgressRace(city, race))
				count++;
	return count;
}

// 0x0053C340
void mcProgressManager::Reset()
{
	State = STATE_NONE;
	City = mcRaceConfig::CITY_NONE;
	Race = -1;
	HookmanWasBeaten = false;
	for (int city = 0; city < mcProgressData::NUM_CITIES; city++) {
		Data.BeatenRaces[city] = 0;
		Data.BeatenHookmen[city] = 0;
	}
	Data.TimesFinished = 0;
	StartCity(mcRaceConfig::CITY_LA);
	Changed = false;
}

// 0x0053C390
void mcProgressManager::MarkRaceAsBeaten(int city, int race)
{
	unsigned long long beaten = Data.BeatenRaces[city];
	if (IsBeatableRace(city, race)) {
		Data.BeatenRaces[city] |= (unsigned long long)1 << race;
		int follow;
		if (mcConfig::FindFollowRace(city, race, follow))
			Data.BeatenRaces[city] |= (unsigned long long)1 << follow;
		if (Data.BeatenRaces[city] != beaten)
			Changed = true;
	} else {
		Quitf("mcProgressManager::MarkRaceAsBeaten was called for a race that is considered unbeatable: cityidx: %d, raxeidx: %d", city, race);
	}
}

// 0x0053C450
bool mcProgressManager::SetupMovieBeforeRace()
{
	if (NoMovies())
		return false;
	int race = CityData[Data.City].HookmanRaces[Data.Hookman].Races[Data.RacesWon[Data.Hookman]];
	if (CityData[Data.City].MoviesBeforeRace[race] && State != STATE_MOVIE_BEFORE_RACE) {
		NextRace.SetMovieName(CityData[Data.City].MoviesBeforeRace[race]);
		NextRace.SetLoadingScreen("");
		NextRace.SetRaceName("");
		State = STATE_MOVIE_BEFORE_RACE;
		return true;
	}
	return false;
}

// 0x0053C4E0
bool mcProgressManager::SetupMovieAfterRace()
{
	int race = Race;
	if (NoMovies() || race == -1 || State == STATE_MOVIE_AFTER_RACE)
		return false;
	bool other = false;
	if (Data.Hookman == mcProgressData::NO_HOOKMAN) {
		bool canCruise = true;
		int city = Data.City;
		for (int i = 0; i < CityData[city].NumHookmen; i++)
			if (!IsHookmanBeaten(city, i, true) && Progress.IsHookmanUnlocked(city, i) == true && CityData[city].HookmanRaces[i].CruiseRace < 0)
				canCruise = false;
		other = !canCruise;
	}
	const char *movie = other ? CityData[Data.City].OtherMoviesAfterRace[race] : 0;
	if (!movie)
		movie = CityData[Data.City].MoviesAfterRace[race];
	if (!movie)
		return false;
	NextRace.SetMovieName(movie);
	NextRace.SetLoadingScreen("");
	NextRace.SetRaceName("");
	State = STATE_MOVIE_AFTER_RACE;
	return true;
}

// 0x0053C610
bool mcProgressManager::SetupMovieBeforeCity()
{
	int city = Data.City;
	if (!NoMovies()) {
		const char *movie = CityData[city].MovieBeforeCity;
		if (movie) {
			int numHookmen = CityData[city].NumHookmen;
			for (int i = 0; i < numHookmen; i++)
				if (IsHookmanBeaten(city, i, true))
					return false;
			NextRace.SetMovieName(movie);
			NextRace.SetLoadingScreen("");
			NextRace.SetRaceName("");
			State = STATE_MOVIE_BEFORE_CITY;
			return true;
		}
	}
	return false;
}

// 0x0053C6A0
mcProgressManager::mcProgressManager() : State(STATE_NONE), Changed(false)
{
	Progress.Load(this, "tune/unlockingrules.csv");
	Reset();
	Disable();
}

// 0x0053C6E0
mcProgressManager *mcProgressManager::Create()
{
	PROGRESSMGR = NEW mcProgressManager;
	return PROGRESSMGR;
}

// 0x0053C710
void mcProgressManager::SetupNextCareerRace()
{
	if (State == STATE_DISABLED)
		return;
	HookmanWasBeaten = false;
	switch (State) {
	case STATE_NONE: {
		// The race that was left, if the player has already found the hookman.
		bool hasRace = false;
		if (Data.Hookman != mcProgressData::NO_HOOKMAN) {
			int racesWon = Data.RacesWon[Data.Hookman];
			if (racesWon != 0 || (CityData[Data.City].HookmanRaces[Data.Hookman].FollowRaces[racesWon] >= 0 &&
				IsRaceBeaten(Data.City, CityData[Data.City].HookmanRaces[Data.Hookman].FollowRaces[racesWon])))
				hasRace = true;
		}
		if (hasRace) {
			if (!SetupMovieBeforeRace())
				SetupHookmanRace(Data.City, Data.Hookman, Data.RacesWon[Data.Hookman]);
		} else {
			bool first = true;
			for (int i = 0; i < CityData[Data.City].NumHookmen; i++)
				if (Data.RacesWon[i] > 0 || IsHookmanBeaten(Data.City, i, true))
					first = false;
			if (!first || !SetupMovieBeforeCity())
				SetupRoam(Data.City);
		}
		break;
	}
	case STATE_HOOKMAN_RACE:
		if (!SetupMovieBeforeRace())
			SetupHookmanRace(Data.City, Data.Hookman, Data.RacesWon[Data.Hookman]);
		break;
	case STATE_MOVIE_BEFORE_RACE:
		SetupHookmanRace(Data.City, Data.Hookman, Data.RacesWon[Data.Hookman]);
		break;
	case STATE_ROAM:
	case STATE_MOVIE_BEFORE_CITY:
		SetupRoam(Data.City);
		break;
	case STATE_MOVIE_AFTER_RACE:
		SetupNextCity();
		break;
	case STATE_FINISHED:
		State = STATE_FRONTEND;
		break;
	default:
		Quitf("mcProgressManager::SetupNextCareerRace(): Not a valid career game state for this function: %d", State);
	}
}

// 0x0053C870
void mcProgressManager::SetupNextCity()
{
	int city = FindNextCity();
	if (city == mcRaceConfig::CITY_NONE) {
		RestartCareer(false);
		return;
	}
	if (city != Data.City) {
		StartCity(city);
		if (SetupMovieBeforeCity())
			return;
		State = STATE_ROAM;
	} else if (Data.Hookman == mcProgressData::NO_HOOKMAN || IsHookmanBeaten(Data.City, Data.Hookman, true)) {
		State = STATE_ROAM;
	} else {
		State = STATE_HOOKMAN_RACE;
	}
	SetupNextCareerRace();
}

// 0x0053C8E0
void mcProgressManager::ReportRaceResult(int result)
{
	if (State == STATE_DISABLED)
		return;
	if (result == RESULT_QUIT) {
		if (State == STATE_ROAM) {
			Data.Hookman = mcProgressData::NO_HOOKMAN;
			Changed = true;
		}
		State = STATE_NONE;
		return;
	}
	if (result == RESULT_WON && State != STATE_NONE) {
		if (Race != -1 && CurrentRace.NumPlayers == 1 && CurrentRace.City < mcProgressData::NUM_CITIES &&
			IsBeatableRace(CurrentRace.City, Race))
			MarkRaceAsBeaten(CurrentRace.City, Race);
	}
	switch (State) {
	case STATE_NONE:
	case STATE_SINGLE_RACE:
		break;
	case STATE_ROAM:
		if (result == RESULT_WON)
			SetupNextCity();
		else
			SetupNextCareerRace();
		break;
	case STATE_HOOKMAN_RACE:
		switch (result) {
		case RESULT_WON:
			WinHookmanRace();
			Data.NextCity = FindNextCity();
			if (Data.NextCity == mcRaceConfig::CITY_NONE)
				Data.NextCity = mcRaceConfig::CITY_LA;
			if (Data.NextCity != Data.City)
				Changed = true;
			if (SetupMovieAfterRace()) {
				if (FindNextCity() == mcRaceConfig::CITY_NONE)
					RestartCareer(true);
			} else {
				SetupNextCity();
			}
			break;
		case RESULT_LEFT_HOOKMAN:
			State = STATE_ROAM;
			Data.Hookman = mcProgressData::NO_HOOKMAN;
			Changed = true;
			SetupNextCareerRace();
			break;
		}
		break;
	default:
		Quitf("mcProgressManager::ReportRaceResult: the gamestate (%d) is not valid for calling this function", State);
	}
}

// LINK merged what follows with functions of other files.
// 0x005D82A0
int mcProgressManager::GetCity()
{
	return City;
}

// 0x004B2AD0
int mcProgressManager::GetRace()
{
	return Race;
}
