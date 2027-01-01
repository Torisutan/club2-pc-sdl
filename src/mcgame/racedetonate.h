// The file name is racedetonate.cpp. The class name and ResetCarsLocal are in a message of the exe, the other names are ours.
#ifndef MCGAME_RACEDETONATE_H
#define MCGAME_RACEDETONATE_H

#include "mcgame/racebase.h"
#include "vector/matrix34.h"
#include "vector/vector3.h"

class mcRacer;
struct txtStringData;

// Detonate, type 11: bring the bomb to its goal before the car explodes.
class mcRaceDetonate : public mcRaceBase {
public:
	mcRaceDetonate();
	virtual ~mcRaceDetonate();

	virtual void Reset();
	virtual void Start();
	virtual void Unknown14();
	virtual void Unknown18();
	virtual void KillPlayer(int player);
	virtual bool Load(datBaseTokenizer &tokenizer, mcRaceBase *parent);
	virtual void DrawPickUps(int player);
	virtual void PostLoad();
	virtual bool GetArrowTarget(int player, Vector3 &position);
	virtual void Unknown98(bool quiet);
	virtual int GetNumDrops();
	virtual int UnknownAC();                             // the team that has the bomb
	virtual void DrawNames(int player);

	void ShowResult();                                   // tells the players who has won

	// The net manager calls these for its messages.
	int ChooseRoute(Vector3 &position);                  // position is not used
	void SetRoute(int route);
	bool IsTeamRace() const { return TeamRace; }
	mcRacer *GetCarrier() const { return Carrier; }
	void ResetCarsLocal();
	bool PickUpBomb(int player, bool refused);
	void ReturnBomb(int player, float holdTime, bool delivered);	// player: less than 0 for nobody. holdTime is not used.

private:
	enum { MESSAGE_PICKUP, MESSAGE_RETURN, MESSAGE_DESTROYED, NumMessages };

	struct Route {
		Vector3 Bomb;
		Vector3 Goal;
	};

	void DrawDamage();                                   // a bar over the car with the bomb
	void EndRound(int player, bool destroyed);
	void Finish();
	int FindWinners();                                   // returns how many there are
	void ShowMessage(int racer, int message);
	void ResetBomb();
	void StartRound();

	static const char *const MessageNames[2][NumMessages];
	static const int MessageSplashes[2][NumMessages];

	bool TeamRace;                                       // +0x10E8
	bool Finished;                                       // +0x10E9
public:
	bool BombVisible;                                    // +0x10EA, no car has it
private:
	float HoldTime;                                      // +0x10EC, how long the car has had the bomb
	float RoundDelay;                                    // +0x10F0, until the next bomb
	Matrix34 *ResetMatrices;                             // +0x10F4, for each racer
public:
	Vector3 BombPosition;                                // +0x10F8
private:
	mcRacer *Carrier;                                    // +0x1104, who has the bomb
	mcRacer *LastCarrier;                                // +0x1108
	int CarrierTeam;                                     // +0x110C
	Route *CurrentRoute;                                 // +0x1110
public:
	Vector3 GoalPosition;                                // +0x1114
private:
	float BombRadius;                                    // +0x1120
	float Height;                                        // +0x1124, how far above a car can be
	float GoalRadius;                                    // +0x1128
	int RouteRacer;                                      // +0x112C, the next route is not close to this racer
	int RouteIndex;                                      // +0x1130
	float MinRouteDist2;                                 // +0x1134
	int NumRoutes;                                       // +0x1138
	Route *Routes;                                       // +0x113C
	int NumDrops;                                        // +0x1140, to win, or 0
	bool WaitForNet;                                     // +0x1144, for the answer to a message about the bomb
	bool WaitForPickup;                                  // +0x1145, the same for the pickup
	mcCheckpointMarker *Markers;                         // +0x1148, one for each route
	bool *Unknown114C;                                   // +0x114C, the same, only cleared
	txtStringData *Messages[2][NumMessages];             // +0x1150, for the player and for the others
};

#endif
