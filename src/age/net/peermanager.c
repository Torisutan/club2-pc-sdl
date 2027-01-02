// The file name is in the exe (the constructor's allocation is in line 91). For the names see peermanager.h.
// Not here, because they are not exact yet (docs/wip/peermanager.c): UpdateTraffic, SendRefusal, CheckUnreliable, UpdateOutgoing
// and ProcessAck.
#include "net/peermanager.h"
#include "vector/mathutil.h"
#include "core/output.h"
#include "core/time.h"
#include "data/random.h"
#include "data/unicode.h"
#include "net/crypt.h"
#include <math.h>


// Our name. Returns true everywhere.
bool IsNetworkAvailable();

// Messages of the debug version. The release still computes their arguments, which is all that shows them: the texts are ours.
#define NetDebugf(...) ((void)0)

int ResendDelay = 1000;                  // 0x0067463C, milliseconds
unsigned int AcceptedSequences = 10;     // 0x00674640
int SendWindow = 10;                     // 0x00674644, milliseconds
float OutgoingLimit = 256.0f;            // 0x00674648

// Half-life of each of the four traffic averages, in seconds (0x00657640)
static const float RateTimes[TrafficRates] = { 1.0f, 5.0f, 10.0f, 60.0f };

static unsigned char DesStart[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };	// 0x00656520, among the constants of the exe

// 0x005E37A0
netWelcomePacket::netWelcomePacket()
{
	PeerIndex = 0;
	MaxPeers = 0;
	IP = 0;
	Port = 0;
	UnknownA8 = 0;
	Command = PEER_WELCOME;
	Size = sizeof(*this);
	memset(Name, 0, sizeof(Name));
	memset(HostName, 0, sizeof(HostName));
}

// 0x005E38C0
void netPeerManager::Reset()
{
	int i;
	ValidMask = 0;
	Closed = false;
	MyIndex = -1;
	PeerLimit = MaxPeers;
	ReliableSentThisUpdate = 0;
	Traffic.BytesSent = Traffic.LastBytesSent = 0;
	Traffic.PacketsSent = Traffic.LastPacketsSent = 0;
	Traffic.BytesReceived = Traffic.LastBytesReceived = 0;
	Traffic.PacketsReceived = Traffic.LastPacketsReceived = 0;
	for (i = 0; i < TrafficRates; i++) {
		Traffic.SendRates[i] = 0.0f;
		Traffic.ReceiveRates[i] = 0.0f;
	}
	Time = coreGetTime();
	LastTime = Time;
	NetworkCheckTime = Time;
	NetworkAvailable = IsNetworkAvailable();
	for (i = 0; i < MaxPeers; i++)
		Peers[i].Reset();
	Phase = 0;
	StartingPhase = 0;
	PhaseReadyMask = 0;
	PhaseStartTime = 0;
	PhaseGoMask = 0;
	PhaseGoTime = 0;
	PhaseReadyTimeout = 0;
	PhaseGoTimeout = 0;
	Password[0] = 0;
}

// 0x005E3970
void netPeerManager::RemovePeer(int peer)
{
	ValidMask &= ~(1 << peer);
	PhaseReadyMask &= ~(1 << peer);
	for (int i = 0; i < MaxPeers; i++) {
		if (ValidMask & (1 << i)) {
			Peers[i].ConnectedMask &= ~(1 << peer);
			Peers[i].Unknown5C &= ~(1 << peer);
		}
	}
	Peers[peer].Reset();
}

// 0x005E3A60
bool netPeerManager::NeedsEncryption(int command)
{
	if (command >= PEER_QUERY_HOSTS && command <= PEER_WELCOME)
		return false;
	return true;
}

// 0x005E3A80
bool netPeerManager::Virtual8C(int command)
{
	if (command >= PEER_QUERY_HOSTS && (command <= PEER_WELCOME || command == PEER_QUIT))
		return false;
	return true;
}

// 0x005E3AA0
const char *netPeerManager::GetPacketName(int command)
{
	switch (command) {
	case PEER_ACK: return "ACK";
	case PEER_QUERY_HOSTS: return "QUERY_HOSTS";
	case PEER_HOST_INFO: return "HOST_INFO";
	case PEER_REQUEST_JOIN: return "REQUEST_JOIN";
	case PEER_NEW_JOIN: return "NEW_JOIN";
	case PEER_WELCOME: return "WELCOME";
	case PEER_QUIT: return "QUIT";
	case PEER_PHASE_STARTING: return "PHASE_START";
	case PEER_PHASE_READY: return "PHASE_READY";
	case PEER_PHASE_GO: return "PHASE_GO";
	case PEER_PHASE_GO_ACK: return "PHASE_GO_ACK";
	}
	return 0;
}

// 0x005E3B60
const char *netPeerManager::GetPhaseName(int phase)
{
	switch (phase) {
	case 0: return "INVALID";
	case 1: return "STAGING";
	case 2: return "DONE_STAGING";
	case 3: return "LOADING_GAME";
	case 4: return "SYNCING";
	case 5: return "PLAYING";
	case 6: return "DONE_PLAYING";
	case 7: return "LOADING_FRONTEND";
	}
	return 0;
}

// 0x005E3BE0
void netPeerManager::UpdateNetworkAvailable()
{
	if (Time - NetworkCheckTime > 750) {
		NetworkCheckTime = Time;
		bool available = IsNetworkAvailable();
		if (NetworkAvailable != available)
			NetworkAvailable = available;
	}
}


