// The file name is racectf.c. The names are ours.
#ifndef MCGAME_RACECTF_H
#define MCGAME_RACECTF_H

#include "mcgame/racebase.h"
#include "vector/vector3.h"

class mcCar;
class mcRacer;
struct txtStringData;

// Capture the flag, type 10.
class mcRaceCTF : public mcRaceBase {
public:
	mcRaceCTF();
	virtual ~mcRaceCTF();

	virtual void Reset();
	virtual void Start();
	virtual void Unknown14();
	virtual void Unknown18();
	virtual void KillPlayer(int player);
	virtual bool Load(datBaseTokenizer &tokenizer, mcRaceBase *parent);
	virtual void DrawPickUps(int player);
	virtual void SwapFlag(int from, int to);
	virtual void PostLoad();
	virtual bool GetArrowTarget(int player, Vector3 &position);
	virtual void Unknown98(bool quiet);
	virtual int GetNumDrops();
	virtual int UnknownAC();                             // the team that has the flag
	virtual void DrawNames(int player);

	void ShowResult();                                   // tells the players who has won

	bool IsTeamRace() const { return TeamRace; }
	mcRacer *GetCarrier() const { return Carrier; }

	// The net manager calls these for its messages.
	int ChooseRoute();
	void SetRoute(int route);
	bool PickUpFlag(int player, bool refused);
	void ReturnFlag(int player, float holdTime);         // holdTime is not used
	void DropFlag(int player, const Vector3 &position);  // player: less than 0 for nobody
	void SwapFlagLocal(int from, int to, float holdTime);

private:
	enum { MESSAGE_PICKUP, MESSAGE_RETURN, MESSAGE_DROP, MESSAGE_SWAP, NumMessages };

	struct Route {
		Vector3 Flag;
		Vector3 Goal;
	};

	void Finish();
	void PlaceOnGround(Vector3 &position);
	int FindWinners(bool stopCars);                      // returns how many there are
	void ShowMessage(int racer, int message);
	void ResetFlag();

	static const char *const MessageNames[2][NumMessages];
	static const int MessageSplashes[2][NumMessages];

	bool TeamRace;                                       // +0x10E8
	bool Finished;                                       // +0x10E9
public:
	bool FlagVisible;                                    // +0x10EA, no car has it
private:
	float ResetTime;                                     // +0x10EC, until the flag goes to another place if nobody picks it up
	float LastCarDelay;                                  // +0x10F0, until LastCar can have the flag again
	float HoldTime;                                      // +0x10F4, how long the car has had the flag
	mcCar *LastCar;                                      // +0x10F8, that has just lost the flag
	mcRacer *LastCarrier;                                // +0x10FC, who has just dropped it
public:
	Vector3 FlagPosition;                                // +0x1100
private:
	mcRacer *Carrier;                                    // +0x110C, who has the flag
	int CarrierTeam;                                     // +0x1110
	Route *CurrentRoute;                                 // +0x1114
public:
	Vector3 GoalPosition;                                // +0x1118
private:
	float FlagRadius;                                    // +0x1124
	float Height;                                        // +0x1128, how far above a car can be
	float GoalRadius;                                    // +0x112C
	int RouteRacer;                                      // +0x1130, the next route is not close to this racer
	int RouteIndex;                                      // +0x1134
	float MinRouteDist2;                                 // +0x1138
	int NumRoutes;                                       // +0x113C
	Route *Routes;                                       // +0x1140
	int NumDrops;                                        // +0x1144, to win, or 0
	float NearestDist;                                   // +0x1148, from the flag to the closest two opponents
	int NearestOpponent;                                 // +0x114C, or -1
	float SecondDist;                                    // +0x1150
	int SecondOpponent;                                  // +0x1154
	bool WaitForNet;                                     // +0x1158, for the answer to a message about the flag
	bool WaitForPickup;                                  // +0x1159, the same for the pickup
	mcCheckpointMarker *Markers;                         // +0x115C, one for each route
	bool *Unknown1160;                                   // +0x1160, the same, only cleared
	txtStringData *Messages[2][NumMessages];             // +0x1164, for the player and for the others
	int Unknown1184;
};

#endif
