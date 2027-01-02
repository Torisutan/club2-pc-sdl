// The class name and WaitForSync are in the messages of the exe or in the community list. The other names are ours. Only what the rest of the game uses is declared: mcNetManagerDerived has 125 virtual functions.
#ifndef MCGAME_NETMGR_H
#define MCGAME_NETMGR_H

#include "net/peermanager.h"

class Vector3;
struct mcCarState;
struct mcEditorRace;
struct mcInputState;
struct mcAmbientsPacket;
struct mcChatPacket;
struct mcCheckpointPacket;
struct mcComplaintPacket;
struct mcDamageState;
struct mcHeartbeatPacket;
struct mcNatResultPacket;
struct mcNatStartPacket;
struct mcNatStopPacket;
struct mcCustomRacePacket;
struct mcDropFlagPacket;
struct mcInputPacket;
struct mcPausePacket;
struct mcPickupFlagPacket;
struct mcPickupPacket;
struct mcPlayerAndInputPacket;
struct mcPlayerConfigPacket;
struct mcPlayerDamagePacket;
struct mcPlayerPacket;
struct mcRaceConfigPacket;
struct mcResetFlagPacket;
struct mcReturnFlagPacket;
struct mcShootPlayerPacket;
struct mcStatePacket;
struct mcSwapAndTriggerPacket;
struct mcSwapFlagPacket;
struct mcTeamRequestPacket;

// How far the car of another player may be from what its machine says. Between the two limits the car goes a part of the way. The part
// is a polynomial of the error. All names are ours.
struct mcNetCorrection {
	float GetPart(float error) const { return (error * Quadratic + Linear) * error + Constant; }

	bool Smooth;                                         // +0x00
	bool Snap;                                           // +0x01
	float SnapLimit;                                     // +0x04
	float SmoothLimit;                                   // +0x08
	float Constant;                                      // +0x0C
	float Linear;                                        // +0x10
	float Quadratic;                                     // +0x14
};

class mcNetSettings : public datBase {
public:
	mcNetSettings();
	virtual ~mcNetSettings();

	float Unknown04;                                     // +0x04, 5
	float Unknown08;                                     // +0x08, 10
	mcNetCorrection Position;                            // +0x0C
	mcNetCorrection Velocity;                            // +0x24
	bool SmoothRotation;                                 // +0x3C
	bool SnapRotation;                                   // +0x3D
	float RotationSmoothLimit;                           // +0x40, an angle
	float RotationSnapLimit;                             // +0x44
	float RotationConstant;                              // +0x48
	float RotationLinear;                                // +0x4C
	float RotationQuadratic;                             // +0x50
};

// Which settings a player uses.
class mcNetSmoothing : public datBase {
public:
	mcNetSmoothing();
	virtual ~mcNetSmoothing();

	const mcNetSettings *Settings;                       // +0x04
};

struct mcNetPlayer {
	mcNetPlayer();

	void Reset();
	// Averages the ping like netPeer::UpdateTraffic the traffic.
	void UpdatePing(float seconds, const float *weights);
	int GetNumComplaints();                              // 0x00539C20
	void AddComplaint(int player) { Complaints |= 1 << player; }

	int Index;                                           // +0x00
	int Unknown04;
	unsigned int StartClock;                             // +0x08, when that machine started its game, by its own clock
	unsigned int Ping;                                   // +0x0C, goes to the list of games
	unsigned int HeartbeatSent;                          // +0x10
	unsigned int HeartbeatReceived;                      // +0x14
	int Unknown18;
	float Pings[TrafficRates];                           // +0x1C
	mcNetSmoothing Smoothing;                            // +0x2C
	unsigned int Complaints;                             // +0x34, a bit for each player who has complained
};

class mcNetManager : public netPeerManager {
public:
	enum { PHASE_STAGING = 1, PHASE_LOADING_GAME = 3, PHASE_READY = 5 };	// the last is our name, the others are in the exe

