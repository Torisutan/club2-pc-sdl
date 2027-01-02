// Names: netPeerManager and the functions in its messages, m_ValidMask, m_PhaseReadyMask, m_StartingPhase and HandleQuit are
// known from the exe or the community list. The names of the other functions and members are ours.
#ifndef NET_PEERMANAGER_H
#define NET_PEERMANAGER_H

#include "data/base.h"
#include "net/peer.h"

enum { MaxPeers = 8 };

// Why a peer left or was refused. Our names, from the places that use them.
enum {
	QUIT_HOST_LEFT = 1,
	QUIT_LEFT = 2,
	QUIT_JOIN_FAILED = 3,
	QUIT_PASSWORD_MISSING = 4,
	QUIT_PASSWORD_WRONG = 5,
	QUIT_GAME_CLOSED = 7,
	QUIT_GAME_FULL = 8,
	QUIT_EJECTED = 10,
	QUIT_NOT_RESPONDING = 11,
	QUIT_NOT_HOSTING = 12,
	QUIT_BAD_PACKET = 13
};

class netPeerManager : public datBase {
public:
	netPeerManager(unsigned short port, int maxSendBuffers);
	virtual ~netPeerManager();
	virtual void Reset();                                                                       // +0x04
	virtual void RemovePeer(int peer);                                                          // +0x08
	virtual int GetVersion() { return 0x117; }                                                                 // +0x0C
	virtual void Join(const netAddress &host, const wchar_t *name, unsigned long long unknown3, int unknown5, const char *password);
	virtual bool SendRel(netPacket *packet, unsigned int mask);                                 // +0x14
	virtual int GetJoinFlags() { return 0; }                                                    // +0x18, for the welcome packet
	virtual void PhaseStarted(int phase);                                                       // +0x1C
	virtual void PhaseGone(int phase);                                                          // +0x20
	virtual void ReceivePacket(netPacket *packet, int peer) = 0;                                // +0x24
	virtual void HandleQueryHosts(netPacket *packet, const netAddress &from);                   // +0x28
	virtual void HandleHostInfo(netPacket *packet, const netAddress &from);                     // +0x2C
	virtual int HandleRequestJoin(netRequestJoinPacket *packet, const netAddress &from);        // +0x30
	virtual bool HandleNewJoin(netNewJoinPacket *packet, const netAddress &from);               // +0x34
	virtual void AddPeer(int peer, const netAddress &from, const netAddress &address);          // +0x38
	virtual bool HandleWelcome(netWelcomePacket *packet, const netAddress &from);               // +0x3C
	virtual bool SendRefusal(const netAddress &address, int reason);                            // +0x40
	virtual bool RequestJoin(const wchar_t *name, const char *password, unsigned long long unknown3, int unknown5);
	virtual bool SendAck(int peer, unsigned int sequence);                                      // +0x48
	virtual void SendNewJoin(int peer);                                                         // +0x4C
	virtual void PeerJoined(int peer);                                                          // +0x50
	virtual void PeerLeft(int peer, int reason, const wchar_t *name, bool wasHost);             // +0x54
	virtual void Update();                                                                      // +0x58
	virtual void UpdateNetworkAvailable();                                                      // +0x5C
	virtual void UpdateIncoming();                                                              // +0x60
	virtual void UpdateOutgoing();                                                              // +0x64
	virtual void UpdateTraffic();                                                               // +0x68
	virtual void UpdatePeerTraffic(int peer, float seconds, const float *weights);              // +0x6C
	virtual void Virtual70() { }
	virtual bool HandleForeignPacket(int peer, const netAddress &from, const void *data, int size);     // +0x74
	virtual void SetPeerName(int peer, const wchar_t *name);                                    // +0x78
	virtual void Virtual7C(int, int, int) { }
	virtual void Virtual80(int) { }
	virtual void UpdateConnections() { }                                                        // +0x84, our name
	virtual bool NeedsEncryption(int command);                                                  // +0x88
	virtual bool Virtual8C(int command);
	virtual const char *GetPacketName(int command);                                             // +0x90
	virtual const char *GetPhaseName(int phase);                                                // +0x94
	virtual int SendToPeer(netPeer *peer, netPacket *packet);                                   // +0x98
	virtual int SendToAddress(const netAddress &address, netPacket *packet);                    // +0x9C
	virtual int Broadcast(netPacket *packet);                                                   // +0xA0
	virtual bool CheckReliable(netPacket *packet, int peer);                                    // +0xA4
	virtual bool CheckUnreliable(netPacket *packet, int peer);                                  // +0xA8
	virtual void HandleQuit(netQuitPacket *packet, int peer);                                   // +0xAC
	virtual void HandleAck(netPacket *, int) { }                                                // +0xB0
	virtual void HandlePhaseStarting(netPhasePacket *packet, int peer);                         // +0xB4
	virtual void HandlePhaseReady(netPhasePacket *packet, int peer);                            // +0xB8
	virtual void HandlePhaseGo(netPhasePacket *packet, int peer);                               // +0xBC
	virtual void HandlePhaseGoAck(netPhasePacket *packet, int peer);                            // +0xC0
	virtual void HandleNetworkAvailable();                                                      // +0xC4
	virtual void HandleNetworkShutdown();                                                       // +0xC8