// 0x005E3C10
void netPeerManager::UpdateTraffic()
{
	if (LastTime < Time && LastTime) {
		float seconds = (Time - LastTime) * 0.001f;
		float weights[TrafficRates];
		float sent = (Traffic.BytesSent - Traffic.LastBytesSent) * (1.0f / seconds) * 0.008f;
		float received = (Traffic.BytesReceived - Traffic.LastBytesReceived) * (1.0f / seconds) * 0.008f;
		for (unsigned int rate = 0; rate < TrafficRates; rate++) {
			Unrounded weight = pow(0.1f, seconds / RateTimes[rate]);
			weights[rate] = (float)weight;
			Traffic.SendRates[rate] = sent * (float)(1.0f - weight) + Mul(Traffic.SendRates[rate], weight);
			Traffic.ReceiveRates[rate] = received * (float)(1.0f - weight) + Mul(Traffic.ReceiveRates[rate], weight);
		}
		for (int i = 0; i < MaxPeers; i++)
			UpdatePeerTraffic(i, seconds, weights);
		Traffic.LastBytesSent = Traffic.BytesSent;
		Traffic.LastPacketsSent = Traffic.PacketsSent;
		Traffic.LastBytesReceived = Traffic.BytesReceived;
		Traffic.LastPacketsReceived = Traffic.PacketsReceived;
	}
}

// 0x005E3D40
void netPeerManager::UpdatePeerTraffic(int peer, float seconds, const float *weights)
{
	Peers[peer].UpdateTraffic(seconds, weights);
}

// 0x005E3D70
bool netPeerManager::HandleForeignPacket(int peer, const netAddress &from, const void *data, int size)
{
	return false;
}

// 0x005E3D80
void netPeerManager::SetPeerName(int peer, const wchar_t *name)
{
	Peers[peer].SetName(name);
}

// 0x005E3DA0
void netPeerManager::Host(const wchar_t *name, int maxPeers, int unknown3, int unknown4, int unknown5)
{
	ValidMask = 1;
	PeerLimit = maxPeers;
	MyIndex = 0;
	Peers[0].Address = netIO::LocalAddress;
	Peers[0].SetName(name);
	Peers[0].ConnectedMask = 1;
	Phase = 1;
	StartingPhase = 0;

	// 55 random bits with a 1 in front
	datRandom random;
	random.SetSeed(coreGetTime());
	Secret = random.irand();
	Secret |= (unsigned long long)random.irand() << 15;
	Secret |= (unsigned long long)random.irand() << 30;
	Secret |= (unsigned long long)random.irand() << 45;
	Secret |= 0x0080000000000000;
	Secret &= 0x00FFFFFFFFFFFFFF;
}

// 0x005E3EF0
void netPeerManager::QueryHosts()
{
	netQueryHostsPacket packet;
	Broadcast(&packet);
}

// 0x005E3F20
void netPeerManager::SetPassword(const char *password)
{
	if (password)
		strcpy(Password, password);
	else
		Password[0] = 0;
}

// 0x005E3F50
const wchar_t *netPeerManager::GetPeerName(int peer)
{
	return Peers[peer].Name;
}

// 0x005E3F70
unsigned long long netPeerManager::MakeKey()
{
	unsigned long long secret;
	datRandom random;
	random.SetSeed(coreGetTime());
	secret = random.irand();
	secret |= (unsigned long long)random.irand() << 15;
	secret |= (unsigned long long)random.irand() << 30;
	secret |= (unsigned long long)random.irand() << 45;
	secret |= 0x0080000000000000;
	secret &= 0x00FFFFFFFFFFFFFF;
	Secret = secret;
	return PowerModulo(KeyBase, secret, KeyModulus);
}

// 0x005E4050
bool netPeerManager::SendAck(int peer, unsigned int sequence)
{
	netAckPacket packet;
	packet.Command = PEER_ACK;
	packet.Sequence = MakeSequence(sequence, 1);
	packet.Ack = sequence;
	int result = SendToPeer(&Peers[peer], &packet);
	if (result <= 0) {
		Warningf("netPeerManager::SendAck() - dropped packet to peer %d - result=%d", peer, result);
		return false;
	}
	return true;
}

// 0x005E40C0
void netPeerManager::SendNewJoin(int peer)
{
	netPeer &joined = Peers[peer];
	netNewJoinPacket packet;
	packet.Command = PEER_NEW_JOIN;
	packet.PeerIndex = (unsigned char)peer;
	packet.IP = SwapBytes(joined.Address.GetIP());
	packet.Port = SwapBytes(joined.Address.GetPort());
	CopyName(packet.Name, joined.Name);
	packet.Key = Peers[peer].PublicKey;
	SendRel(&packet, ~(1 << peer) & ~1);
}

// 0x005E41F0
void netPeerManager::Join(const netAddress &host, const wchar_t *name, unsigned long long unknown3, int unknown5, const char *password)
{
	MyIndex = -1;
	PeerLimit = MaxPeers;
	ValidMask = 1;
	Peers[0].Address = host;
	Peers[0].ConnectedMask = 1;
	Phase = 1;
	StartingPhase = 0;
	RequestJoin(name, password, unknown3, unknown5);
}

// 0x005E4260
int netPeerManager::GetPeerCount()
{
	int count = 0;
	for (int i = 0; i < MaxPeers; i++) {
		if (ValidMask & (1 << i))
			count++;
	}
	return count;
}

// 0x005E42A0
void netPeerManager::SetClosed(bool closed)
{
	Closed = closed;
}

// 0x005E42B0
void netPeerManager::HandleQueryHosts(netPacket *packet, const netAddress &from)
{
	if (MyIndex == 0) {
		netHostInfoPacket info;
		info.Command = PEER_HOST_INFO;
		info.Version = GetVersion();
		SendToAddress(from, &info);
	}
}

// 0x005E4300
void netPeerManager::HandleHostInfo(netPacket *packet, const netAddress &from)
{
	USES_UNICODE;
	if (MyIndex < 0) {
		const wchar_t *name = UNICODE_COPY("somebody");
		if (!(ValidMask & 1))
			Join(from, name, 0, 0, 0);
	}
}