	static mcNetManager *Create();
	static void Destroy();

	// What kinds of cars a player who joins has unlocked: GetJoinFlags. Our names.
	enum { HAS_LA_CAR = 0x2, HAS_PARIS_CAR = 0x4, HAS_TOKYO_CAR = 0x8, HAS_BIKE = 0x20, HAS_COP_CAR = 0x40 };
	// Why the host sends the settings of the race. Our names. 1 leaves the car of the receiver as it is.
	enum { CONFIG_ALL = 0, CONFIG_CHANGED = 1, CONFIG_START = 5 };

	mcNetManager(unsigned short port, int maxSendBuffers);	// 0x00537380
	virtual ~mcNetManager();                             // 0x00534A70
	virtual void Reset();
	virtual void RemovePeer(int peer);
	virtual int GetVersion();
	virtual void Join(const netAddress &host, const wchar_t *name, unsigned long long unknown3, int unknown5, const char *password);
	virtual bool SendRel(netPacket *packet, unsigned int mask);
	virtual void PhaseStarted(int phase);
	virtual void PhaseGone(int phase);
	virtual int GetJoinFlags() { return 0; }
	virtual void ReceivePacket(netPacket *packet, int peer);
	virtual void HandleQueryHosts(netPacket *packet, const netAddress &from);
	virtual int HandleRequestJoin(netRequestJoinPacket *packet, const netAddress &from);
	virtual bool HandleNewJoin(netNewJoinPacket *packet, const netAddress &from);
	virtual void AddPeer(int peer, const netAddress &from, const netAddress &address);
	virtual void SendNewJoin(int peer);
	virtual void PeerJoined(int peer);
	virtual void PeerLeft(int peer, int reason, const wchar_t *name, bool wasHost);
	virtual void Update();
	virtual void UpdateTraffic();
	virtual void UpdatePeerTraffic(int peer, float seconds, const float *weights);
	virtual void SetPeerName(int peer, const wchar_t *name);
	virtual void UpdateConnections();
	virtual const char *GetPacketName(int command);

	virtual void UpdateHeartbeats();                     // +0xCC
	virtual void SearchHosts();                          // +0xD0, asks for the games in the local network. Our name.
	virtual void SendNewJoinTo(int to, int peer, const netAddress &address);	// +0xD4, tells one player how to reach another
	virtual int GetPeerJoinFlags(int peer);              // +0xD8
	virtual void DisplayMessage(const char *text, int player, const char *name);	// +0xDC
	// The host finds out for each two players whether they can reach each other. If not, both start a NAT negotiation, one pair at a time.
	virtual void BeginNat(int cookie, void *user);       // +0xE0
	virtual void HandleNatProgress(int state, void *user) {}	// +0xE4
	virtual void HandleNegotiateCompleted(int result, const netAddress &from, void *user);	// +0xE8, result is one of mcLobby
	virtual void HandleNatStop(mcNatStopPacket *packet, int peer);	// +0xEC
	virtual void HandleNatStart(mcNatStartPacket *packet, int peer);	// +0xF0
	virtual void HandleNatResult(mcNatResultPacket *packet, int peer);	// +0xF4
	virtual void SendNatStart(int client, int server, int cookie);	// +0xF8
	virtual void SendNatStop(int peer);                  // +0xFC
	virtual void ShutdownNat();                          // +0x100
	virtual void SendRaceConfig(int reason, int mask);   // +0x104, before a phase starts
	virtual void SendCarState(int player, const mcCarState &state, const mcInputState &input);	// +0x108
	virtual void SendCheckpoint(int player, int checkpoint, float time);	// +0x10C
	virtual void SendResetFlag(int route, float time);   // +0x110, these five are for the bomb of Detonate as well
	virtual void SendPickupFlag(int player, float time); // +0x114
	virtual void SendReturnFlag(int player, float holdTime, float time, bool delivered);	// +0x118
	virtual void SendDropFlag(int player, const Vector3 &position, float time);	// +0x11C
	virtual void SendSwapFlag(int from, int to, float holdTime, float time);	// +0x120
	virtual void SendShootPlayer(int player, int target, int powerup, float time);	// +0x124
	virtual void SendSwapAndTrigger(int player, int target, int powerup, float time);	// +0x128
	virtual void SendAmbientPosition(int index, const Vector3 &position);	// +0x12C
	virtual void SendPlayerDamage(int player, const mcDamageState &damage, const Vector3 &position);	// +0x130
	virtual void SendPickup(int player, int pickUp, int powerup);	// +0x134
	virtual void SendChat(int length, int player, const char *text);	// +0x138, player -1 for all
	virtual void SendEditorRace(const mcEditorRace *race);	// +0x13C
	virtual void SendStartCountdown();                   // +0x140
	virtual void SendStopCountdown();                    // +0x144
	virtual void SendPause();                            // +0x148
	virtual void SendResume();                           // +0x14C
	virtual void SendComplaint(int player);              // +0x150
	virtual void SendGameState(int state);               // +0x154, a request of mcGameStateBase
	virtual void SendRaceState(int state);               // +0x158, from the host to everyone

