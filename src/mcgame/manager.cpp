// The file name is in the exe, and so are the class name and those of most of the methods: they are in the messages and in GetPacketName. The others
// are ours. For the NAT negotiation see mcLobby.
#include "mcgame/netmgr.h"

#include "core/new.h"
#include "core/output.h"
#include "core/time.h"
#include "data/args.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "data/timer.h"
#include "mcgame/cardamage.h"
#include "mcgame/loadscreen.h"
#include "mcgame/lobby.h"
#include "mcgame/mcdata.h"
#include "mcgame/netpacket.h"
#include "mcgame/racemgr.h"


mcNetManager *NETMGR;                                    // 0x006C38B4
mcNetManager *NetManagerOwner;                           // 0x006C2BB4
int mcNetManager::TeamRequest;                           // 0x006C2C4C

int SendInterval = 66;                                   // 0x00663044
int HeartbeatTimeout = 7000;                             // 0x0066307C
int HeartbeatInterval = 400;                             // 0x00663080
int HeartbeatGrace = 6000;                               // 0x00663084

// 0x00534A70
mcNetManager::~mcNetManager()
{
	delete Ambients;
	delete Settings;
	if (netIO::IsOpen())
		netIO::Close();
	KillAll();
}

// 0x00534AE0
void mcNetManager::Destroy()
{
	delete NetManagerOwner;
	NetManagerOwner = 0;
	NETMGR = 0;
}

// 0x00534B10
void mcNetManager::ReceivePacket(netPacket *packet, int peer)
{
	switch (packet->Command) {
	case MCNET_INPUT:
		HandleInput((mcInputPacket *)packet, peer);
		break;
	case MCNET_PLAYER:
		HandlePlayer((mcPlayerPacket *)packet, peer);
		break;
	case MCNET_PLAYER_AND_INPUT:
		HandlePlayerAndInput((mcPlayerAndInputPacket *)packet, peer);
		break;
	case MCNET_TEAM_REQUEST:
		HandleTeamRequest((mcTeamRequestPacket *)packet, peer);
		break;
	case MCNET_RACE_CONFIG:
		HandleRaceConfig((mcRaceConfigPacket *)packet, peer);
		break;
	case MCNET_PAUSE_SIMULATION:
		HandlePause((mcPausePacket *)packet, peer);
		break;
	case MCNET_RESUME_SIMULATION:
		HandleResume((mcPausePacket *)packet, peer);
		break;
	case MCNET_COMPLAINT:
		HandleComplaint((mcComplaintPacket *)packet, peer);
		break;
	case MCNET_GAME_STATE:
		HandleGameState((mcStatePacket *)packet, peer);
		break;
	case MCNET_RACE_STATE:
		HandleRaceState((mcStatePacket *)packet, peer);
		break;
	case MCNET_CHECKPOINT:
		HandleCheckpoint((mcCheckpointPacket *)packet, peer);
		break;
	case MCNET_RESET_FLAG:
		HandleResetFlag((mcResetFlagPacket *)packet, peer);
		break;
	case MCNET_PICKUP_FLAG:
		HandlePickupFlag((mcPickupFlagPacket *)packet, peer);
		break;
	case MCNET_RETURN_FLAG:
		HandleReturnFlag((mcReturnFlagPacket *)packet, peer);
		break;
	case MCNET_DROP_FLAG:
		HandleDropFlag((mcDropFlagPacket *)packet, peer);
		break;
	case MCNET_SWAP_FLAG:
		HandleSwapFlag((mcSwapFlagPacket *)packet, peer);
		break;
	case MCNET_SHOOT_PLAYER:
		HandleShootPlayer((mcShootPlayerPacket *)packet, peer);
		break;
	case MCNET_SWAP_AND_TRIGGER:
		HandleSwapAndTriggerPickup((mcSwapAndTriggerPacket *)packet, peer);
		break;
	case MCNET_PLAYER_CONFIG:
		HandlePlayerConfig((mcPlayerConfigPacket *)packet, peer);
		break;
	case MCNET_AMBIENTS:
		HandleAmbients((mcAmbientsPacket *)packet, peer);
		break;
	case MCNET_HEARTBEAT:
		HandleHeartbeat((mcHeartbeatPacket *)packet, peer);
		break;
	case MCNET_PLAYER_DAMAGE:
		HandlePlayerDamage((mcPlayerDamagePacket *)packet, peer);
		break;
	case MCNET_PICKUP:
		HandlePickup((mcPickupPacket *)packet, peer);
		break;
	case MCNET_CHAT:
		HandleChat((mcChatPacket *)packet, peer);
		break;
	case MCNET_NAT_START:
		HandleNatStart((mcNatStartPacket *)packet, peer);
		break;
	case MCNET_NAT_STOP:
		HandleNatStop((mcNatStopPacket *)packet, peer);
		break;
	case MCNET_NAT_RESULT:
		HandleNatResult((mcNatResultPacket *)packet, peer);
		break;
	case MCNET_CONNECTION_STATUS:
		HandleConnectionStatus(packet, peer);
		break;
	case MCNET_CUSTOM_RACE:
		HandleCustomRace((mcCustomRacePacket *)packet, peer);
		break;
	case MCNET_START_COUNTDOWN:
		HandleStartCountdown(packet, peer);
		break;
	case MCNET_STOP_COUNTDOWN:
		HandleStopCountdown(packet, peer);
		break;
	default:
		Errorf("mcNetManager::ReceivePacket() unrecognized message %d", packet->Command);
		break;
	}
}

// 0x00534DF0
bool mcNetManager::IsNatDone()
{
	if (PairState == PAIR_ALL_DONE) {
		for (int i = 0; i < MaxPeers; i++) {
			if (IsValid(i) && Peers[i].Unknown5C)
				return false;
		}
		return true;
	}
	return false;
}