// 0x005E4350
int netPeerManager::HandleRequestJoin(netRequestJoinPacket *packet, const netAddress &from)
{
	if (Closed || StartingPhase) {
		SendRefusal(from, QUIT_GAME_CLOSED);
		return -1;
	}
	if (ValidMask == (1u << PeerLimit) - 1) {
		SendRefusal(from, QUIT_GAME_FULL);
		return -1;
	}
	if (Password[0] && !packet->Password[0]) {
		SendRefusal(from, QUIT_PASSWORD_MISSING);
		return -1;
	}
	if (Password[0] && strcmp(packet->Password, Password)) {
		SendRefusal(from, QUIT_PASSWORD_WRONG);
		return -1;
	}

	int index = 0;
	while (ValidMask & (1 << index))
		index++;
	Peers[index].Address = from;

	unsigned int localIP = SwapBytes(packet->LocalIP);
	if (from.GetIP() == localIP && from.GetPort() == SwapBytes(packet->Port)) {
		if (PublicIP && PublicIP != netIO::LocalAddress.GetIP()) {
			if (SwapBytes(packet->PublicIP) == PublicIP) {
				Peers[index].SetLocalAddress(localIP, SwapBytes(packet->Port));
				Peers[index].SetPublicAddress(PublicIP, 0);
			} else {
				Peers[index].SetLocalAddress(0, 0);
				Peers[index].SetPublicAddress(from);
			}
		} else {
			Peers[index].SetLocalAddress(0, 0);
			Peers[index].SetPublicAddress(from);
		}
	} else {
		Peers[index].SetLocalAddress(localIP, SwapBytes(packet->Port));
		Peers[index].SetPublicAddress(from);
	}

	SetPeerName(index, packet->Name);
	Peers[index].ConnectedMask = (1 << index) | 1;
	Peers[0].ConnectedMask |= 1 << index;
	ValidMask |= 1 << index;
	Peers[index].PublicKey = packet->Key;
	SendNewJoin(index);

	netWelcomePacket welcome;
	welcome.Command = PEER_WELCOME;
	welcome.PeerIndex = (unsigned char)index;
	welcome.MaxPeers = (unsigned char)PeerLimit;
	welcome.IP = SwapBytes(from.GetIP());
	welcome.Port = SwapBytes(from.GetPort());
	CopyName(welcome.Name, packet->Name);
	CopyName(welcome.HostName, Peers[0].Name);
	welcome.UnknownA8 = GetJoinFlags();
	Peers[index].SharedKey = PowerModulo(packet->Key, Secret, KeyModulus);
	welcome.Key = PowerModulo(KeyBase, Secret, KeyModulus);
	SendRel(&welcome, 1 << index);
	return index;
}

// 0x005E4740
bool netPeerManager::HandleNewJoin(netNewJoinPacket *packet, const netAddress &from)
{
	int peer = packet->PeerIndex;
	if (!(ValidMask & (1 << peer))) {
		if (MyIndex == -1) {
			Warningf("Ignoring PEER_NEW_JOIN message from %d because I don't know my own peer index yet", peer);
			return false;
		}
		if (MyIndex == 0 || packet->PeerIndex == 0 || peer == MyIndex)
			return false;
		netAddress address(SwapBytes(packet->IP), SwapBytes(packet->Port));
		SetPeerName(peer, packet->Name);
		Peers[packet->PeerIndex].PublicKey = packet->Key;
		Peers[packet->PeerIndex].SharedKey = PowerModulo(packet->Key, Secret, KeyModulus);
		AddPeer(packet->PeerIndex, from, address);
		PeerJoined(packet->PeerIndex);
	}
	return true;
}

// 0x005E4850
void netPeerManager::AddPeer(int peer, const netAddress &from, const netAddress &address)
{
	if (from == Peers[0].Address) {
		Peers[peer].Address = address;
		ValidMask |= 1 << peer;
		netNewJoinPacket packet;
		packet.Command = PEER_NEW_JOIN;
		packet.PeerIndex = (unsigned char)MyIndex;
		packet.IP = SwapBytes(netIO::LocalAddress.GetIP());
		packet.Port = SwapBytes(netIO::LocalAddress.GetPort());
		CopyName(packet.Name, Peers[MyIndex].Name);
		packet.Key = PowerModulo(KeyBase, Secret, KeyModulus);
		SendRel(&packet, 1 << peer);
	} else {
		Peers[peer].Address = from;
		ValidMask |= 1 << peer;
	}
}

// 0x005E4A10
bool netPeerManager::HandleWelcome(netWelcomePacket *packet, const netAddress &from)
{
	int peer = packet->PeerIndex;
	if (!(ValidMask & (1 << peer))) {
		unsigned int ip = SwapBytes(packet->IP);
		unsigned short port = SwapBytes(packet->Port);
		Peers[peer].Address.Set(ip, port);
		if (MyIndex == -1)
			MyIndex = packet->PeerIndex;
		PeerLimit = packet->MaxPeers;
		SetPeerName(MyIndex, packet->Name);
		SetPeerName(0, packet->HostName);
		ValidMask |= 1 << packet->PeerIndex;
		Peers[MyIndex].ConnectedMask |= 1 << packet->PeerIndex;
		Peers[0].PublicKey = packet->Key;
		Peers[0].SharedKey = PowerModulo(packet->Key, Secret, KeyModulus);
		PeerJoined(packet->PeerIndex);
	}
	return true;
}


// 0x005E4B80
bool netPeerManager::SendRefusal(const netAddress &address, int reason)
{
	netQuitPacket packet;
	packet.Reason = (unsigned char)reason;
	return SendToAddress(address, &packet) > 0 ? true : false;
}

// 0x005E4BD0
void netPeerManager::PeerJoined(int peer)
{
	if (MyIndex == peer)
		Displayf("I joined successfully as peer %d", peer);
	else
		Displayf("Peer %d joined successfully", peer);
}

// 0x005E4C00
void netPeerManager::PeerLeft(int peer, int reason, const wchar_t *name, bool wasHost)
{
	USES_UNICODE;
	if (wasHost)
		Displayf("I (%s) was host and I left successfully", ASCII_COPY(name));
	else if (peer == 0)
		Displayf("Host (%s) quit, I got ejected, or I quit successfully", ASCII_COPY(name));
	else
		Displayf("Peer %d (%s) quit successfully", peer, ASCII_COPY(name));
}

