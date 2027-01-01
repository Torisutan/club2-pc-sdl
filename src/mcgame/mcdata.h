// The class name mcRaceConfig and its member NumViews are in the messages of the exe. The file name follows the messages
// "mcData: ...". The name mcGameState and the meaning of the states are from OpenMC2, src/mcGameState.hpp (GPL-3.0). The other
// names are ours.
#ifndef MCGAME_MCDATA_H
#define MCGAME_MCDATA_H

#include <wchar.h>
#include "data/base.h"

class datBaseTokenizer;

// What to race, and where.
class mcRaceConfig {
public:
	enum { CITY_LA, CITY_PARIS, CITY_TOKYO, CITY_NONE = 13 };
	enum { WEATHER_RAIN = 2 };
	enum { MaxPlayers = 8, MaxHookmen = 11, MaxHoods = 16, MaxOpponentCars = 11 };
	enum { WEAPONS_NONE, WEAPONS_PLAYER };
	enum { LAYOUT_SINGLE, LAYOUT_SIDEBYSIDE, LAYOUT_TOPANDBOTTOM, LAYOUT_QUAD };
	// The files call them roam, find_hook, hookman_cruise, follow, cp_unordered, cp_unordered_time_local, cp_unordered_time_global, cp_ordered,
	// cp_ordered_time_local, cp_ordered_time_global, capture_the_flag, bomb_tag, lose_the_cops and destroy.
	enum {
		TYPE_ROAM,
		TYPE_HOOKMEN,
		TYPE_CRUISE,
		TYPE_FOLLOW,
		TYPE_UNORDERED,
		TYPE_UNORDERED_TIME_LOCAL,
		TYPE_UNORDERED_TIME_GLOBAL,
		TYPE_ORDERED,
		TYPE_ORDERED_TIME_LOCAL,
		TYPE_ORDERED_TIME_GLOBAL,
		TYPE_CTF,
		TYPE_DETONATE,
		TYPE_LOSE_COPS,
		TYPE_DESTROY
	};

	struct Player {
		Player();                                    // 0x005406E0

		bool FUN_00540710();                         // Unknown2C
		void SetCar(const char *name);                       // 0x00540720
		void SetCar(int car) { Car = car; PaintedCar = car; }	// a guess
		int GetControllerConfig();                           // 0x00540770
		int GetFeedbackType();                       // 0x00540780, 0 off, 1 on
		int GetMirrorType();                         // 0x005407A0, 0 always, 1 never, 2 not without opponents
		int GetMapRotation();                        // 0x005407B0, 0 if the map around the player turns with the car
		int GetCinematicCamera();                    // 0x00540790, not 0 for mcPlayerCamera::Unknown40
		int GetIconTransparency();                   // 0x005407C0, not 0 to hide the names of the cars behind something, a guess
		int GetSpeedometer();                       // 0x005407D0, not 0 for a speedometer in km/h

		int Car;
		int PaintedCar;                              // +0x04, the car that Paint is for
		int Unknown08;                               // 0
		int Unknown0C;                               // 1
		int Unknown10;                               // 0
		int Controller;                              // +0x14, -1 without one
		int Unknown18;                               // +0x18, less than 0 without a controller
		int View;                                    // +0x1C, less than 0 without one
		int Unknown20;                               // +0x20, the same for the camera and the full screen effects
		unsigned char Paint;                         // +0x24
		int Team;                                    // +0x28, 1 or 2, 0 for the default
		bool Unknown2C;                              // +0x2C, bit 0 of the flags of a player who joins
	};

	mcRaceConfig();                                      // 0x0053AF30