// 0x00534E40
void mcNetManager::HandleNatStart(mcNatStartPacket *packet, int peer)
{
	if (peer || MyIndex == 0)
		return;
	if (NatState == NAT_RUNNING) {
		Errorf("mcNetManager::HandleNatStart - already doing NAT negotiation");
		return;
	}
	if (MyIndex == packet->Peers[0]) {
		NatIndex = 0;
		NatPeer = packet->Peers[1];
	} else if (MyIndex == packet->Peers[1]) {
		NatIndex = 1;
		NatPeer = packet->Peers[0];
	} else
		return;
	NatCookie = packet->Cookie;
	NatState = NAT_RUNNING;
	if (p_mcLobby) {
		if (LocalRandom.irand(0, 99) < FailNat) {
			Errorf("Intentionally failing NAT negotiation with peer %d", NatPeer);
			NatCookie += LocalRandom.irand(0, 9999);
		}
		p_mcLobby->BeginNat(NatCookie, NatIndex == 1, (void *)NatPeer);
	} else
		Errorf("mcNetManager::HandleNatStart - mcLobby::GetInstance()==0");
}

// 0x00534F50
void mcNetManager::HandleNatStop(mcNatStopPacket *packet, int peer)
{
	if (MyIndex && peer == 0) {
		if (NatState != NAT_RUNNING) {
			Warningf("mcNetManager::HandleNatStop - not running");
			return;
		}
		if (packet->Peer == MyIndex) {
			p_mcLobby->StopNat(NatCookie);
			NatState = NAT_IDLE;
		}
	}
}

// 0x00534FB0
void mcNetManager::HandleNatResult(mcNatResultPacket *packet, int peer)
{
	if (peer == 0 || MyIndex != 0)
		return;
	if (PairState != PAIR_WAITING && PairState != PAIR_ONE_SUCCEEDED && PairState != PAIR_ONE_FAILED) {
		Warningf("mcNetManager::HandleNatResult - state is %d", PairState);
		return;
	}
	if ((PairPeers[0] != peer && PairPeers[1] != peer) || !Unknown68)
		return;

	switch (packet->Result) {
	case mcNatResultPacket::SUCCESS:
		Displayf("mcNetManager::HandleNatResult - Success");
		break;
	case mcNatResultPacket::INIT_TIMEOUT:
		Displayf("mcNetManager::HandleNatResult - Init Timeout");
		break;
	case mcNatResultPacket::UNKNOWN_ERROR:
		Displayf("mcNetManager::HandleNatResult - Unknown Error");
		break;
	case mcNatResultPacket::DEADBEAT_PARTNER:
		Displayf("mcNetManager::HandleNatResult - Deadbeat Partner");
		break;
	}

	if (packet->Result == mcNatResultPacket::SUCCESS) {
		netAddress address(SwapBytes(packet->IP), SwapBytes(packet->Port));
		if (PairPeers[0] == peer) {
			PairAddresses[1].Set(address.GetIP(), address.GetPort());
			Peers[PairPeers[0]].ConnectedMask |= 1 << PairPeers[1];
			if (PairState == PAIR_WAITING)
				PairState = PAIR_ONE_SUCCEEDED;
			else {
				if (PairState == PAIR_ONE_SUCCEEDED) {
					SendNewJoinTo(PairPeers[0], PairPeers[1], PairAddresses[1]);
					SendNewJoinTo(PairPeers[1], PairPeers[0], PairAddresses[0]);
				}
				PairState = PAIR_NEXT;
			}
		} else if (PairPeers[1] == peer) {
			PairAddresses[0].Set(address.GetIP(), address.GetPort());
			Peers[PairPeers[1]].ConnectedMask |= 1 << PairPeers[0];
			if (PairState == PAIR_WAITING)
				PairState = PAIR_ONE_SUCCEEDED;
			else {
				if (PairState == PAIR_ONE_SUCCEEDED) {
					SendNewJoinTo(PairPeers[0], PairPeers[1], PairAddresses[1]);
					SendNewJoinTo(PairPeers[1], PairPeers[0], PairAddresses[0]);
				}
				PairState = PAIR_NEXT;
			}
		}
	} else if (PairState == PAIR_ONE_SUCCEEDED) {
		PairState = PAIR_NEXT;
	} else if (PairState == PAIR_ONE_FAILED) {
		if (PairPeers[0] == peer) {
			Peers[PairPeers[0]].ConnectedMask |= 1 << PairPeers[1];
			Peers[PairPeers[0]].Unknown5C |= 1 << PairPeers[1];
			Peers[PairPeers[1]].ConnectedMask |= 1 << PairPeers[0];
			Peers[PairPeers[1]].Unknown5C |= 1 << PairPeers[0];
		} else if (PairPeers[1] == peer) {
			Peers[PairPeers[0]].ConnectedMask |= 1 << PairPeers[1];
			Peers[PairPeers[0]].Unknown5C |= 1 << PairPeers[1];
			Peers[PairPeers[1]].ConnectedMask |= 1 << PairPeers[0];
			Peers[PairPeers[1]].Unknown5C |= 1 << PairPeers[0];
		}
		PairState = PAIR_NEXT;
	} else if (PairState == PAIR_WAITING) {
		if (PairPeers[0] == peer) {
			SendNatStop(PairPeers[1]);
			Peers[PairPeers[0]].ConnectedMask |= 1 << PairPeers[1];
			Peers[PairPeers[0]].Unknown5C |= 1 << PairPeers[1];
			Peers[PairPeers[1]].ConnectedMask |= 1 << PairPeers[0];
			Peers[PairPeers[1]].Unknown5C |= 1 << PairPeers[0];
		} else if (PairPeers[1] == peer) {
			SendNatStop(PairPeers[0]);
			Peers[PairPeers[0]].ConnectedMask |= 1 << PairPeers[1];
			Peers[PairPeers[0]].Unknown5C |= 1 << PairPeers[1];
			Peers[PairPeers[1]].ConnectedMask |= 1 << PairPeers[0];
			Peers[PairPeers[1]].Unknown5C |= 1 << PairPeers[0];
		}
		PairState = PAIR_NEXT;
	}
	UpdateConnections();
}