// 0x005E4CF0
bool netPeerManager::PhaseReady(int phase)
{
	if (phase != StartingPhase) {
		Warningf("netPeerManager::PhaseReady() - phase=%s  m_StartingPhase=%s", GetPhaseName(phase), GetPhaseName(StartingPhase));
		return true;
	}
	if (PhaseReadyMask & (1 << MyIndex)) {
		NetDebugf("Already ready for phase %s", GetPhaseName(phase));
		return true;
	}
	netPhasePacket packet(PEER_PHASE_READY);
	packet.Phase = (unsigned char)phase;
	return SendRel(&packet, 1);
}

// 0x005E4D90
bool netPeerManager::HostPhaseGo(int phase)
{
	NetDebugf("HostPhaseGo %s", GetPhaseName(phase));
	if (PhaseReadyMask != ValidMask)
		Warningf("HostPhaseGo - m_PhaseReadyMask=%d  m_ValidMask=%d", PhaseReadyMask, ValidMask);
	PhaseGoTime = Time;
	PhaseGoMask = 1;
	if (ValidMask == 1) {
		Phase = StartingPhase;
		StartingPhase = 0;
		PhaseGone(phase);
		return true;
	}
	netPhasePacket packet(PEER_PHASE_GO);
	packet.Phase = (unsigned char)phase;
	bool sent = SendRel(&packet, ~1u);
	PhaseGone(phase);
	return sent;
}

// 0x005E4E40
void netPeerManager::SetPhase(int phase)
{
	Phase = phase;
	StartingPhase = 0;
}

// 0x005E4E60
void netPeerManager::PhaseStarted(int phase)
{
	NetDebugf("PhaseStarted %s", GetPhaseName(phase));
}

void netPeerManager::PhaseGone(int phase)
{
	NetDebugf("PhaseGone %s", GetPhaseName(phase));
}

// 0x005E4E70
int netPeerManager::SendToAddress(const netAddress &address, netPacket *packet)
{
	packet->PacketType = netPacket::PACKET_PLAIN;
	packet->MakeDigest();
	if (Traffic.SendRates[0] > OutgoingLimit) {
		NetDebugf("Over the limit, dropped %s", GetPacketName(packet->Command));
		return packet->Size;
	}
	Traffic.BytesSent += packet->Size;
	Traffic.PacketsSent++;
	return netIO::Send(&address, packet, packet->Size);
}

// 0x005E4EE0
int netPeerManager::SendToPeer(netPeer *peer, netPacket *packet)
{
	if (!NeedsEncryption(packet->Command)) {
		packet->PacketType = netPacket::PACKET_PLAIN;
		packet->MakeDigest();
		if (Traffic.SendRates[0] > OutgoingLimit) {
			NetDebugf("Over the limit, dropped %s", GetPacketName(packet->Command));
			return packet->Size;
		}
		peer->Traffic.BytesSent += packet->Size;
		peer->Traffic.PacketsSent++;
		Traffic.BytesSent += packet->Size;
		Traffic.PacketsSent++;
		return netIO::Send(&peer->Address, packet, packet->Size);
	}
	if (!peer->SharedKey) {
		Warningf("We haven't finished key exchange with this peer yet, but we're trying to send an encrypted packet of type %s", GetPacketName(packet->Command));
		Warningf("Not sending packet");
		return 0;
	}
	packet->PacketType = netPacket::PACKET_ENCRYPTED;
	packet->MakeDigest();

	// Everything but the first byte is encrypted, in blocks of 8 bytes.
	unsigned char plain[MaxPacketSize];
	unsigned char encrypted[MaxPacketSize];
	memcpy(plain, packet, packet->Size);
	int length = (packet->Size - 1 + 7) & ~7;
	int size = length + 1;
	unsigned long long key = peer->SharedKey;
	DES_CBC_CTX context;
	DES_CBCInit(&context, (unsigned char *)&key, DesStart, 1);
	DES_CBCUpdate(&context, encrypted + 1, plain + 1, length);
	DES_CBCRestart(&context);
	memset(&context, 0, sizeof(context));
	encrypted[0] = packet->PacketType;
	if (Traffic.SendRates[0] > OutgoingLimit) {
		NetDebugf("Over the limit, dropped %s", GetPacketName(packet->Command));
		return size;
	}
	peer->Traffic.BytesSent += size;
	peer->Traffic.PacketsSent++;
	Traffic.BytesSent += size;
	Traffic.PacketsSent++;
	return netIO::Send(&peer->Address, encrypted, size);
}

// 0x005E50E0
int netPeerManager::Broadcast(netPacket *packet)
{
	packet->PacketType = netPacket::PACKET_PLAIN;
	if (packet->Command < PEER_QUERY_HOSTS || packet->Command > PEER_WELCOME)
		Quitf("Tried to broadcast unencrypted packet of type %d", packet->Command);
	packet->MakeDigest();
	int size = packet->Size;
	return netIO::Send(&netIO::BroadcastAddress, packet, size);
}

// 0x005E5130
bool netPeerManager::CheckReliable(netPacket *packet, int peer)
{
	unsigned int expected = Peers[peer].Expected;
	unsigned int number = GetSequenceNumber(packet->Sequence);
	if (number > expected) {
		if (netIO::Verbosity >= 1)
			Warningf("Received packet of type %s from peer %d ahead of what we were expecting - silently ignoring (expected %d, got %d)",
				GetPacketName(packet->Command), peer, expected, number);
		return false;
	}
	if (number != expected) {
		if (netIO::Verbosity >= 1)
			Warningf("Peer %d missed our ACK? (expected %d, got %d)", peer, expected, number);
		Peers[peer].Acked = Peers[peer].Expected - 2;
		return false;
	}
	Peers[peer].Expected++;
	return true;
}