	const char *GetCityName() const;
	const char *GetTimeOfDayName() const;
	const char *GetWeatherName() const;
	int GetNumPlayers() const { return NumPlayers; }
	bool IsDropRace() const { return RaceType == TYPE_CTF || RaceType == TYPE_DETONATE; }
	int GetPlayer() const { return Unknown159 ? Unknown15C : 0; }
	void FUN_0053ac90(int index, int car);               // sets it
	int FUN_0053acb0(int index);                         // the car of an opponent, 33 if the race chooses it
	void SetHookman(int index, int hookman, int cruiseRace, int followRace);	// 0x0053AB70
	// By the names of the files and the command line. Our names, after the messages.
	void SetTOD(const char *name);
	void SetRaceType(const char *name);
	void SetWeather(const char *name);
	void SetCity(const char *name);
	void SetWeaponMode(const char *name);
	void SetTeamMode(const char *name);
	void SetLayout(const char *name);
	void SetHood(const char *name, bool open);
	void SetRace(int city, int race);                    // 0x0053B160
	void SetRaceName(const char *name);                  // 0x0053AC70
	void SetLoadingScreen(const char *name);             // 0x0053ACC0
	void SetMovieName(const char *name);                 // 0x0053ACE0
	void ChooseLoadingScreen();                          // of NextRace
	void AdjustViews();                                  // NumViews and Layout, for the players
	void Print();
	bool Load(datBaseTokenizer &tokenizer);
	bool LoadRaceInfo();                                 // from tune/race

	int City;                                            // +0x000
	int TimeOfDay;                                       // +0x004
	int Weather;                                         // +0x008
	int AmbientDensity;                                  // +0x00C
	int PedestrianDensity;                               // +0x010
	int Cops;                                            // +0x014, not 0 if there are any
	int RaceType;                                        // +0x018
	int WeaponMode;                                      // +0x01C, index of WeaponModeNames: whether there are power-ups
	int Teams;                                           // +0x020, index of TeamModeNames: not 0 for a race between two teams
	int NumDrops;                                        // +0x024, of the flag or the bomb, to win; 0 for no limit
	int TimeLimit;                                       // +0x028, in minutes, for the same races
	bool Unknown02C;                                     // +0x02C
	int AllowedCars;                                     // +0x030, mcFeInternet::CARS_ALL and so on
	int MaxOpponents;                                    // +0x034
	unsigned char Unknown038;                            // +0x038, the index of a race of the race editor, or 255
	bool Unknown039;                                     // +0x039, there is one
	int NumPlayers;                                      // +0x03C
	int NumViews;                                        // +0x040
	int Layout;                                          // +0x044
	bool Hoods[MaxHoods];                                // +0x048, the parts of the city that are open, by -hood and -nohood
	char RaceName[0x80];                                 // +0x058
	char LoadingScreen[0x80];                            // +0x0D8
	bool Unknown158;                                     // +0x158
	bool Unknown159;                                     // +0x159
	int Unknown15C;                                      // +0x15C, a player's number
	bool Unknown160;                                     // +0x160
	bool Unknown161;                                     // +0x161
	bool Unknown162;                                     // +0x162
	bool Unknown163;                                     // +0x163
	bool Unknown164;                                     // +0x164
	bool UseCpvs;                                        // +0x165
	bool UseResources;                                   // +0x166
	bool Unknown167;                                     // +0x167, more items in the pause menu, for tests
	bool Unknown168;                                     // +0x168
	bool FlythroughScreenShot;                           // +0x169, takes one of the start of the race and quits, a guess
	Player Players[MaxPlayers];                          // +0x16C
	int OpponentCars[MaxOpponentCars];                   // +0x2EC, for FUN_0053acb0
	char MovieName[0x20];                                // +0x318
	int NumHookmen;                                      // +0x338
	int Hookmen[MaxHookmen];                             // +0x33C, their numbers in the city
	int CruiseRaces[MaxHookmen];                         // +0x368, two races for each hookman, or -1
	int FollowRaces[MaxHookmen];                         // +0x394
	bool Unknown3C0;                                     // +0x3C0
	bool Unknown3C1;                                     // +0x3C1
};

extern mcRaceConfig NextRace;
extern mcRaceConfig CurrentRace;

enum { MODE_1 = 1, MODE_CAREER = 2, MODE_FRONTEND = 3, MODE_RACE_EDITOR = 4 };
extern int GameMode;