// 0x00535340
void mcNetManager::SendNatStart(int client, int server, int cookie)
{
	mcNatStartPacket packet;
	packet.Cookie = cookie;
	packet.Peers[0] = (unsigned char)client;
	packet.Peers[1] = (unsigned char)server;
	packet.PublicIPs[0] = SwapBytes(Peers[client].PublicAddress.GetIP());
	packet.PublicIPs[1] = SwapBytes(Peers[server].PublicAddress.GetIP());
	packet.LocalIPs[0] = SwapBytes(Peers[client].LocalAddress.GetIP());
	packet.LocalIPs[1] = SwapBytes(Peers[server].LocalAddress.GetIP());
	packet.Ports[0] = SwapBytes(Peers[client].LocalAddress.GetPort());
	packet.Ports[1] = SwapBytes(Peers[server].LocalAddress.GetPort());
	SendRel(&packet, (1 << client) | (1 << server));
}

// 0x00535550
void mcNetManager::SendNatStop(int peer)
{
	mcNatStopPacket packet;
	packet.Peer = (unsigned char)peer;
	SendRel(&packet, 1 << peer);
}

// 0x005355A0
void mcNetManager::ShutdownNat()
{
	if (p_mcLobby)
		p_mcLobby->ShutdownNat();
	else
		Warningf("mcNetManager::ShutdownNat() - mcLobby doesn't exist");
}

// 0x005355C0
void mcNetManager::HandleQueryHosts(netPacket *packet, const netAddress &from)
{
	if (AnswersQueries && !Closed)
		netPeerManager::HandleQueryHosts(packet, from);
}

// 0x005355E0
int mcNetManager::HandleRequestJoin(netRequestJoinPacket *packet, const netAddress &from)
{
	if (PairState == PAIR_WAITING || PairState == PAIR_ONE_SUCCEEDED || PairState == PAIR_ONE_FAILED) {
		Warningf("Ignoring PEER_JOIN_REQUEST because we're waiting on NAT negotiation");
		return -1;
	}
	return netPeerManager::HandleRequestJoin(packet, from);
}

// 0x00535610
bool mcNetManager::HandleNewJoin(netNewJoinPacket *packet, const netAddress &from)
{
	if (from == Peers[0].Address) {
		NextRace.Players[packet->PeerIndex].Unknown2C = packet->Unknown68 & 1;
		return netPeerManager::HandleNewJoin(packet, from);
	}
	return true;
}

// 0x00535670
void mcNetManager::AddPeer(int peer, const netAddress &from, const netAddress &address)
{
	if (from == Peers[0].Address) {
		Peers[peer].Address = address;
		ValidMask |= 1 << peer;
	}
}

// 0x005356D0
int mcNetManager::GetPeerJoinFlags(int peer)
{
	return NextRace.Players[peer].FUN_00540710() ? 1 : 0;
}

// 0x005356F0
void mcNetManager::SendNewJoinTo(int to, int peer, const netAddress &address)
{
	netPeer &joined = Peers[peer];
	netNewJoinPacket packet;
	packet.Command = PEER_NEW_JOIN;
	packet.PeerIndex = (unsigned char)peer;
	packet.IP = SwapBytes(address.GetIP());
	packet.Port = SwapBytes(address.GetPort());
	packet.Unknown68 = GetPeerJoinFlags(peer);
	CopyName(packet.Name, joined.Name);
	packet.Key = Peers[peer].PublicKey;
	SendRel(&packet, 1 << to);
}

// Those behind the same router get the local address. The others need a NAT negotiation if there is one, see UpdateConnections.
// 0x00535830
void mcNetManager::SendNewJoin(int peer)
{
	for (int i = 1; i < MaxPeers; i++) {
		if (!IsValid(i) || i == peer)
			continue;
		if (Peers[i].LocalAddress.GetIP()) {
			if (Peers[i].PublicAddress.GetIP() == Peers[peer].PublicAddress.GetIP()) {
				netAddress address;
				address = Peers[peer].LocalAddress;
				SendNewJoinTo(i, peer, address);
				Peers[i].ConnectedMask |= 1 << peer;
				address = Peers[i].LocalAddress;
				SendNewJoinTo(peer, i, address);
				Peers[peer].ConnectedMask |= 1 << i;
			}
		} else if (!Unknown68 && !Peers[peer].LocalAddress.GetIP()) {
			netAddress address;
			address = Peers[peer].PublicAddress;
			SendNewJoinTo(i, peer, address);
			Peers[i].ConnectedMask |= 1 << peer;
			address = Peers[i].PublicAddress;
			SendNewJoinTo(peer, i, address);
			Peers[peer].ConnectedMask |= 1 << i;
		}
	}
}

// 0x00535AD0
void mcNetManager::PeerJoined(int peer)
{
	netPeerManager::PeerJoined(peer);
	if (MyIndex == peer) {
		SetPhase(PHASE_STAGING);
		Players[0].HeartbeatReceived = Clock;
		Players[0].HeartbeatSent = Clock;
	}
	Players[peer].HeartbeatReceived = Clock;
	Players[peer].HeartbeatSent = Clock;
	if (MyIndex == 0 && Unknown68 && PairState == PAIR_ALL_DONE)
		PairState = PAIR_NEXT;
}