// 0x005E51D0
bool netPeerManager::CheckUnreliable(netPacket *packet, int peer)
{
	unsigned int number = GetSequenceNumber(packet->Sequence);
	if (number == 0) {
		if (peer == 0) {
			Warningf("Received unreliable packet with sequence of 0 from Host.  NOT ignoring...");
			return true;
		}
		Warningf("Received unreliable packet with sequence of 0 from peer %d.  Ignoring...", peer);
		return false;
	}
	unsigned int &expected = Peers[peer].ExpectedUnreliable;
	if (expected > number) {
		if (netIO::Verbosity >= 1)
			Warningf("Received out-of-order or redundant unreliable packet from %d [got %d, expected %d]", peer, number, expected);
		return true;
	}
	if (expected + AcceptedSequences < number) {
		if (netIO::Verbosity >= 1)
			Warningf("Received unreliable packet way too far ahead from %d [got %d, expected %d]", peer, number, expected);
		return false;
	}
	expected = number + 1;
	return true;
}

// 0x005E5280
void netPeerManager::HandleQuit(netQuitPacket *packet, int peer)
{
	if ((MyIndex == 0 && packet->PeerIndex != peer) || (MyIndex > 0 && peer != 0)) {
		Warningf("Received bogus Quit");
		return;
	}
	wchar_t name[MaxNameLength];
	if (packet->PeerIndex == 0) {
		CopyName(name, Peers[0].Name);
		int myIndex = MyIndex;
		Reset();
		PeerLeft(0, packet->Reason, name, myIndex == 0);
	} else {
		ValidMask &= ~(1 << packet->PeerIndex);
		PhaseReadyMask &= ~(1 << packet->PeerIndex);
		CopyName(name, Peers[packet->PeerIndex].Name);
		RemovePeer(packet->PeerIndex);
		if (MyIndex == 0) {
			netQuitPacket quit;
			quit.Command = PEER_QUIT;
			quit.PeerIndex = packet->PeerIndex;
			quit.Reason = packet->Reason;
			SendRel(&quit, ~1u);
			PeerLeft(packet->PeerIndex, packet->Reason, name, false);
		} else if (packet->PeerIndex == MyIndex) {
			Reset();
			PeerLeft(0, packet->Reason, name, false);
		} else {
			PeerLeft(packet->PeerIndex, packet->Reason, name, false);
		}
	}
}

// 0x005E5410
void netPeerManager::HandlePhaseStarting(netPhasePacket *packet, int peer)
{
	if (MyIndex == 0) {
		Warningf("Host received PEER_PHASE_STARTING");
		return;
	}
	if (peer != 0) {
		Warningf("Received PEER_PHASE_STARTING from peerIndex %d", peer);
		return;
	}
	if (StartingPhase == packet->Phase) {
		Warningf("Already starting phase %s - dropping packet", GetPhaseName(StartingPhase));
		return;
	}
	StartingPhase = packet->Phase;
	PhaseReadyMask = 1;
	NetDebugf("Starting phase %s", GetPhaseName(StartingPhase));
	PhaseStarted(StartingPhase);
}

// 0x005E54A0
void netPeerManager::HandlePhaseReady(netPhasePacket *packet, int peer)
{
	if (MyIndex != 0) {
		Warningf("Non-host received PEER_PHASE_READY");
		return;
	}
	int phase = packet->Phase;
	if (phase != StartingPhase) {
		NetDebugf("Peer %d is ready for the wrong phase %s", peer, GetPhaseName(phase));
		return;
	}
	if (PhaseReadyMask & (1 << peer)) {
		NetDebugf("Peer %d is ready for phase %s twice", peer, GetPhaseName(phase));
		return;
	}
	PhaseReadyMask |= 1 << peer;
	if (PhaseReadyMask == ValidMask)
		HostPhaseGo(StartingPhase);
}

// 0x005E5510
void netPeerManager::HandlePhaseGo(netPhasePacket *packet, int peer)
{
	if (MyIndex == 0) {
		Warningf("Host received PEER_PHASE_GO");
		return;
	}
	if (peer != 0) {
		Warningf("Received PEER_PHASE_GO from peerIndex %d", peer);
		return;
	}
	netPhasePacket ack(PEER_PHASE_GO_ACK);
	ack.Phase = packet->Phase;
	SendRel(&ack, 1);
	Phase = packet->Phase;
	StartingPhase = 0;
	NetDebugf("Phase %s", GetPhaseName(Phase));
	PhaseGone(Phase);
}

// 0x005E55B0
void netPeerManager::HandlePhaseGoAck(netPhasePacket *packet, int peer)
{
	if (MyIndex != 0) {
		Warningf("Non-host received PEER_PHASE_GO_ACK");
		return;
	}
	int phase = packet->Phase;
	if (phase != StartingPhase) {
		NetDebugf("Peer %d started the wrong phase %s", peer, GetPhaseName(phase));
		return;
	}
	if (PhaseGoMask & (1 << peer)) {
		NetDebugf("Peer %d started phase %s twice", peer, GetPhaseName(phase));
		return;
	}
	PhaseGoMask |= 1 << peer;
	if (PhaseGoMask == ValidMask) {
		Phase = StartingPhase;
		PhaseReadyMask = 0;
		PhaseGoMask = 0;
		StartingPhase = 0;
		NetDebugf("Phase %s", GetPhaseName(Phase));
	}
}

// 0x005E5640
void netPeerManager::HandleNetworkAvailable()
{
	Displayf("Inside netPeerManager::HandleNetworkAvailable()");
}

// 0x005E5650
void netPeerManager::HandleNetworkShutdown()
{
	Warningf("Inside netPeerManager::HandleNetworkShutdown()");
}

// 0x005E5700
netPeerManager::netPeerManager(unsigned short port, int maxSendBuffers)
{
	Port = port;
	PublicIP = 0;
	Unknown68 = true;                                    // not set in the original: true from the filled memory
	UnknownB4 = 0;
	netSendBuffer::Init(maxSendBuffers);
	Peers = NEW netPeer[MaxPeers];
	Reset();
}

