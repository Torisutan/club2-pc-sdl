// The file name is manager.cpp. aiOpponentManager and Init are in its messages, and so are aiCopMgr, AddCop and AddRespawnImmuneArea; the other names are ours. Only what other files use is declared.
#ifndef MCAI_MANAGER_H
#define MCAI_MANAGER_H

#include "mcai/opponent.h"

class aiCop;
class aiCopHelicopter;
struct mcAutoCopNode;

class aiOpponentManager {
public:
	aiOpponentManager();
	~aiOpponentManager();

	static aiOpponentManager *Create();
	static void Destroy();

	void Init(bool useResources);
	void Shutdown();
	void Update();
	void Reset();
	bool NeedsGoal(aiOpponent *opponent);                // 0x004A9FF0, always true. Our name.
	void Draw();
	void FUN_004aa000();                                 // calls Virtual14 of what each opponent does

	int GetNumOpponents() const { return NumOpponents; }
	aiOpponent *GetOpponent(int index) { return &Opponents[index]; }

	int NumOpponents;                                    // +0x00
	int NumCompetitors;                                  // +0x04, those who take part
	aiOpponent *Opponents;                               // +0x08
	int UpdateIndex;                                     // +0x0C, whose turn it is to look for the way
};

extern aiOpponentManager *OPPONENTMGR;

// How many cops are after a player. Our name.
struct aiPursuit {
	aiPursuit() : Racer(0), Level(0) {}

	void Clear() { Racer = 0; Level = 0; }

	mcRacer *Racer;
	int Level;                                           // what he did, see aiCopMgr::GetLevel
};

struct aiSighting;

class aiCopMgr {
public:
	static void Init();
	static void Update();
	static void Reset();
	static void Draw();
	static bool AddCop(aiCop *cop);
	static bool RemoveCop(aiCop *cop);
	static int GetNumCops() { return NumCops; }
	static aiCop *GetCop(int index) { return Cops[index]; }
	static bool AddCop(aiCopHelicopter *helicopter);
	static bool AddRespawnImmuneArea(mcAutoCopNode *area);
	static void FUN_004aa950();                          // draws something else of the cops, after the reflections

	static void ClearPursuits();
	static void AddPursuit(const aiPursuit *pursuit);
	static aiPursuit *FindPursuit(mcRacer *racer);       // 0 without one
	static int CountPursuers(aiPursuit *pursuit);        // those that attack
	static int CountPursuers(const mcRacer *racer);      // those that chase or attack
	static bool IsPursued(const mcRacer *racer);
	static int GetPursuerIndex(const aiPursuit *pursuit, const aiCop *cop);	// among those that attack
	static bool HasRoom(const aiPursuit *pursuit);       // for another cop
	static void CallCops(aiCop *caller, aiPursuit *pursuit);
	static mcCar *GetCar(const aiPursuit *pursuit);      // 0 without one
	static int GetLevel(const aiSighting *sighting);     // 0 for nothing wrong, up to 4
	static bool IsRespawnAllowed(const Vector3 &position);
	static mcAutoCopNode *FindRespawnImmuneArea(const Vector3 &position, float &radius);

private:
	enum { MaxCops = 16, MaxHelicopters = 4, MaxAreas = 2, MaxPursuits = 16 };

	static int CountAll(const aiPursuit *pursuit);       // on their way as well

	static aiCopHelicopter *Helicopters[MaxHelicopters];
	static aiCop *Cops[MaxCops];
	static int NumAreas;
	static mcAutoCopNode *Areas[MaxAreas];
	static int NumCops;
	static int NumPursuits;
	static int NumHelicopters;
	static aiPursuit Pursuits[MaxPursuits];

	static int MaxPursuers;
	static float WrongWaySpeed;                          // these two in miles per hour
	static float SpeedLimit;
};

#endif
