// The class name is in a message of GetMatchAttributeAddress, and GetCreateMatchResult is in the community list. The file name and the other
// names are ours.
#ifndef MCFE_INTERNET_H
#define MCFE_INTERNET_H

#include <wchar.h>

class mcLobby;
class netAddress;

// The search for games on the internet with GameSpy, and the report of our own game there.
class mcFeInternet {
public:
	enum {
		RESULT_OK = 0,
		RESULT_FAILED = -1,
		RESULT_BEHIND_NAT = -11,         // no direct connection to the host
		LOGIN_NONE = -110,               // or it failed
		LOGIN_BUSY = -111,
		MATCH_FAILED = -130,
		MATCH_NONE = -132,
		SEARCH_NONE = -140,
		SEARCH_BUSY = -141,
		SEARCH_DONE = -142,
		SEARCH_FAILED = -143
	};
	// The cars that the players of a game may have.
	enum { CARS_ALL, CARS_LA, CARS_PARIS, CARS_TOKYO, CARS_LA_PARIS, CARS_PARIS_TOKYO, CARS_LA_PARIS_TOKYO, CARS_BIKES, CARS_COPS };
	enum { NAT_NONE, NAT_STOPPED, NAT_BUSY, NAT_CONNECTED, NAT_ERROR, NAT_ERROR_PORT, NAT_ERROR_UNKNOWN, NAT_ERROR_PARTNER };	// from NAT_ERROR on they are errors
	enum { PING_NONE, PING_UNKNOWN, PING_PENDING, PING_ERROR, PING_50 = 5, PING_100, PING_150, PING_200, PING_MORE };	// less than so many milliseconds

	static void Update();
	static void Draw();
	static int Activate();
	static int Deactivate();
	static bool IsNatEnabled();

	// The names that the player can log in with. There is at most one.
	static unsigned int GetNumNames();
	static wchar_t *GetName(unsigned int index, wchar_t *buffer, int size);
	static wchar_t *GetLastName(wchar_t *buffer, int size);

	static int Init(const wchar_t *name);
	static int InitGuest(int number);
	static void Shutdown();
	static void Create();
	static void Destroy();
	static unsigned int GetPublicIP();

	// Our own game in the list. numPlayers and maxPlayers are for the new number of players. The settings are -1 where they stay the same.
	// UpdateMatch and MatchEnded do not use their arguments, nor CreateMatch maxPlayers.
	static int CreateMatch(int city, int type, int hook, int race, int team, int timeOfDay, int weather, int powerups, int cars, bool hasPassword, int maxPlayers);
	static int UpdateMatch(int maxPlayers, int numPlayers, int city, int type, int hook, int race, int team, int timeOfDay, int weather, int powerups, int cars);
	static int DeleteMatch();
	static void MatchJoined(int match);                  // the argument is not used
	static void MatchEnded(bool ejected);

	// The search. The settings are -1 for any. car, the one of the first player, is not used.
	static int FindMatchesByName(const wchar_t *name);
	static int FindMatches(int car, int city, int type, int hook, int race, int team, int timeOfDay, int weather, int powerups, int cars, bool noPassword);
	static void StopSearch();
	static bool IsSearching();
	static bool IsCarAllowed(int cars, int car);
	static void ChooseAllowedCar(int cars);              // for the first player, one that is unlocked

	// The games that were found.
	static int GetNumMatches();
	static __int64 GetMatchID(int match);
	static const wchar_t *GetMatchName(int match);
	static int GetMatchCity(int match);
	static int GetMatchType(int match);
	static int GetMatchHook(int match);
	static int GetMatchRace(int match);
	static int GetMatchTeam(int match);
	static int GetMatchTimeOfDay(int match);
	static int GetMatchWeather(int match);
	static int GetMatchPowerups(int match);
	static int GetMatchCars(int match);
	static bool MatchHasPassword(int match);
	static int GetMatchAttributeAddress(int match, netAddress *address);
	static int GetMatchNumPlayers(int match);
	static int GetMatchMaxPlayers(int match);
	static bool HasMatchSettings(int match);
	static int GetMatchPing(int match);

	// The way to a host behind a router.
	static bool MatchNeedsNat(int match);
	static void StartNat(int match);
	static void StopNat();
	static bool UpdateNat(int, bool *connected, netAddress *address);	// false while it is not known

	static bool Initialized;                             // 0x006956F8
	static bool Active;                                  // 0x006956F9, the player is in the menus for the internet
	static int SearchState;                              // 0x006956FC
	static int CreateMatchResult;                        // 0x00695700
	static bool MatchActive;                             // 0x00695704, our game is in the list, or should be
	static bool MatchReported;                           // 0x00695705
	static int LoginState;                               // 0x00695708
	static int ChosenMatch;                              // 0x0069570C, of the quick match screen. Nothing reads it
	static mcLobby *Lobby;                               // 0x00695710
	static int NatState;                                 // 0x0069571C
	static unsigned int PublicIP;                        // 0x006622D4, all bits set if it is not known yet
	static netAddress NatAddress;                        // 0x006622D8
};

#endif