// Numbers and sends the packet to each peer of mask that is in the game. Not sent again if it gets lost.
// 0x005E5780
bool netPeerManager::Send(netPacket *packet, unsigned int mask)
{
	if (MyIndex == -1 && mask != 1) {
		Errorf("Cannot call netPeerManager::Send, not connected!");
		return false;
	}
	if (MyIndex >= 0)
		mask &= ~(1 << MyIndex);
	int i;
	for (i = 0; i < MaxPeers; i++) {
		if ((mask & (1 << i) & ValidMask) && Peers[i].SendQueue.GetCount() == SendQueueSize) {
			Errorf("Dropped unreliable packet of type %s to peer %d", GetPacketName(packet->Command), i);
			return false;
		}
	}
	netSendBuffer *buffer = netSendBuffer::Create(packet);
	for (i = 0; i < MaxPeers; i++) {
		if (mask & (1 << i) & ValidMask) {
			netPeer &peer = Peers[i];
			packet->SetSequence(++peer.UnreliableSent);
			peer.UpdateAck();
			packet->Ack = peer.Acked;
			int result = SendToPeer(&peer, packet);
			if (result > 0)
				NetDebugf("Sent %s", GetPacketName(packet->Command));
			else
				Warningf("netPeerManager::Send() - dropped packet of type %s to peer %d - result=%d", GetPacketName(packet->Command), i, result);
		}
	}
	buffer->Release();
	return true;
}

// 0x005E58F0
bool netPeerManager::RequestJoin(const wchar_t *name, const char *password, unsigned long long unknown3, int unknown5)
{
	netRequestJoinPacket packet;
	packet.Command = PEER_REQUEST_JOIN;
	packet.Version = GetVersion();
	packet.Unknown20 = UnknownB4;
	packet.SetPassword(password);
	packet.SetName(name);
	packet.PublicIP = SwapBytes(PublicIP);
	packet.LocalIP = SwapBytes(netIO::LocalAddress.GetIP());
	packet.Port = SwapBytes(netIO::LocalAddress.GetPort());
	packet.Key = MakeKey();
	return SendRel(&packet, 1);
}

// 0x005E5A60
void netPeerManager::Quit(int reason)
{
	if (MyIndex == -1) {
		Warningf("netPeerManager::Quit - quitting even though we're not currently connected");
		Reset();
		return;
	}
	netQuitPacket packet;
	packet.PeerIndex = (unsigned char)MyIndex;
	packet.Reason = (unsigned char)reason;
	bool sent;
	if (MyIndex == 0)
		sent = Send(&packet, ~1u);
	else
		sent = Send(&packet, 1);
	if (!sent)
		Errorf("Failed to send Quit message");
	wchar_t name[MaxNameLength];
	CopyName(name, Peers[MyIndex].Name);
	int myIndex = MyIndex;
	Reset();
	PeerLeft(0, reason, name, myIndex == 0);
}

// 0x005E5B40
void netPeerManager::Eject(int peer, int reason)
{
	if (MyIndex != 0) {
		Errorf("You're not host, you cannot eject a peer");
		return;
	}
	if (peer == 0) {
		Quit(reason);
		return;
	}
	if (!(ValidMask & (1 << peer))) {
		Errorf("Attempt to eject nonexistent player");
		return;
	}
	Peers[peer].ClearSendQueue();
	netQuitPacket packet;
	packet.PeerIndex = (unsigned char)peer;
	packet.Reason = (unsigned char)reason;
	if (!Send(&packet, ~1u)) {
		for (int i = 0; i < MaxPeers; i++) {
			if (ValidMask & (1 << i)) {
				if (!Send(&packet, 1 << i)) {
					if (i == peer)
						Errorf("Unable to tell peer %d he's ejected", peer);
					else
						Errorf("Unable to tell peer %d that peer %d is ejected", i, peer);
				}
			}
		}
	}
	wchar_t name[MaxNameLength];
	CopyName(name, Peers[peer].Name);
	RemovePeer(peer);
	PeerLeft(peer, reason, name, false);
}

// 0x005E5C80
bool netPeerManager::StartPhase(int phase, unsigned int readyTimeout, unsigned int goTimeout)
{
	if (StartingPhase)
		Warningf("Starting phase %s when we're already starting phase %s", GetPhaseName(phase), GetPhaseName(StartingPhase));
	StartingPhase = phase;
	PhaseReadyMask = 1;
	PhaseGoMask = 0;
	PhaseStartTime = Time;
	PhaseGoTime = 0;
	PhaseReadyTimeout = readyTimeout;
	PhaseGoTimeout = goTimeout;
	if (ValidMask == 1) {
		PhaseStarted(phase);
		HostPhaseGo(phase);
		PhaseGone(phase);
		return true;
	}
	netPhasePacket packet(PEER_PHASE_STARTING);
	packet.Phase = (unsigned char)phase;
	bool sent = SendRel(&packet, ~1u);
	PhaseStarted(phase);
	return sent;
}

