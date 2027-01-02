// The packets of the game. The names of the kinds are in the exe (mcNetManager::GetPacketName), without a prefix; the other names are ours.
#ifndef MCGAME_NETPACKET_H
#define MCGAME_NETPACKET_H

#include "mcgame/input.h"
#include "mcgame/player.h"
#include "mcraceed/raceeditor.h"
#include "net/packet.h"
#include "vector/vector3.h"

enum {
	MCNET_INPUT = PEER_FIRST_GAME_PACKET,
	MCNET_PLAYER,
	MCNET_PLAYER_AND_INPUT,
	MCNET_RACE_CONFIG,
	MCNET_PAUSE_SIMULATION,
	MCNET_RESUME_SIMULATION,
	MCNET_LOAD_RACE,
	MCNET_RESET,
	MCNET_COMPLAINT,
	MCNET_GAME_STATE,
	MCNET_RACE_STATE,
	MCNET_PLAYER_CONFIG,
	MCNET_CHECKPOINT,
	MCNET_RESET_FLAG,
	MCNET_PICKUP_FLAG,
	MCNET_RETURN_FLAG,
	MCNET_DROP_FLAG,
	MCNET_SWAP_FLAG,
	MCNET_SHOOT_PLAYER,
	MCNET_SWAP_AND_TRIGGER,
	MCNET_AMBIENTS,
	MCNET_HEARTBEAT,
	MCNET_PLAYER_DAMAGE,
	MCNET_PICKUP,
	MCNET_CHAT,
	MCNET_CUSTOM_RACE,
	MCNET_START_COUNTDOWN,
	MCNET_STOP_COUNTDOWN,
	MCNET_NAT_START,
	MCNET_NAT_STOP,
	MCNET_NAT_RESULT,
	MCNET_CONNECTION_STATUS,
	MCNET_TEAM_REQUEST
};

// The first byte of most packets tells who sent it: the host passes them on. The last member of many is the clock of the sender
// (mcNetManager::Clock).

struct mcRequestJoinPacket : public netRequestJoinPacket {
	mcRequestJoinPacket() : netRequestJoinPacket(PEER_REQUEST_JOIN) { Size = sizeof(*this); Car = 0; Paint = 0; Flags = 0; }

	unsigned char Car;                                   // +0x98
	unsigned char Paint;                                 // +0x99
	int Flags;                                           // +0x9C, netPeerManager::GetJoinFlags
};

struct mcInputPacket : public netPacket {
	mcInputState Input;                                  // +0x1C
};

struct mcPlayerPacket : public netPacket {
	mcCarState State;                                    // +0x1C
};

struct mcPlayerAndInputPacket : public netPacket {
	mcPlayerAndInputPacket() : netPacket(MCNET_PLAYER_AND_INPUT, sizeof(netPacket)) { Size = sizeof(*this); }

	mcInputState Input;                                  // +0x1C
	mcCarState State;                                    // +0x28
};

struct mcRaceConfigPacket : public netPacket {
	mcRaceConfigPacket() { Command = MCNET_RACE_CONFIG; Size = sizeof(*this); Teams = 0; }

	int GetTeam(unsigned char player) const { return (Teams >> (player * 2)) & 3; }
	void SetTeam(unsigned char player, int team) { Teams |= team << (player * 2); }

	unsigned char Reason;                                // +0x1C, a CONFIG of mcNetManager
	unsigned char Mode;                                  // +0x1D, GameMode
	unsigned char City;                                  // +0x1E, from here the members of mcRaceConfig
	unsigned char TimeOfDay;                             // +0x1F
	unsigned char Weather;                               // +0x20
	unsigned char RaceType;                              // +0x21
	unsigned char Unknown038;                            // +0x22
	unsigned char NumPlayers;                            // +0x23
	unsigned char TeamMode;                              // +0x24, Teams there
	unsigned char WeaponMode;                            // +0x25
	unsigned char NumDrops;                              // +0x26
	unsigned char TimeLimit;                             // +0x27
	bool Unknown160;                                     // +0x28
	unsigned char Unknown030;                            // +0x29
	unsigned char Flags;                                 // +0x2A
	unsigned short Teams;                                // +0x2C, two bits for each player
	char RaceName[64];                                   // +0x2E
	unsigned char Cars[mcRaceConfig::MaxPlayers];        // +0x6E
	unsigned char Paints[mcRaceConfig::MaxPlayers];      // +0x76
};