// The settings as a part of what fits on a road; -1 for the one that leaves it to the race. Our names.
float GetAmbientDensity(int density);                    // 0x0053D4A0
float GetPedestrianDensity(int density);                 // 0x0053D580
int GetAmbientSetting(int city, float density);          // 0x0053D4F0, the setting for a part
int GetPedestrianSetting(int city, float density);       // 0x0053D5D0
float PercentToFraction(float percent);                  // 0x0053D460, 1 for 100 and more
bool IsDropRace(int type);                               // 0x0053D730, TYPE_CTF or TYPE_DETONATE

extern int LanguageID;
// Where the game is sold. Named after mcConfig::AutoDetectSku, a name in the exe; only 0 is ever set. The values have our names, after the product codes.
extern bool FromConfigurator;                             // 0x006C2C64, set by -fromconfigurator
extern int Sku;                                           // 0x006C2C58
enum { SKU_USA, SKU_EUROPE1, SKU_EUROPE2, SKU_JAPAN };
// These are open even if the career has not come to them yet. Named after the parameters unlockraces to unlockabilities.
extern bool AllRacesOpen, AllCitiesOpen, AllVehiclesOpen, AllCustomizationOpen, AllAbilitiesOpen;	// 0x006C2C66 to 0x006C2C6A
extern bool DifficultyOpen;                               // 0x006C2C6B, by -unlockinsanity or -unlockdifficulty. Our name.
extern bool AttractMode;
extern bool AutoProgress, CycleGameFrontEnd;              // 0x006C3248 and 0x006C3249, by -autoprogress and -cyclegamefe. Our names.
extern bool DevProps, DevTraffic, DevAI, DevPeds, DevCpvs;	// 0x00663154 to 0x00663158, for Unknown161 to UseCpvs of every race
extern bool KeepConditions;                               // 0x006957AD, the weather and the time of day for the next race, a guess

bool IsCareerCar(int car);                               // 0x0053DCA0, whether it can be chosen in the career, a guess

// These copy settings of the current race to the next one.
void FUN_00539ed0();
void FUN_00539f20();
void FUN_00539f90();

// The free memory of the current heap.
unsigned int GetFreeMemory();

// The screen resolution, such as "640x480". Our name.
const char *GetResolutionName();                         // 0x0053BAB0

extern const char *CityNames[];
extern const char *LogoNames[];                          // 0x006631B0, our name: makers of cars and of parts
extern const char *CarNames[];
extern const char *TimeOfDayNames[];
extern const char *WeatherNames[];
extern const char *RaceTypeNames[];                      // 0x00663300
extern const char *GameModeNames[];                      // 0x00663160, cruise, arcade, adventure, frontend, raceeditor; our name
extern const char *TeamModeNames[];                      // 0x006632E0, melee, cooperative, opposing_balanced, opposing_unbalanced
extern const char *WeaponModeNames[];                    // 0x006632F0, none, player, instant, smash
extern const char *LayoutNames[];                        // 0x00663338, single, side-by-side, top-and-bottom, quad
extern const char *CopNames[];                           // 0x006632B0, no, yes
extern const char *ResolutionNames[];                    // 0x00663370, the modes of the consoles, as in videomode.cpp; our name

inline const char *mcRaceConfig::GetCityName() const { return CityNames[City]; }
inline const char *mcRaceConfig::GetTimeOfDayName() const { return TimeOfDayNames[TimeOfDay]; }
inline const char *mcRaceConfig::GetWeatherName() const { return WeatherNames[Weather]; }