	void Host(const wchar_t *name, int maxPeers, int unknown3, int unknown4, int unknown5);
	void QueryHosts();
	bool Send(netPacket *packet, unsigned int mask);
	void Quit(int reason);
	void Eject(int peer, int reason);

	void SetPassword(const char *password);
	void SetClosed(bool closed);
	const wchar_t *GetPeerName(int peer);
	int GetPeerCount();

	bool StartPhase(int phase, unsigned int readyTimeout, unsigned int goTimeout);
	bool PhaseReady(int phase);
	void SetPhase(int phase);
	void SetPublicIP(unsigned int ip) { PublicIP = ip; } // our name
	void SetRanked(bool ranked) { Unknown68 = ranked; }  // our name, a guess

	int GetMyIndex() const { return MyIndex; }
	int GetPeerLimit() const { return PeerLimit; }
	bool IsActive() const { return MyIndex >= 0; }
	bool IsValid(int peer) const { return (ValidMask & (1 << peer)) != 0; }
	unsigned int GetValidMask() const { return ValidMask; }
	int GetPhase() const { return Phase; }
	int GetStartingPhase() const { return StartingPhase; }
	bool GetUnknown68() const { return Unknown68; }
	bool GetNetworkAvailable() const { return NetworkAvailable; }	// our name

protected:
	bool HostPhaseGo(int phase);
	void UpdatePhase();
	void ProcessAck(unsigned int ack, int peer);
	unsigned long long MakeKey();

	netPeer *Peers;                      // +0x04
	int MyIndex;                         // +0x08, 0 is the host, -1 if there is no game
	int PeerLimit;                       // +0x0C
	unsigned int ValidMask;              // +0x10, the peers in the game
	bool Closed;                         // +0x14, nobody else may join
	unsigned short Port;                 // +0x16
	int ReliableSentThisUpdate;          // +0x18
	netTraffic Traffic;                  // +0x1C
	unsigned int Time;                   // +0x5C
	unsigned int LastTime;               // +0x60
	unsigned int PublicIP;               // +0x64
	bool Unknown68;                      // +0x68, points for the player's rank, a guess
	unsigned int NetworkCheckTime;       // +0x6C
	bool NetworkAvailable;               // +0x70
	int Phase;                           // +0x74
	int StartingPhase;                   // +0x78
	unsigned int PhaseReadyMask;         // +0x7C
	unsigned int PhaseStartTime;         // +0x80
	unsigned int PhaseGoMask;            // +0x84
	unsigned int PhaseGoTime;            // +0x88
	unsigned int PhaseReadyTimeout;      // +0x8C
	unsigned int PhaseGoTimeout;         // +0x90
	char Password[32];                   // +0x94
	int UnknownB4;                       // +0xB4
	unsigned long long Secret;           // +0xB8, for the exchange of the keys (Diffie-Hellman)
};

#endif