// 0x00535B50
void mcNetManager::PeerLeft(int peer, int reason, const wchar_t *name, bool wasHost)
{
	if (MyIndex == 0 && peer > 0 && (PairState == PAIR_WAITING || PairState == PAIR_ONE_SUCCEEDED || PairState == PAIR_ONE_FAILED)) {
		if (peer == PairPeers[0]) {
			SendNatStop(PairPeers[1]);
			PairState = PAIR_NEXT;
		} else if (peer == PairPeers[1]) {
			SendNatStop(PairPeers[0]);
			PairState = PAIR_NEXT;
		}
	}
	if (MyIndex < 0)
		Reset();
	else
		Players[peer].Reset();
	netPeerManager::PeerLeft(peer, reason, name, wasHost);
}

// 0x00535BF0
void mcNetManager::PhaseStarted(int phase)
{
	for (int i = 0; i < MaxPeers; i++) {
		Players[i].HeartbeatSent = Clock;
		Players[i].HeartbeatReceived = Clock;
	}
}

// 0x00535BF0
void mcNetManager::PhaseGone(int phase)
{
	for (int i = 0; i < MaxPeers; i++) {
		Players[i].HeartbeatSent = Clock;
		Players[i].HeartbeatReceived = Clock;
	}
}

// 0x00535CC0
void mcNetManager::Reset()
{
	Displayf("Inside mcNetManager::Reset() - don't call this twice");
	Clock = coreGetTime();
	Frames = 0;
	for (int i = 0; i < MaxPeers; i++) {
		Players[i].Unknown04 = 0;
		Players[i].HeartbeatReceived = Clock;
		Players[i].HeartbeatSent = Clock;
		Players[i].StartClock = 0;
	}
	StartClock = Clock;
	NatCookie = 0;
	PairCookie = 0;
	NatIndex = -1;
	NatPeer = -1;
	NatState = NAT_IDLE;
	PairPeers[0] = PairPeers[1] = -1;
	PairState = PAIR_ALL_DONE;
	netPeerManager::Reset();
}

// 0x00535D60
void mcNetManager::RemovePeer(int peer)
{
	Players[peer].Reset();
	netPeerManager::RemovePeer(peer);
}

// 0x00535D90
void mcNetManager::Join(const netAddress &host, const wchar_t *name, unsigned long long unknown3, int unknown5, const char *password)
{
	netPeerManager::Join(host, name, unknown3, unknown5, password);
}

// 0x00535DC0
void mcNetManager::SetPeerName(int peer, const wchar_t *name)
{
	netPeerManager::SetPeerName(peer, name);
}

// 0x00535DD0
void mcNetManager::SearchHosts()
{
	QueryHosts();
	SearchTime = datTimeManager::GetElapsedTime();
}

// 0x00535DF0
void mcNetManager::WaitForSync(int phase)
{
	if (MyIndex < 0)
		return;
	Displayf("Inside mcNetManager::WaitForSync(%s) - CurrentPhase is %s, StartingPhase is %s", GetPhaseName(phase), GetPhaseName(Phase),
		GetPhaseName(StartingPhase));
	Update();
	if (MyIndex < 0)
		return;

	bool ready = false;
	int count = 0;
	if (Phase == phase)
		return;
	if (MyIndex == 0) {
		if (StartingPhase != phase) {
			int timeout = 10000;
			if (phase == PHASE_READY)
				timeout = (datArgParser::Get("slowload") || datArgParser::Get("slowloads") ? 200000 : 25000) + 10000;
			else if (phase == PHASE_LOADING_GAME)
				timeout = 5000;
			StartPhase(phase, timeout, 5000);
		}
		ready = true;
	}

	int timeout = datArgParser::Get("slowload") || datArgParser::Get("slowloads") ? 200000 : 25000;
	if (LoadingScreenAnimates)
		timeout += 10000;
	unsigned int end = coreGetTime() + timeout;

	bool iconStarted = false;
	if ((!LoadingIconActive || KeepLoadingIcon) && LoadingScreenAnimates) {
		StartLoadingIcon();
		iconStarted = true;
	}
	while (true) {
		if (StartingPhase) {
			if (StartingPhase != phase)
				Errorf("\n\n\nExpected starting %s, got %s\n\n\n", GetPhaseName(phase), GetPhaseName(StartingPhase));
			if (!ready) {
				PhaseReady(phase);
				ready = true;
			}
		}
		if (Phase == phase)
			break;
		if (MyIndex && phase == PHASE_READY && Phase == PHASE_LOADING_GAME && (coreGetTime() > end || !NetworkAvailable)) {
			Errorf("The host hasn't started PHASE_LOADING_GAME yet so I'm quitting");
			Quit(QUIT_NOT_RESPONDING);
			break;
		}
		if (count == 0)
			Displayf("Waiting for peers...");
		count = (count + 1) % 100;
		Timer::Sleep(33);
		Update();
		if (LoadingIconActive && !KeepLoadingIcon)
			DrawLoadingIcon();
	}
	if (iconStarted)
		StopLoadingIcon(false);
}

// 0x00536040
void mcNetManager::Update()
{
	Clock = coreGetTime();
	netPeerManager::Update();
	if (MyIndex >= 0 && Phase == PHASE_READY)
		Frames++;
	UpdateHeartbeats();
}

// 0x00536080
void mcNetManager::UpdateTraffic()
{
	netPeerManager::UpdateTraffic();
}

// 0x00536090
void mcNetManager::UpdatePeerTraffic(int peer, float seconds, const float *weights)
{
	netPeerManager::UpdatePeerTraffic(peer, seconds, weights);
	Players[peer].UpdatePing(seconds, weights);
}

// 0x005360D0
const netAddress &mcNetManager::GetPeerAddress(int peer)
{
	return Peers[peer].Address;
}

