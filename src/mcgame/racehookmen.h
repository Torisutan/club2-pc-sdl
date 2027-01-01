// The file name is racehookmen.cpp. The names are ours.
#ifndef MCGAME_RACEHOOKMEN_H
#define MCGAME_RACEHOOKMEN_H

#include "mcgame/raceroam.h"

class aiOpponent;
struct txtStringData;

// The city with the hookmen in it, type 1. Each of them brings up to two races: one with the way that he drives around on, and one in which the player
// has to follow him. NumOpponents is the number of hookmen here.
class mcRaceHookmen : public mcRaceBase {
public:
	mcRaceHookmen(int count);
	virtual ~mcRaceHookmen();

	virtual void Shutdown();
	virtual void Reset();
	virtual void Unknown14();
	virtual void Unknown18();
	virtual void UpdateTriggers();
	virtual void DrawTriggers();
	virtual void ResetTriggers();
	virtual void DrawPickUps(int player);
	virtual void SetupTraffic();
	virtual void SetupPeds();
	virtual bool UpdateFlythrough();
	virtual bool StartFlythrough();
	virtual int Unknown78();
	virtual void PostLoad();
	virtual bool GetArrowTarget(int player, Vector3 &position);

	bool LoadFollowRace(int hookman, const char *city, const char *name);
	bool LoadCruiseRace(int hookman, const char *city, const char *name);
	void CopyOpponents();                                // from the races of the hookmen to this one

	bool IsFollowShown() const { return FollowShown; }

	bool NoCruiseRaces;                                  // +0x10E8, none was loaded
	bool NoFollowRaces;                                  // +0x10E9

private:
	enum {
		MESSAGE_FOLLOW,                                  // with the name of the hookman
		MESSAGE_LOST,                                    // the same
		MESSAGE_CATCH_UP,
		MESSAGE_COUNTDOWN,                               // the number of seconds that are left
		MESSAGE_KEEP_UP,
		MESSAGE_FLASH_LIGHTS,                            // with the name of the button
		NumMessages
	};

	void Allocate();
	void ShowMessage(int player, aiOpponent *opponent, int message);
	void FollowCompleted();

	static const char *const MessageNames[NumMessages];
	static const char *const BreakinNames[];             // for each city

	float LostTime;                                      // +0x10EC, until the player is put back, 0 for none
	bool FollowShown;                                    // +0x10F0
	int Countdown;                                       // +0x10F4, the seconds on the screen, 0 for none
	float FlashLightsTime;                               // +0x10F8, until the player is told to do so
	int Unknown10FC;
	mcRaceRoam *CruiseRaces;                             // +0x1100, one for each hookman
	aiPathGraph **CruiseRoutes;                          // +0x1104
	mcRaceRoam *FollowRaces;                             // +0x1108
	aiPathGraph **FollowRoutes;                          // +0x110C
	txtStringData *Messages[NumMessages];                // +0x1110
};

#endif