// MCNET_PAUSE_SIMULATION, RESUME_SIMULATION
struct mcPausePacket : public netPacket {
	mcPausePacket(int command) { Command = (unsigned char)command; Size = sizeof(*this); }

	unsigned char Player;                                // +0x1C
};

struct mcComplaintPacket : public netPacket {
	mcComplaintPacket() { Command = MCNET_COMPLAINT; Size = sizeof(*this); }

	unsigned char Player;                                // +0x1C, the one that does not answer
	int Unknown20[2];
};

// MCNET_GAME_STATE, RACE_STATE
struct mcStatePacket : public netPacket {
	mcStatePacket(int command) { Command = (unsigned char)command; Size = sizeof(*this); }

	unsigned char State;                                 // +0x1C, for the first one a request of mcGameStateBase
};

struct mcPlayerConfigPacket : public netPacket {
	enum { CAR, PAINT, CAR_AND_PAINT };

	mcPlayerConfigPacket() { Command = MCNET_PLAYER_CONFIG; Size = sizeof(*this); }

	unsigned char What;                                  // +0x1C
	unsigned char Player;                                // +0x1D
	unsigned char Car;                                   // +0x1E
	unsigned char Paint;                                 // +0x1F
};

struct mcCheckpointPacket : public netPacket {
	mcCheckpointPacket() { Command = MCNET_CHECKPOINT; Size = sizeof(*this); }

	unsigned char Player;                                // +0x1C
	unsigned char Checkpoint;                            // +0x1D
	float Time;                                          // +0x20
	unsigned int Clock;                                  // +0x24
};

// This and the four after it are for the bomb of Detonate as well.
struct mcResetFlagPacket : public netPacket {
	mcResetFlagPacket() { Route = 0; Command = MCNET_RESET_FLAG; Size = sizeof(*this); }

	unsigned char Route;                                 // +0x1C
	unsigned char Unknown1D;                             // +0x1D, what SendResetFlag gets, or 255
	float Time;                                          // +0x20
	unsigned int Clock;                                  // +0x24
};

struct mcPickupFlagPacket : public netPacket {
	mcPickupFlagPacket() { Refused = 0; Command = MCNET_PICKUP_FLAG; Size = sizeof(*this); }

	unsigned char Player;                                // +0x1C
	unsigned char Refused;                               // +0x1D
	float Time;                                          // +0x20
	unsigned int Clock;                                  // +0x24
};

struct mcReturnFlagPacket : public netPacket {
	signed char Player;                                  // +0x1C, less than 0 for nobody
	unsigned char Delivered;                             // +0x1D
	float HoldTime;                                      // +0x20
	float Time;                                          // +0x24
	unsigned int Clock;                                  // +0x28
};

struct mcDropFlagPacket : public netPacket {
	mcDropFlagPacket() { Command = MCNET_DROP_FLAG; Size = sizeof(*this); }

	Vector3 Position;                                    // +0x1C
	signed char Player;                                  // +0x28, less than 0 for nobody
	float Time;                                          // +0x2C
	unsigned int Clock;                                  // +0x30
};

struct mcSwapFlagPacket : public netPacket {
	mcSwapFlagPacket() { Command = MCNET_SWAP_FLAG; Size = sizeof(*this); }

	unsigned char From;                                  // +0x1C
	unsigned char To;                                    // +0x1D
	float HoldTime;                                      // +0x20
	float Time;                                          // +0x24
	unsigned int Clock;                                  // +0x28
};

struct mcShootPlayerPacket : public netPacket {
	mcShootPlayerPacket() { Command = MCNET_SHOOT_PLAYER; Size = sizeof(*this); }

	unsigned char Player;                                // +0x1C
	unsigned char Target;                                // +0x1D
	unsigned char Powerup;                               // +0x1E
	float Time;                                          // +0x20
	unsigned int Clock;                                  // +0x24
};

struct mcSwapAndTriggerPacket : public netPacket {
	mcSwapAndTriggerPacket() { Command = MCNET_SWAP_AND_TRIGGER; Size = sizeof(*this); }

	unsigned char Player;                                // +0x1C
	unsigned char Target;                                // +0x1D
	unsigned char Powerup;                               // +0x1E
	float Time;                                          // +0x20
	unsigned int Clock;                                  // +0x24
};

// Something that a car of the traffic does. The host decides it for all.
struct mcAmbientEvent {
	enum { ACTIVATE = 1, SET_POSITION = 5, SET_NEXT_RAIL, CHANGE_LANES, DEACTIVATE };