// 0x005360F0
int mcNetManager::GetVersion()
{
	return 0x2160117;
}

// 0x00536100
int mcNetManager::GetConnection(int peer)
{
	if (!IsValid(peer))
		return CONNECTION_NONE;
	if (Peers[peer].Unknown5C)
		return CONNECTION_ERROR;
	if (MyIndex == 0 && Peers[peer].ConnectedMask != ValidMask)
		return CONNECTION_PENDING;
	return CONNECTION_OK;
}


inline int GetRandomNumber()
{
	int number = LocalRandom.irand() & 0xff;
	number |= (LocalRandom.irand() & 0xff) << 8;
	number |= (LocalRandom.irand() & 0xff) << 16;
	number |= LocalRandom.irand() << 24;
	return number;
}

// 0x00536160
void mcNetManager::UpdateConnections()
{
	if (!Unknown68)
		return;
	if (MyIndex == 0) {
		switch (PairState) {
		case PAIR_NONE:
		case PAIR_ALL_DONE:
			break;
		case PAIR_WAITING: {
			static int count;
			if (count == 0)
				Displayf("NAT Negotiation mode between peer %d and peer %d", PairPeers[0], PairPeers[1]);
			count = (count + 1) % 30;
			break;
		}
		case PAIR_ONE_SUCCEEDED: {
			static int count;
			if (count == 0)
				Displayf("NAT Negotiation mode between peer %d and peer %d partially succeeded", PairPeers[0], PairPeers[1]);
			count = (count + 1) % 15;
			break;
		}
		case PAIR_ONE_FAILED: {
			static int count;
			if (count == 0)
				Displayf("NAT Negotiation mode between peer %d and peer %d partially failed", PairPeers[0], PairPeers[1]);
			count = (count + 1) % 15;
			break;
		}
		default: {
			int i, j;
			for (i = 1; i < MaxPeers; i++) {
				if (IsValid(i)) {
					unsigned int missing = ValidMask & ~Peers[i].ConnectedMask;
					if (missing) {
						for (j = 1; j < MaxPeers; j++) {
							if ((missing & (1 << j)) && i != j) {
								Displayf("Must initiate NAT negotiation between peer %d and peer %d", i, j);
								PairCookie = GetRandomNumber();
								PairPeers[0] = i;
								PairPeers[1] = j;
								PairAddresses[0].Reset();
								PairAddresses[1].Reset();
								PairState = PAIR_WAITING;
								SendNatStart(i, j, PairCookie);
								return;
							}
						}
					}
				}
			}
			// Whoever cannot reach two of the others has to go.
			for (i = 1; i < MaxPeers; i++) {
				if (IsValid(i)) {
					int failed = 0;
					for (j = 1; j < MaxPeers; j++) {
						if (IsValid(j) && (ValidMask & Peers[j].Unknown5C & Peers[j].ConnectedMask & (1 << i)))
							failed++;
					}
					if (failed > 1)
						Eject(i, QUIT_NOT_RESPONDING);
				}
			}
			PairState = PAIR_ALL_DONE;
			break;
		}
		}
	} else {
		switch (NatState) {
		case NAT_NONE:
			break;
		case NAT_RUNNING: {
			static int count;
			if (count == 0)
				Displayf("NAT Negotiation mode with peer %d", NatPeer);
			count = (count + 1) % 30;
			break;
		}
		default:
			break;
		}
	}
}

// 0x005364F0
void mcNetManager::BeginNat(int cookie, void *user)
{
	if (p_mcLobby)
		p_mcLobby->BeginNat(cookie, false, user);
}

// 0x00536510
void mcNetManager::HandleNegotiateCompleted(int result, const netAddress &from, void *user)
{
	if (NatState != NAT_RUNNING) {
		Errorf("mcNetManager::HandleNegotiateCompleted - unexpected");
		return;
	}
	mcNatResultPacket packet;
	packet.ValidMask = ValidMask;
	packet.Cookie = NatCookie;
	packet.IP = SwapBytes(from.GetIP());
	packet.Port = SwapBytes(from.GetPort());
	switch (result) {
	case mcLobby::NatSuccess:
		packet.Result = mcNatResultPacket::SUCCESS;
		NatState = NAT_IDLE;
		break;
	case mcLobby::NatInitTimeout:
		Errorf("Unable to communicate with NAT negotiation server");
		NatState = NAT_IDLE;
		packet.Result = mcNatResultPacket::INIT_TIMEOUT;
		break;
	case mcLobby::NatPingTimeout:
		Errorf("NAT negotiation failed - ping to guessed port didn't get response");
		packet.Result = mcNatResultPacket::PING_TIMEOUT;
		NatState = NAT_IDLE;
		break;
	case mcLobby::NatUnknownError:
		Errorf("Unknown error with NAT negotiation server");
		packet.Result = mcNatResultPacket::UNKNOWN_ERROR;
		NatState = NAT_IDLE;
		break;
	case mcLobby::NatDeadbeatPartner:
		Errorf("Partner did not register with the NAT server");
		packet.Result = mcNatResultPacket::DEADBEAT_PARTNER;
		NatState = NAT_IDLE;
		break;
	default:
		NatState = NAT_IDLE;
		break;
	}
	SendRel(&packet, 1);
}

