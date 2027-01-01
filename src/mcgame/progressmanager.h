// mcProgressManager, SetupNextCareerRace, ReportRaceResult and MarkRaceAsBeaten are in the messages of the exe, the file name is
// progressmanager.c. The other names are ours.
#ifndef MCGAME_PROGRESSMANAGER_H
#define MCGAME_PROGRESSMANAGER_H

#include "data/base.h"
#include "mcgame/unlocking.h"

// What a save game holds.
struct mcProgressData {
	enum { NUM_CITIES = 3, MaxHookmen = 11, NO_HOOKMAN = 0xFF };

	int CountBeatenRaces();                              // in all cities, those that count for the progress

	int City;                                            // +0x00
	unsigned char RacesWon[MaxHookmen];                  // +0x04, against each hookman of the city
	unsigned char Hookman;                               // +0x0F, the player is racing against him
	unsigned char TimesFinished;                         // +0x10, how often the career was finished
	int NextCity;                                        // +0x14
	unsigned __int64 BeatenRaces[NUM_CITIES];            // +0x18, a bit for each race
	unsigned short BeatenHookmen[NUM_CITIES];            // +0x30, in this career, a bit for each
};

class mcProgressManager : public datBase {
public:
	mcProgressManager();
	virtual ~mcProgressManager();

	static mcProgressManager *Create();
	static void Destroy();

	enum { RESULT_WON, RESULT_LOST, RESULT_LEFT_HOOKMAN, RESULT_QUIT };	// our names

	// What the career does now. SetupNextCareerRace goes on from there. Our names.
	enum {
		STATE_NONE,
		STATE_DISABLED,
		STATE_SINGLE_RACE,
		STATE_ROAM,                                      // looking for a hookman
		STATE_HOOKMAN_RACE,
		STATE_MOVIE_BEFORE_RACE,
		STATE_MOVIE_AFTER_RACE,
		STATE_MOVIE_BEFORE_CITY,
		STATE_FRONTEND,
		STATE_FINISHED
	};

	void ReportRaceResult(int result);                   // 0x0053C8E0
	void SetupNextCareerRace();
	void PostRequest();                                  // tells the game state what comes next
	void SelectHookman(unsigned char index);             // the next race is the one against him, a number of CurrentRace
	void ForgetHookman();
	void SetRace(int city, int race);                    // 0x0053BDC0, the next one
	bool GetHookman(unsigned char &hookman);             // false if there is none to race against
	bool IsHookmanBeaten(int city, int hookman, bool thisCareer);
	bool IsRaceBeaten(int city, int race);               // 0x0053BBD0
	int GetNumRaces();                                   // how many races there are in all cities to count for the progress
	int GetTimesFinished();
	bool IsProgressRace(int city, int race);

	mcProgressData &GetData(bool);                       // 0x0053BB00
	void ForgetRace();
	void ResetState();
	void Reset();                                        // 0x0053C340

	int GetCity();                                       // 0x005D82A0, merged by LINK with others
	int GetRace();                                       // 0x004B2AD0, the same

	int State;                                           // +0x04
	int City;                                            // +0x08, of the race that was set up last
	int Race;                                            // +0x0C, or -1
	bool HookmanWasBeaten;                               // +0x10, by the last race
	mcProgressData Data;                                 // +0x18
	bool Changed;                                        // +0x50, since the last save
	mcUnlocking Progress;                                // +0x54

private:
	void Disable();
	void StartCity(int city);
	void RestartCareer(bool finished);
	bool IsBeatable(int type);
	bool IsBeatableRace(int city, int race);
	bool IsProgressType(int type);
	void SetHookmanBeaten(int city, int hookman);
	void SetupHookmanRace(int city, int hookman, int race);
	void SetupRoam(int city);
	void WinHookmanRace();
	int FindNextCity();
	void MarkRaceAsBeaten(int city, int race);
	void SetupNextCity();
	bool SetupMovieBeforeRace();
	bool SetupMovieAfterRace();
	bool SetupMovieBeforeCity();
};

extern mcProgressManager *PROGRESSMGR;

#endif
