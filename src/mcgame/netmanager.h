// The file name is netmanager.c. mcNetManagerDerived and the names of the methods that it logs are in the exe; the other names are ours.
#ifndef MCGAME_NETMANAGER_H
#define MCGAME_NETMANAGER_H

#include "mcgame/netmgr.h"

// The network game: what the game does with the packets of the others. As the host it passes them on.
class mcNetManagerDerived : public mcNetManager {
public:
	mcNetManagerDerived(unsigned short port, int maxSendBuffers);
	~mcNetManagerDerived();

	virtual void Reset();
	virtual int GetJoinFlags();
	virtual void PhaseStarted(int phase);
	virtual void PhaseGone(int phase);
	virtual void ReceivePacket(netPacket *packet, int peer);
	virtual void HandleHostInfo(netPacket *packet, const netAddress &from);
	virtual int HandleRequestJoin(netRequestJoinPacket *packet, const netAddress &from);
	virtual bool HandleWelcome(netWelcomePacket *packet, const netAddress &from);
	virtual bool RequestJoin(const wchar_t *name, const char *password, unsigned long long unknown3, int unknown5);
	virtual void PeerJoined(int peer);
	virtual void PeerLeft(int peer, int reason, const wchar_t *name, bool wasHost);
	virtual void Update();
	virtual void UpdateTraffic();
	virtual bool HandleForeignPacket(int peer, const netAddress &from, const void *data, int size);
	virtual void SetPeerName(int peer, const wchar_t *name);
	virtual void HandleQuit(netQuitPacket *packet, int peer);
	virtual void HandleNetworkAvailable();
	virtual void HandleNetworkShutdown();
	virtual void DisplayMessage(const char *text, int player, const char *name);

	virtual void HandleInput(mcInputPacket *packet, int peer);
	virtual void HandlePlayer(mcPlayerPacket *packet, int peer);
	virtual void HandlePlayerAndInput(mcPlayerAndInputPacket *packet, int peer);
	virtual void HandleRaceConfig(mcRaceConfigPacket *packet, int peer);
	virtual void HandlePause(mcPausePacket *packet, int peer);
	virtual void HandleResume(mcPausePacket *packet, int peer);
	virtual void HandleComplaint(mcComplaintPacket *packet, int peer);
	virtual void HandleGameState(mcStatePacket *packet, int peer);
	virtual void HandleRaceState(mcStatePacket *packet, int peer);
	virtual void HandleCheckpoint(mcCheckpointPacket *packet, int peer);
	virtual void HandleResetFlag(mcResetFlagPacket *packet, int peer);
	virtual void HandlePickupFlag(mcPickupFlagPacket *packet, int peer);
	virtual void HandleReturnFlag(mcReturnFlagPacket *packet, int peer);
	virtual void HandleDropFlag(mcDropFlagPacket *packet, int peer);
	virtual void HandleSwapFlag(mcSwapFlagPacket *packet, int peer);
	virtual void HandleShootPlayer(mcShootPlayerPacket *packet, int peer);
	virtual void HandleSwapAndTriggerPickup(mcSwapAndTriggerPacket *packet, int peer);
	virtual void HandlePlayerConfig(mcPlayerConfigPacket *packet, int peer);
	virtual void HandleTeamRequest(mcTeamRequestPacket *packet, int peer);
	virtual void HandleAmbients(mcAmbientsPacket *packet, int peer);
	virtual void HandlePlayerDamage(mcPlayerDamagePacket *packet, int peer);
	virtual void HandlePickup(mcPickupPacket *packet, int peer);
	virtual void HandleChat(mcChatPacket *packet, int peer);
	virtual void HandleCustomRace(mcCustomRacePacket *packet, int peer);
	virtual void HandleStartCountdown(netPacket *packet, int peer);
	virtual void HandleStopCountdown(netPacket *packet, int peer);
	virtual void UpdateSendInterval();

private:
	bool ReadySent;                                      // +0x2F0, that this machine has loaded the game
	float LoadedTime;                                    // +0x2F4, when all had loaded it
	bool WaitingForStart;                                // +0x2F8, the race starts after some seconds
};

#endif