// 0x00536670
void mcNetManager::SendRaceConfig(int reason, int mask)
{
	mcRaceConfigPacket packet;
	packet.Reason = (unsigned char)reason;
	packet.Mode = (unsigned char)GameMode;
	packet.City = (unsigned char)NextRace.City;
	packet.TimeOfDay = (unsigned char)NextRace.TimeOfDay;
	packet.Weather = (unsigned char)NextRace.Weather;
	packet.RaceType = (unsigned char)NextRace.RaceType;
	packet.Unknown038 = NextRace.Unknown038;
	packet.NumPlayers = (unsigned char)NextRace.NumPlayers;
	packet.TeamMode = (unsigned char)NextRace.Teams;
	packet.WeaponMode = (unsigned char)NextRace.WeaponMode;
	packet.NumDrops = (unsigned char)NextRace.NumDrops;
	packet.TimeLimit = (unsigned char)NextRace.TimeLimit;
	packet.Unknown030 = (unsigned char)NextRace.AllowedCars;
	packet.Unknown160 = NextRace.Unknown160;
	packet.Flags = (NextRace.UseCpvs ? 0x10 : 0) | (NextRace.Unknown164 ? 0x08 : 0) | (NextRace.Unknown163 ? 0x04 : 0) | (NextRace.Unknown162 ? 0x02 : 0) |
		(NextRace.Unknown161 ? 0x01 : 0) | (NextRace.Unknown039 ? 0x20 : 0) | (NextRace.Unknown02C ? 0x40 : 0);
	strcpy(packet.RaceName, NextRace.RaceName);
	for (int i = 0; i < mcRaceConfig::MaxPlayers; i++) {
		packet.Cars[i] = (unsigned char)NextRace.Players[i].Car;
		packet.Paints[i] = NextRace.Players[i].Paint;
		packet.SetTeam((unsigned char)i, NextRace.Players[i].Team);
	}
	SendRel(&packet, mask & ~1);
}

// 0x005368D0
void mcNetManager::DisplayMessage(const char *text, int player, const char *name)
{
	if (name)
		Displayf("%s: %s", name, text);
	else
		Displayf("%s", text);
}

// 0x00536910
void mcNetManager::SendCarState(int player, const mcCarState &state, const mcInputState &input)
{
	if (SendInterval) {
		if (LastTime < Time && LastTime) {
			SendTimer += Time - LastTime;
			if (SendTimer >= SendInterval)
				SendTimer = 0;
		} else
			SendTimer = 0;
		if (SendTimer == 0) {
			mcPlayerAndInputPacket packet;
			packet.Command = MCNET_PLAYER_AND_INPUT;
			packet.Size = sizeof(packet);
			packet.State = state;
			packet.Input = input;
			Send(&packet, ~(1 << NETMGR->MyIndex));
		}
	}
}