	virtual void SendTeamRequest();                      // +0x15C, this player wants to change his team
	virtual void SendPlayerConfig(int car, int paint, int what);	// +0x160, of this machine; what is one of mcPlayerConfigPacket. Our name.
	virtual void SendAmbientActivate(int index, int type, int variant, int rail, float position);	// +0x164
	virtual void SendAmbientChangeLanes(int index, unsigned short fromRail, unsigned short toRail, float targetT);	// +0x168
	virtual void SendAmbientDeactivate(int index);       // +0x16C
	virtual void SendHeartbeat(int peer);                // +0x170
	virtual void AddFlagPoints(int points, int raceType) {}	// +0x174, a guess
	virtual void AddHookmanPoints(int points);           // +0x178, for a race against a hookman, a guess
	virtual void AddRacePoints(int points);              // +0x17C, for the other races, a guess

	// For ReceivePacket. Here they are all empty. HandleInput, HandlePlayer, HandleCheckpoint and most others are named in the messages.
	virtual void HandleInput(mcInputPacket *packet, int peer) {}	// +0x180
	virtual void HandlePlayer(mcPlayerPacket *packet, int peer) {}
	virtual void HandlePlayerAndInput(mcPlayerAndInputPacket *packet, int peer) {}
	virtual void HandleRaceConfig(mcRaceConfigPacket *packet, int peer) {}
	virtual void HandlePause(mcPausePacket *packet, int peer) {}	// +0x190
	virtual void HandleResume(mcPausePacket *packet, int peer) {}
	virtual void HandleComplaint(mcComplaintPacket *packet, int peer) {}
	virtual void HandleGameState(mcStatePacket *packet, int peer) {}
	virtual void HandleRaceState(mcStatePacket *packet, int peer) {}	// +0x1A0
	virtual void HandleCheckpoint(mcCheckpointPacket *packet, int peer) {}
	virtual void HandleResetFlag(mcResetFlagPacket *packet, int peer) {}
	virtual void HandlePickupFlag(mcPickupFlagPacket *packet, int peer) {}
	virtual void HandleReturnFlag(mcReturnFlagPacket *packet, int peer) {}	// +0x1B0
	virtual void HandleDropFlag(mcDropFlagPacket *packet, int peer) {}
	virtual void HandleSwapFlag(mcSwapFlagPacket *packet, int peer) {}
	virtual void HandleShootPlayer(mcShootPlayerPacket *packet, int peer) {}
	virtual void HandleSwapAndTriggerPickup(mcSwapAndTriggerPacket *packet, int peer) {}	// +0x1C0
	virtual void HandlePlayerConfig(mcPlayerConfigPacket *packet, int peer) {}
	virtual void HandleTeamRequest(mcTeamRequestPacket *packet, int peer) {}
	virtual void HandleAmbients(mcAmbientsPacket *packet, int peer) {}
	virtual void HandleHeartbeat(mcHeartbeatPacket *packet, int peer);	// +0x1D0
	virtual void HandlePlayerDamage(mcPlayerDamagePacket *packet, int peer) {}
	virtual void HandlePickup(mcPickupPacket *packet, int peer) {}
	virtual void HandleChat(mcChatPacket *packet, int peer) {}
	virtual void HandleConnectionStatus(netPacket *packet, int peer) {}
	virtual void HandleCustomRace(mcCustomRacePacket *packet, int peer) {}
	virtual void HandleStartCountdown(netPacket *packet, int peer) {}
	virtual void HandleStopCountdown(netPacket *packet, int peer) {}