// 0x005E5D60
void netPeerManager::UpdatePhase()
{
	if (StartingPhase && MyIndex == 0) {
		if (ValidMask != PhaseReadyMask) {
			NetDebugf("Waiting for the others to be ready for phase %s", GetPhaseName(StartingPhase));
			if (Time >= PhaseReadyTimeout + PhaseStartTime) {
				for (int i = 1; i < MaxPeers; i++) {
					if ((ValidMask & (1 << i)) && !(PhaseReadyMask & (1 << i))) {
						Warningf("Peer %d is not responding to PEER_PHASE_STARTING.  Booting...", i);
						Eject(i, QUIT_NOT_RESPONDING);
					}
				}
				HostPhaseGo(StartingPhase);
			}
		} else if (ValidMask != PhaseGoMask) {
			NetDebugf("Waiting for the others to start phase %s", GetPhaseName(StartingPhase));
			if (Time >= PhaseGoTimeout + PhaseGoTime) {
				for (int i = 1; i < MaxPeers; i++) {
					if ((ValidMask & (1 << i)) && !(PhaseGoMask & (1 << i)))
						Warningf("Haven't gotten PEER_GO_ACK from peer %d.  Moving to next phase anyway...", i);
				}
				Phase = StartingPhase;
				StartingPhase = 0;
				PhaseGoMask = 0;
				PhaseReadyMask = 0;
				NetDebugf("Phase %s", GetPhaseName(Phase));
				PhaseGone(Phase);
			}
		} else {
			Phase = StartingPhase;
			StartingPhase = 0;
			PhaseGoMask = 0;
			PhaseReadyMask = 0;
			NetDebugf("Phase %s", GetPhaseName(Phase));
			PhaseGone(Phase);
		}
	}
}

// 0x005E6090
void netPeerManager::Update()
{
	ReliableSentThisUpdate = 0;
	LastTime = Time;
	Time = coreGetTime();
	UpdateNetworkAvailable();
	UpdateIncoming();
	UpdatePhase();
	UpdateConnections();
	UpdateOutgoing();
	UpdateTraffic();
}

// 0x005E6120
netPeerManager::~netPeerManager()
{
	netSendBuffer::Kill();
	delete[] Peers;
}

// Like Send, but the packet is sent again until the other side confirms it.
// 0x005E6180
bool netPeerManager::SendRel(netPacket *packet, unsigned int mask)
{
	if (MyIndex == -1 && mask != 1) {
		Errorf("Cannot call netPeerManager::SendRel, not connected!");
		return false;
	}
	if (MyIndex >= 0)
		mask &= ~(1 << MyIndex);
	int i;
	for (i = 0; i < MaxPeers; i++) {
		if ((mask & (1 << i) & ValidMask) && Peers[i].SendQueue.GetCount() == SendQueueSize) {
			Errorf("Dropped reliable packet of type %s to peer %d", GetPacketName(packet->Command), i);
			return false;
		}
	}
	netSendBuffer *buffer = netSendBuffer::Create(packet);
	for (i = 0; i < MaxPeers; i++) {
		if (mask & (1 << i) & ValidMask) {
			netPeer &peer = Peers[i];
			NetDebugf("Sending %s", GetPacketName(packet->Command));
			unsigned int sequence = ++peer.ReliableSent | 0x80000000;
			int delay = ReliableSentThisUpdate;
			unsigned int time = Time + delay;
			if (delay < SendWindow && (peer.SendQueue.GetCount() == 0 || peer.SendQueue.GetFirst()->Priority > Time + SendWindow)) {
				packet->SetSequence(sequence);
				peer.UpdateAck();
				packet->Ack = peer.Acked;
				int result = SendToPeer(&peer, packet);
				if (result > 0)
					time += ResendDelay;
				else
					Warningf("netPeerManager::SendRel() - dropped packet of type %s to peer %d - result=%d", GetPacketName(packet->Command), i, result);
			}
			peer.SendQueue.Insert(time, netSendEntry(buffer, sequence));
			buffer->AddRef();
		}
	}
	buffer->Release();
	ReliableSentThisUpdate++;
	return true;
}


// 0x005E63E0
void netPeerManager::UpdateOutgoing()
{
	for (int i = 0; i < MaxPeers; i++) {
		if (!(ValidMask & (1 << i)))
			continue;
		netPeer &peer = Peers[i];
		int sent = 0;
		if (peer.SendQueue.GetCount() == 0 || peer.SendQueue.GetFirst()->Priority > Time + SendWindow) {
			if (peer.Expected > 1 && peer.Expected - peer.Acked > 1) {
				peer.Acked = peer.Expected - 1;
				SendAck(i, peer.Acked);
			}
			continue;
		}
		while (sent < 1 && peer.SendQueue.GetCount() != 0 && peer.SendQueue.GetFirst()->Priority <= Time + SendWindow) {
			netSendEntry entry = peer.SendQueue.GetFirst()->Data;
			netPacket *packet = &entry.Buffer->Packet;
			packet->SetSequence(entry.Sequence);
			peer.UpdateAck();
			packet->Ack = peer.Acked;
			int result = SendToPeer(&peer, packet);
			if (result > 0) {
				NetDebugf("Sent %s", GetPacketName(packet->Command));
				unsigned int time = 0;
				peer.SendQueue.RemoveFirst(time, entry);
				if (IsReliable(entry.Sequence))
					peer.SendQueue.Insert(time + ResendDelay, entry);
				else
					entry.Buffer->Release();
			} else {
				Warningf("netPeerManager::UpdateOutgoing() - dropped packet of type %s to peer %d - result=%d", GetPacketName(packet->Command), i, result);
			}
			sent++;
		}
	}
}


// 0x005E6690
void netPeerManager::ProcessAck(unsigned int ack, int peer)
{
	if (!(ValidMask & (1 << peer)) || ack == 0 || ack <= Peers[peer].AckReceived)
		return;
	if (ack > Peers[peer].ReliableSent) {
		Warningf("netPeerManager::ProcessAck() - received ACK of %d though we've only sent up to %d", ack, Peers[peer].ReliableSent);
		return;
	}
	for (unsigned int number = Peers[peer].AckReceived + 1; number <= ack; number++) {
		if (Peers[peer].SendQueue.GetCount() == 0) {
			Warningf("netPeerManager::ProcessAck - Received duplicate ACK from peer %d for packet %d?", peer, number);
			break;
		}
		netSendQueue::Node *node = Peers[peer].SendQueue.Find(netSendEntry(0, number | 0x80000000));
		if (!node) {
			Warningf("netPeerManager::ProcessAck - Received duplicate ACK from peer %d for packet %d?", peer, number);
		} else {
			node->Data.Buffer->Release();
			Peers[peer].SendQueue.Remove(node);
		}
	}
	Peers[peer].AckReceived = ack;
}