	int Type;                                            // +0x00
	union {
		struct {
			unsigned short Index;                        // +0x04
			unsigned short VehicleType;                  // +0x06
			unsigned short Rail;                         // +0x08
			unsigned char Variant;                       // +0x0A
			unsigned char Unknown0B;                     // +0x0B, 0
			float Position;                              // +0x0C
		} Activate;
		struct {
			float X;                                     // +0x04
			float Y;
			float Z;
			unsigned short Index;                        // +0x10
		} SetPosition;
		struct {
			unsigned short Index;                        // +0x04
			unsigned short Rail;                         // +0x06
			unsigned short NextRail;                     // +0x08
		} SetNextRail;
		struct {
			unsigned short Index;                        // +0x04
			unsigned short FromRail;                     // +0x06
			unsigned short ToRail;                       // +0x08
			float TargetT;                               // +0x0C
		} ChangeLanes;
		struct {
			unsigned short Index;                        // +0x04
		} Deactivate;
	};
};

// There are only as many events in the packet as its size says.
struct mcAmbientsPacket : public netPacket {
	enum { MaxEvents = 24 };

	unsigned int Clock;                                  // +0x1C
	mcAmbientEvent Events[MaxEvents];                    // +0x20
};

struct mcPlayerDamagePacket : public netPacket {
	mcPlayerDamagePacket() { Command = MCNET_PLAYER_DAMAGE; Size = sizeof(*this); }

	unsigned char Player;                                // +0x1C
	mcDamageState Damage;                                // +0x20
	Vector3 Position;                                    // +0x30
};

struct mcPickupPacket : public netPacket {
	mcPickupPacket() { Command = MCNET_PICKUP; Size = sizeof(*this); }

	unsigned char Player;                                // +0x1C
	unsigned char PickUp;                                // +0x1D
	int Powerup;                                         // +0x20
};

struct mcChatPacket : public netPacket {
	enum { MaxText = 41 };

	unsigned char Player;                                // +0x1C
	signed char To;                                      // +0x1D, -1 for all
	unsigned char Length;                                // +0x1E
	char Text[MaxText];                                  // +0x1F
};

struct mcCustomRacePacket : public netPacket {
	mcCustomRacePacket() { Command = MCNET_CUSTOM_RACE; Size = sizeof(*this); }

	mcEditorRace Race;                                   // +0x1C
};

struct mcTeamRequestPacket : public netPacket {
	mcTeamRequestPacket() : netPacket(MCNET_TEAM_REQUEST, sizeof(*this)) {}

	unsigned char Team;                                  // +0x1C
	int Request;                                         // +0x20, mcNetManager::TeamRequest of the sender
};

struct mcHeartbeatPacket : public netPacket {
	mcHeartbeatPacket() { Command = MCNET_HEARTBEAT; Size = sizeof(*this); }

	unsigned int Clock;                                  // +0x1C
	unsigned int Echo;                                   // +0x20, the Clock of the heartbeat that this one answers, or 0
	unsigned int StartClock;                             // +0x24
};

// From the host to the two that shall find a way to each other. The names of the first two members follow the SDK of GameSpy.
struct mcNatStartPacket : public netPacket {
	mcNatStartPacket()
	{
		Command = MCNET_NAT_START;
		Size = sizeof(*this);
		Cookie = 0;
		PublicIPs[0] = PublicIPs[1] = 0;
		LocalIPs[0] = LocalIPs[1] = 0;
		Ports[0] = Ports[1] = 0;
	}

	int Cookie;                                          // +0x1C
	unsigned char Peers[2];                              // +0x20
	unsigned int PublicIPs[2];                           // +0x24
	unsigned int LocalIPs[2];                            // +0x2C
	unsigned short Ports[2];                             // +0x34
};

struct mcNatStopPacket : public netPacket {
	mcNatStopPacket() { Command = MCNET_NAT_STOP; Size = sizeof(*this); Peer = 0; }

	unsigned char Peer;                                  // +0x1C
};

struct mcNatResultPacket : public netPacket {
	enum { SUCCESS = 1, INIT_TIMEOUT, PING_TIMEOUT, DEADBEAT_PARTNER, UNKNOWN_ERROR };

	mcNatResultPacket() { Command = MCNET_NAT_RESULT; Size = sizeof(*this); Result = Unknown1D = 0; }

	unsigned char Result;                                // +0x1C
	unsigned char Unknown1D;                             // +0x1D
	int Cookie;                                          // +0x20
	unsigned int ValidMask;                              // +0x24
	unsigned int IP;                                     // +0x28, where the other one was found
	unsigned short Port;                                 // +0x2C
};

#endif