// 0x005369D0
void mcNetManager::SendPause()
{
	mcPausePacket packet(MCNET_PAUSE_SIMULATION);
	packet.Player = (unsigned char)GetMyIndex();
	if (MyIndex == 0)
		HandlePause(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00536A20
void mcNetManager::SendResume()
{
	mcPausePacket packet(MCNET_RESUME_SIMULATION);
	packet.Player = (unsigned char)GetMyIndex();
	if (MyIndex == 0)
		HandleResume(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00536A70
void mcNetManager::SendComplaint(int player)
{
	mcComplaintPacket packet;
	packet.Player = (unsigned char)player;
	SendRel(&packet, 1);
}

// 0x00536AB0
void mcNetManager::SendGameState(int state)
{
	mcStatePacket packet(MCNET_GAME_STATE);
	packet.State = (unsigned char)state;
	if (MyIndex == 0)
		HandleGameState(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00536B00
void mcNetManager::SendRaceState(int state)
{
	mcStatePacket packet(MCNET_RACE_STATE);
	packet.State = (unsigned char)state;
	if (MyIndex == 0)
		HandleRaceState(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00536B50
void mcNetManager::SendCheckpoint(int player, int checkpoint, float time)
{
	if (MyIndex != player)
		return;
	mcCheckpointPacket packet;
	packet.Player = (unsigned char)GetMyIndex();
	packet.Checkpoint = (unsigned char)checkpoint;
	packet.Time = time;
	packet.Clock = Clock;
	if (MyIndex == 0)
		HandleCheckpoint(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00536BD0
void mcNetManager::SendResetFlag(int route, float time)
{
	mcResetFlagPacket packet;
	packet.Time = time;
	packet.Clock = Clock;
	packet.Unknown1D = (unsigned char)route;
	if (MyIndex == 0)
		HandleResetFlag(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00536C40
void mcNetManager::SendPickupFlag(int player, float time)
{
	if (MyIndex != player)
		return;
	mcPickupFlagPacket packet;
	packet.Player = (unsigned char)GetMyIndex();
	packet.Time = time;
	packet.Clock = Clock;
	if (MyIndex == 0)
		HandlePickupFlag(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00536CB0
void mcNetManager::SendReturnFlag(int player, float holdTime, float time, bool delivered)
{
	if (player != -1 && MyIndex != player)
		return;
	mcReturnFlagPacket packet;
	packet.Player = (signed char)player;
	packet.Delivered = delivered;
	packet.HoldTime = holdTime;
	packet.Time = time;
	packet.Clock = Clock;
	packet.Command = MCNET_RETURN_FLAG;
	packet.Size = sizeof(packet);
	if (delivered)
		AddFlagPoints(10, RACEMGR->Race->Type);
	if (MyIndex == 0)
		HandleReturnFlag(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00536D60
void mcNetManager::SendDropFlag(int player, const Vector3 &position, float time)
{
	if (MyIndex != player && player >= 0)
		return;
	mcDropFlagPacket packet;
	packet.Player = (signed char)player;
	packet.Position = position;
	packet.Time = time;
	packet.Clock = Clock;
	if (MyIndex == 0)
		HandleDropFlag(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00536DF0
void mcNetManager::SendSwapFlag(int from, int to, float holdTime, float time)
{
	if (MyIndex != from)
		return;
	mcSwapFlagPacket packet;
	packet.From = (unsigned char)GetMyIndex();
	packet.To = (unsigned char)to;
	packet.HoldTime = holdTime;
	packet.Time = time;
	packet.Clock = Clock;
	if (MyIndex == 0)
		HandleSwapFlag(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00536E70
void mcNetManager::SendShootPlayer(int player, int target, int powerup, float time)
{
	if (MyIndex != player)
		return;
	mcShootPlayerPacket packet;
	packet.Player = (unsigned char)GetMyIndex();
	packet.Target = (unsigned char)target;
	packet.Powerup = (unsigned char)powerup;
	packet.Time = time;
	packet.Clock = Clock;
	if (MyIndex == 0)
		HandleShootPlayer(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00536EF0
void mcNetManager::SendSwapAndTrigger(int player, int target, int powerup, float time)
{
	if (MyIndex != player)
		return;
	mcSwapAndTriggerPacket packet;
	packet.Player = (unsigned char)player;
	packet.Target = (unsigned char)target;
	packet.Powerup = (unsigned char)powerup;
	packet.Time = time;
	packet.Clock = Clock;
	if (MyIndex == 0)
		HandleSwapAndTriggerPickup(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00536F70
void mcNetManager::SendPlayerDamage(int player, const mcDamageState &damage, const Vector3 &position)
{
	if (MyIndex != player)
		return;
	mcPlayerDamagePacket packet;
	packet.Player = (unsigned char)GetMyIndex();
	packet.Damage = damage;
	packet.Position = position;
	if (MyIndex == 0)
		HandlePlayerDamage(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00537000
void mcNetManager::SendPickup(int player, int pickUp, int powerup)
{
	if (MyIndex != player)
		return;
	mcPickupPacket packet;
	packet.Player = (unsigned char)GetMyIndex();
	packet.PickUp = (unsigned char)pickUp;
	packet.Powerup = powerup;
	if (MyIndex == 0)
		HandlePickup(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00537070
void mcNetManager::SendChat(int length, int player, const char *text)
{
	mcChatPacket packet;
	packet.Player = (unsigned char)GetMyIndex();
	packet.To = (signed char)player;
	strcpy(packet.Text, text);
	packet.Length = (unsigned char)length;
	packet.Command = MCNET_CHAT;
	packet.Size = sizeof(packet);
	if (MyIndex == 0)
		HandleChat(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x005370F0
void mcNetManager::SendEditorRace(const mcEditorRace *race)
{
	mcCustomRacePacket packet;
	packet.Race = *race;
	SendRel(&packet, ~1u);
}

// 0x00537140
void mcNetManager::SendStartCountdown()
{
	if (MyIndex == 0) {
		netPacket packet(MCNET_START_COUNTDOWN, sizeof(netPacket));
		SendRel(&packet, ~1u);
	}
}

// 0x00537180
void mcNetManager::SendStopCountdown()
{
	if (MyIndex == 0) {
		netPacket packet(MCNET_STOP_COUNTDOWN, sizeof(netPacket));
		SendRel(&packet, ~1u);
	}
}

// 0x005371C0
void mcNetManager::SendTeamRequest()
{
	TeamRequest++;
	mcTeamRequestPacket packet;
	packet.Request = TeamRequest;
	if (MyIndex == 0)
		HandleTeamRequest(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00537220
void mcNetManager::SendPlayerConfig(int car, int paint, int what)
{
	mcPlayerConfigPacket packet;
	packet.What = (unsigned char)what;
	packet.Player = (unsigned char)GetMyIndex();
	packet.Car = (unsigned char)car;
	packet.Paint = (unsigned char)paint;
	if (MyIndex == 0)
		HandlePlayerConfig(&packet, 0);
	else
		SendRel(&packet, 1);
}

// 0x00537290
void mcNetManager::SendAmbientEvents(bool now)
{
	if (!now) {
		if (NumAmbientEvents < mcAmbientsPacket::MaxEvents)
			return;
		Warningf("Flushing Ambient Requests prematurely");
	}
	if (NumAmbientEvents) {
		Ambients->Command = MCNET_AMBIENTS;
		Ambients->Size = (unsigned short)(sizeof(*Ambients) - sizeof(Ambients->Events) + NumAmbientEvents * sizeof(mcAmbientEvent));
		Ambients->Clock = Clock;
		NumAmbientEvents = 0;
		SendRel(Ambients, ~1u);
	}
}

// 0x00537310
void mcNetManager::SendHeartbeat(int peer)
{
	mcHeartbeatPacket packet;
	packet.Clock = Clock;
	packet.Echo = 0;
	packet.StartClock = StartClock;
	Send(&packet, 1 << peer);
}

// 0x00537370
int GetTimeSince(unsigned int now, unsigned int time, int peer)
{
	return now - time;
}

// 0x00537380
mcNetManager::mcNetManager(unsigned short port, int maxSendBuffers) : netPeerManager(port, maxSendBuffers), SearchTime(-1000.0f)
{
	netIO::Init(port, port);
	Displayf("Starting Network...");
	netIO::Open(0);
	Settings = NEW mcNetSettings;
	Frames = 0;
	for (int i = 0; i < MaxPeers; i++) {
		Players[i].Index = i;
		Players[i].Smoothing.Settings = Settings;
	}
	Clock = 0;
	StartClock = 0;
	SendTimer = 0;
	Ambients = (mcAmbientsPacket *)NEW char[MaxPacketSize];
	memset((void *)Ambients, 1, MaxPacketSize);
	NumAmbientEvents = 0;
	GameSpyReady = false;
	PointsDone = false;
	AnswersQueries = true;
	Heartbeats = true;
	if (datArgParser::Get("noheartbeat") || datArgParser::Get("noheartbeats"))
		Heartbeats = false;
	NatCookie = 0;
	NatIndex = -1;
	NatPeer = -1;
	NatState = NAT_IDLE;
	if (datArgParser::Get("failnat"))
		datArgParser::Get("failnat", 0, FailNat);
	else
		FailNat = 0;
	PairCookie = 0;
	PairPeers[0] = PairPeers[1] = -1;
	PairAddresses[0].Reset();
	PairAddresses[1].Reset();
	PairState = PAIR_ALL_DONE;
	LoadingScreenAnimates = true;
}

// 0x00537640
bool mcNetManager::SendRel(netPacket *packet, unsigned int mask)
{
	if (netPeerManager::SendRel(packet, mask))
		return true;
	if (MyIndex == -1 && mask != 1)
		return false;
	for (int i = 0; i < MaxPeers; i++) {
		if ((ValidMask & (mask & (1 << i))) && Peers[i].SendQueue.GetCount() == SendQueueSize) {
			if (MyIndex == 0) {
				Errorf("Send Queue to peer %d filled up; ejecting peer %d", i, i);
				Eject(i, QUIT_NOT_RESPONDING);
			} else if (i == 0) {
				Errorf("Send Queue to host filled up; quitting");
				Quit(QUIT_NOT_RESPONDING);
			} else
				Errorf("Send Queue to peer %d filled up.", i);
		}
	}
	return false;
}

// 0x005376F0
void mcNetManager::HandleHeartbeat(mcHeartbeatPacket *packet, int peer)
{
	if (packet->Echo) {
		Players[peer].StartClock = packet->StartClock;
		Players[peer].Ping = GetTimeSince(Clock, packet->Echo, peer);
		Players[peer].HeartbeatReceived = Clock;
	} else {
		mcHeartbeatPacket answer;
		answer.Echo = packet->Clock;
		answer.StartClock = StartClock;
		answer.Clock = Clock;
		Send(&answer, 1 << peer);
	}
}


// 0x005377A0
void mcNetManager::UpdateHeartbeats()
{
	if (Heartbeats && MyIndex >= 0) {
		for (int i = 0; i < MaxPeers; i++) {
			if (i == MyIndex || !IsValid(i))
				continue;
			if (StartingPhase == 0 && (Phase == PHASE_READY || Phase == PHASE_STAGING)) {
				static int count;
				count = (count + 1) % 4;
				if (GetTimeSince(Clock, Players[i].HeartbeatSent, i) > HeartbeatInterval) {
					if (GetTimeSince(Players[i].HeartbeatSent, Players[i].HeartbeatReceived, i) > HeartbeatTimeout ||
						GetTimeSince(Clock, Players[i].HeartbeatReceived, i) > HeartbeatTimeout) {
						if (GetTimeSince(Clock, Players[i].HeartbeatReceived, i) < HeartbeatTimeout + HeartbeatGrace) {
							SendHeartbeat(i);
							Players[i].HeartbeatSent = Clock;
						} else if (MyIndex == 0) {
							Displayf("\n\nPeer %d not responding.  Disconnecting.\n\n", i);
							Eject(i, QUIT_NOT_RESPONDING);
						} else if (i == 0) {
							Displayf("\n\nHost not responding.  Disconnecting.\n\n");
							Quit(QUIT_NOT_RESPONDING);
						} else if (!(Players[i].Complaints & (1 << MyIndex))) {
							Displayf("\n\nPeer %d not responding.  Sending complaint to host.\n\n", i);
							SendComplaint(i);
							Players[i].AddComplaint(MyIndex);
						}
					}
				}
			}
		}
	}
}

// 0x00537940
void mcNetManager::SendAmbientPosition(int index, const Vector3 &position)
{
	SendAmbientEvents(false);
	mcAmbientEvent &event = Ambients->Events[NumAmbientEvents];
	event.Type = mcAmbientEvent::SET_POSITION;
	event.SetPosition.Index = (unsigned short)index;
	event.SetPosition.X = position.x;
	event.SetPosition.Y = position.y;
	event.SetPosition.Z = position.z;
	NumAmbientEvents++;
}

// 0x00537990
void mcNetManager::SendAmbientActivate(int index, int type, int variant, int rail, float position)
{
	SendAmbientEvents(false);
	mcAmbientEvent &event = Ambients->Events[NumAmbientEvents];
	event.Type = mcAmbientEvent::ACTIVATE;
	event.Activate.Index = (unsigned short)index;
	event.Activate.VehicleType = (unsigned short)type;
	event.Activate.Rail = (unsigned short)rail;
	event.Activate.Variant = (unsigned char)variant;
	event.Activate.Unknown0B = 0;
	event.Activate.Position = position;
	NumAmbientEvents++;
}

// 0x005379F0
void mcNetManager::SendAmbientChangeLanes(int index, unsigned short fromRail, unsigned short toRail, float targetT)
{
	SendAmbientEvents(false);
	mcAmbientEvent &event = Ambients->Events[NumAmbientEvents];
	event.Type = mcAmbientEvent::CHANGE_LANES;
	event.ChangeLanes.Index = (unsigned short)index;
	event.ChangeLanes.FromRail = fromRail;
	event.ChangeLanes.ToRail = toRail;
	event.ChangeLanes.TargetT = targetT;
	NumAmbientEvents++;
}

// 0x00537A40
void mcNetManager::SendAmbientDeactivate(int index)
{
	SendAmbientEvents(false);
	mcAmbientEvent &event = Ambients->Events[NumAmbientEvents];
	event.Type = mcAmbientEvent::DEACTIVATE;
	event.Deactivate.Index = (unsigned short)index;
	NumAmbientEvents++;
}

// LINK merged what follows with functions of other files.
// 0x004069C0
void mcNetManager::AddHookmanPoints(int)
{
}

// 0x004069C0
void mcNetManager::AddRacePoints(int)
{
}