// The settings of the game. Its methods AutoDetectSku and SetMode are named in the exe; these names are ours.
class mcConfig {
public:
	// Replaces the command line and keeps a copy of it.
	static void SetArgs(const char *args);
	// The numbers of what the text files name. LookupCity, LookupCar and LookupRaceType are in the messages of the exe.
	static int LookupCity(const char *name);             // 0x0053CFE0
	static int LookupCar(const char *name);              // 0x0053D030
	static int LookupWeather(const char *name);          // 0x0053D080
	static int LookupTOD(const char *name);              // 0x0053D0D0, the time of day
	static int LookupRaceType(const char *name);         // 0x0053D120
	static bool LookupHookman(int city, const char *name, int &index);	// 0x0053D230
	static unsigned char LookupHood(int city, const char *name);	// 0x0053CD00, the part of the city, our name
	// Any city will do. Our names.
	static bool FindRace(const char *name, int &city, int &race);	// 0x0053D170
	static bool FindHookmanByName(const char *name, int &city, int &hookman);	// 0x0053DC60

	static bool LookupRace(int city, const char *name, int &index);	// 0x0053D1C0, our name
	static bool FindHookman(int city, int race, int &index);	// 0x0053D2A0, whose race it is. Our name.
	// The place of a race in two of the lists of mcCityData. Our names.
	static bool FindArcadeRace(int city, int race, int &index);	// 0x0053D330
	static bool FindOtherRace(int city, int race, int &index);	// 0x0053D390
	static bool FindFollowRace(int city, int race, int &follow);	// 0x0053D3F0, the race of TYPE_FOLLOW that leads to a hookman's race

	static const char *GetProductCode();                 // our name
	static void AutoDetectSku();
	static void SetMode(const char *name);               // sets GameMode
	static void InitArgs();                              // the locked things and the language
	static void OpenAll(bool open);                      // 0x00539FB0, our name
	static bool IsAllOpen();                             // 0x00539FD0, our name
	static void InitRace();                              // the first race, from the command line
	static void InitHeap(const char *path, int heapSize, bool setRes, bool hierarchical, bool addExtension);
	static void ShutdownHeap();
	static void Begin(const char *archive);
	static void End();

	// Makes the next race the current one.
	static void StartRace();

	// For the full screen effects.
	static void CreateRenderTargets();
	static void FreeRenderTargets();
};

// What the game is doing: the part that every module sees. mcGameState has the rest.
class mcGameStateBase : public datBase {
public:
	enum State {
		STATE_NONE,
		STATE_BOOT,
		STATE_GAME,
		STATE_REPLAY,
		STATE_MOVIE,
		STATE_FRONTEND,
		STATE_RACE_EDITOR,
		STATE_CAR_VIEWER,
		STATE_QUIT
	};

	enum Request {
		REQUEST_NONE,
		REQUEST_PAUSE_SIMULATION,
		REQUEST_RESUME_SIMULATION,
		REQUEST_PAUSE_LOCALLY,
		REQUEST_RESUME,
		REQUEST_STEP_REPLAY,
		REQUEST_RESTART,
		REQUEST_START,
		REQUEST_RELOAD_RACE,
		REQUEST_CHANGE_AMBIENTS,
		REQUEST_CHANGE_CONDITIONS,
		REQUEST_RELOAD_CITY,
		REQUEST_CHANGE_CITY,
		REQUEST_REPLAY,
		REQUEST_END_RACE,
		REQUEST_MOVIE,
		REQUEST_END_MOVIE,
		REQUEST_FRONTEND,
		REQUEST_RELOAD_FRONTEND,
		REQUEST_RACE_EDITOR,
		REQUEST_CAR_VIEWER,
		REQUEST_LEAVE_CAR_VIEWER,
		REQUEST_QUIT
	};

	mcGameStateBase();
	virtual ~mcGameStateBase();

	static void Destroy();

	virtual void Post(int request) {}
	virtual void Update() {}
	virtual void Unknown0C() {}
	virtual void EnterState(int state) {}

	bool IsReplay() const { return State == STATE_REPLAY; }

	int State;                                           // +0x04
	bool PausedLocally;                                  // +0x08
	bool SimulationPaused;                               // +0x09
	bool StepReplay;                                     // +0x0A, one more frame
	bool Unknown0B;                                      // +0x0B
};

// The same object: the second one owns it.
extern mcGameStateBase *GAMESTATE;
extern mcGameStateBase *GameStateOwner;

#endif
