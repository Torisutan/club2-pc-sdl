// The file name is const.cpp and the class name mcCityData is in the messages of the exe. The other names are ours. Only what other files use is declared.
#ifndef MCGAME_CONST_H
#define MCGAME_CONST_H

class datBaseTokenizer;

// How many names the tables have.
enum { NUM_CITY_NAMES = 14, NUM_CARS = 32, NUM_WEATHERS = 3, NUM_TIMES_OF_DAY = 3, NUM_RACE_TYPES = 14 };

// The cars, in the order of CarNames.
enum {
	CAR_ESCORT,
	CAR_CBR929 = 6,
	CAR_VIPER = 9,
	CAR_PUMA,
	CAR_DUCATI = 15,
	CAR_911 = 18,
	CAR_LEXUS,
	CAR_YAMAHA = 24,
	CAR_SLF450X = 28,
	CAR_COP_LA,
	CAR_COP_PARIS,
	CAR_COP_TOKYO
};

// One race of a city, as the lists have it. Our name.
struct mcRaceInfo {
	enum { ANY_CAR = 33 };

	int Type;                                            // +0x00
	float AmbientDensity;                                // +0x04, a part of what fits on a road
	float PedestrianDensity;                             // +0x08
	char Unknown0C;
	signed char Weather;                                 // +0x0D
	signed char TimeOfDay;                               // +0x0E
	char Unknown0F;
	int Unknown10[3];
	int Car;                                             // +0x1C, ANY_CAR if the player may choose
};

// Some of the races, by their numbers. Our name.
struct mcRaceList {
	enum { MaxRaces = 15 };

	const char *Description;                             // +0x00, "no_description" or 0
	int NumRaces;                                        // +0x04
	int CruiseRace;                                      // +0x08, the one of TYPE_CRUISE, or -1
	int Races[MaxRaces];                                 // +0x0C
	int FollowRaces[MaxRaces];                           // +0x48, the race of TYPE_FOLLOW that leads to each of them, or -1
};

// What the game knows about a city.
class mcCityData {
public:
	enum { MaxRaces = 60, MaxHookmen = 11, MaxHoods = 16 };

	int LookupHookmanRace(int hookman, const char *name);
	bool LookupRace(const char *name, int &race);
	unsigned char LookupHood(const char *name);          // 255 if there is none
	void LoadRaces(datBaseTokenizer &tokenizer, datBaseTokenizer &info, bool hasInfo);	// 0x0053D750
	void LoadMovieData(datBaseTokenizer &tokenizer);

	const char *Name;                                    // +0x0000
	const char *LocaleName;                              // +0x0004, of the file with the races
	int NumHoods;                                        // +0x0008, the parts of the city
	const char *HoodNames[MaxHoods];                     // +0x000C
	int NumRaces;                                        // +0x004C
	char *RaceNames[MaxRaces];                           // +0x0050
	mcRaceInfo RaceInfo[MaxRaces];                       // +0x0140
	int NumHookmen;                                      // +0x08C0
	char *HookmanNames[MaxHookmen];                      // +0x08C4
	mcRaceList HookmanRaces[MaxHookmen];                 // +0x08F0
	mcRaceList Arcade;                                   // +0x0E9C, the first one is used at the start of the career, a guess
	mcRaceList OtherRaces;                               // +0x0F20, a guess
	// The movies that belong to the career, or 0.
	char *MovieBeforeCity;                         // +0x0FA4
	char *MoviesBeforeRace[MaxRaces];              // +0x0FA8
	char *MoviesAfterRace[MaxRaces];               // +0x1098
	char *OtherMoviesAfterRace[MaxRaces];          // +0x1188, if the next hookman does not cruise
};

extern mcCityData CityData[];

// Reads the lists of races, cars and opponents of one city or of all.
void LoadCityData(const char *locale, bool warn);
void LoadAllCityData();

// What kind of car a number stands for, by the table of the names (CarNames). Each city has its cars.
bool IsCopCar(int car);                                  // 0x0053D630, 29 to 31
bool IsBike(int car);                                    // 0x0053D650
bool IsLACar(int car);                                   // 0x0053D670, 0 to 9
bool IsParisCar(int car);                                // 0x0053D690, 10 to 18
bool IsTokyoCar(int car);                                // 0x0053D6B0, 19 to 28

#endif