	void WaitForSync(int phase);

	// Our names.
	enum { CONNECTION_NONE = 1, CONNECTION_OK, CONNECTION_PENDING, CONNECTION_ERROR };
	bool IsNatDone();                                    // 0x00534DF0, every player can be reached
	const netAddress &GetPeerAddress(int peer);          // 0x005360D0
	int GetConnection(int peer);                         // 0x00536100
	void SendAmbientEvents(bool now);                    // 0x00537290, without now only if there is no room for more
	static void KillAll();                               // empty, one of many at 0x005C3560, our name

	static int TeamRequest;                              // 0x006C2C4C, the number of the last MCNET_TEAM_REQUEST from here

	unsigned short Frames;                               // +0xC0, of the race
	mcNetPlayer Players[8];                              // +0xC4
	mcNetSettings *Settings;                             // +0x284
	unsigned int Clock;                                  // +0x288, goes into the packets
	unsigned int StartClock;                             // +0x28C
	int SendTimer;                                       // +0x290, the time since the last MCNET_PLAYER_AND_INPUT
	mcAmbientsPacket *Ambients;                          // +0x294, collects the events until they are sent
	int NumAmbientEvents;                                // +0x298
	float SearchTime;                                    // +0x29C, of the last SearchHosts
	bool GameSpyReady;                                   // +0x2A0, a guess
	bool AnswersQueries;                                    // +0x2A1, true for the host of a LAN game
	bool Heartbeats;                                     // +0x2A2, not with -noheartbeat

	// What this computer does as one of the two of a pair.
	enum { NAT_NONE, NAT_RUNNING, NAT_IDLE };
	int NatCookie;                                       // +0x2A4
	int NatIndex;                                        // +0x2A8, 0 or 1: which of the two it is
	int NatPeer;                                         // +0x2AC, the other one
	int NatState;                                        // +0x2B0
	int FailNat;                                         // +0x2B4, -failnat: how many of 100 negotiations shall fail

	// What the host waits for.
	enum { PAIR_NONE, PAIR_ALL_DONE, PAIR_WAITING, PAIR_ONE_SUCCEEDED, PAIR_ONE_FAILED, PAIR_NEXT };
	int PairCookie;                                      // +0x2B8
	int PairPeers[2];                                    // +0x2BC
	netAddress PairAddresses[2];                         // +0x2C4, the ones that were found
	int PairState;                                       // +0x2E4
	bool PointsDone;                                     // +0x2E8, no points for this race any more
	bool LoadingScreenAnimates;                          // +0x2E9
};

// The same object: the second one owns it, a guess.
extern mcNetManager *NETMGR;
extern mcNetManager *NetManagerOwner;                    // 0x006C2BB4

extern int SendInterval;                                 // 0x00663044, in milliseconds. Our name.

// How long before a player who does not answer gets another heartbeat, and how long until he is out, in milliseconds. Our names.
extern int HeartbeatTimeout;                             // 0x0066307C
extern int HeartbeatInterval;                            // 0x00663080
extern int HeartbeatGrace;                               // 0x00663084, after the timeout

#endif