// 0x005E67C0
void netPeerManager::UpdateIncoming()
{
	if (!NetworkAvailable)
		return;
	netAddress from;
	alignas(8) unsigned char data[MaxPacketSize];        // both are read as packets
	alignas(8) unsigned char decrypted[MaxPacketSize];
	int size;
	while ((size = netIO::Recv(&from, data, sizeof(data))) > 0) {
		Traffic.BytesReceived += size;
		Traffic.PacketsReceived++;
		int peer;
		for (peer = 0; peer < MaxPeers; peer++) {
			if ((ValidMask & (1 << peer)) && Peers[peer].Address == from) {
				Peers[peer].Traffic.BytesReceived += size;
				Peers[peer].Traffic.PacketsReceived++;
				break;
			}
		}
		if (peer == MaxPeers)
			peer = -1;
		if (HandleForeignPacket(peer, from, data, size))
			continue;
		if (size < (int)sizeof(netPacket)) {
			Warningf("Packet with size of %d ignored (%d)", size, data[0]);
			continue;
		}

		netPacket *packet = (netPacket *)data;
		if (packet->PacketType != netPacket::PACKET_PLAIN) {
			if (packet->PacketType != netPacket::PACKET_ENCRYPTED) {
				Warningf("Corrupted message with unrecognized m_PacketType dropped (%d)", packet->PacketType);
				continue;
			}
			if (peer == -1) {
				char address[32];
				Warningf("Received packet from unrecognized peer at %s who's not trying to join.  Command=%d", from.GetString(address), packet->PacketType);
				SendRefusal(from, QUIT_NOT_RESPONDING);
				continue;
			}
			if (!Peers[peer].SharedKey) {
				Warningf("We haven't finished key exchange with peer %d yet - we can't decrypt this message (%d).", peer, packet->PacketType);
				continue;
			}
			unsigned int length = size - 1;
			if (length % 8) {
				Errorf("Encrypted packet of length %d - must be a multiple of 8 plus 1", length);
				continue;
			}
			unsigned char key[8];
			memcpy(key, &Peers[peer].SharedKey, sizeof(key));
			DES_CBC_CTX context;
			DES_CBCInit(&context, key, DesStart, 0);
			DES_CBCUpdate(&context, decrypted + 1, data + 1, length);
			DES_CBCRestart(&context);
			memset(&context, 0, sizeof(context));
			decrypted[0] = data[0];
			packet = (netPacket *)decrypted;
			if (((packet->Size - 1 + 7) & ~7) + 1 != size) {
				Warningf("Invalid or malicious message with reported length %d (actually %d) dropped (encrypted)", packet->Size, size);
				Warningf("  The message thought it was of type (%d) %s", packet->Command, GetPacketName(packet->Command));
				continue;
			}
		} else if (packet->Size != size) {
			Warningf("Invalid or malicious message with reported length %d (actually %d) dropped (unencrypted)", packet->Size, size);
			Warningf("  The message thought it was of type (%d) %s", packet->Command, GetPacketName(packet->Command));
			continue;
		}
		if (!packet->CheckDigest()) {
			Warningf("Invalid or malicious message (%d) with bad MD5 digest dropped", packet->Command);
			continue;
		}

		if (packet->Command == PEER_QUERY_HOSTS) {
			HandleQueryHosts(packet, from);
			continue;
		}
		if (packet->Command == PEER_HOST_INFO) {
			HandleHostInfo(packet, from);
			continue;
		}
		if (peer == MyIndex && MyIndex != -1)
			Displayf("Why did I receive a message from myself of type %d (%s)?", packet->Command, GetPacketName(packet->Command));
		if (packet->Command == PEER_REQUEST_JOIN) {
			if (MyIndex != 0) {
				Displayf("Received join request even though we are not hosting.");
				SendRefusal(from, QUIT_NOT_HOSTING);
			} else if (peer != -1) {
				Displayf("Received join request from peer %d.", peer);
			} else {
				int joined = HandleRequestJoin((netRequestJoinPacket *)packet, from);
				if (joined == -1)
					continue;
				peer = joined;
				PeerJoined(peer);
			}
		} else if (packet->Command == PEER_NEW_JOIN) {
			if (!HandleNewJoin((netNewJoinPacket *)packet, from))
				continue;
		} else if (packet->Command == PEER_WELCOME) {
			if (!HandleWelcome((netWelcomePacket *)packet, from))
				continue;
		}

		if (peer != -1) {
			ProcessAck(packet->Ack, peer);
			if (IsReliable(packet->Sequence)) {
				if (packet->Command == PEER_ACK) {
					HandleAck(packet, peer);
					continue;
				}
				if (!CheckReliable(packet, peer))
					continue;
			} else if (!CheckUnreliable(packet, peer)) {
				continue;
			}
			if (packet->Command == PEER_QUIT)
				HandleQuit((netQuitPacket *)packet, peer);
			else if (packet->Command == PEER_PHASE_STARTING)
				HandlePhaseStarting((netPhasePacket *)packet, peer);
			else if (packet->Command == PEER_PHASE_READY)
				HandlePhaseReady((netPhasePacket *)packet, peer);
			else if (packet->Command == PEER_PHASE_GO)
				HandlePhaseGo((netPhasePacket *)packet, peer);
			else if (packet->Command == PEER_PHASE_GO_ACK)
				HandlePhaseGoAck((netPhasePacket *)packet, peer);
			else if (packet->Command >= PEER_FIRST_GAME_PACKET)
				ReceivePacket(packet, peer);
		} else if (netIO::Verbosity >= 1) {
			char address[32];
			Warningf("Ignored message from unknown peer at %s", from.GetString(address));
			Displayf("Known peers include:");
			for (int i = 0; i < MaxPeers; i++) {
				if (ValidMask & (1 << i))
					Displayf("Peer %d is at %s", i, Peers[i].Address.GetString(address));
			}
		}
	}
}
