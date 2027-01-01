// The file name is in the exe, next to its allocations. For the names see the header.
#include "mcgame/lobby.h"

#include <string.h>
#include <winsock.h>
#undef GetClassName	// it would rename the virtual functions of the classes that follow
#include "core/new.h"
#include "core/output.h"
#include "data/random.h"
#include "data/string.h"
#include "gamespy/natneg.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "net/netio.h"


// #line gives an allocation its original line number, which the exe holds.

static const char *GameSpyTitle = "mclub2pc";           // 0x0066304C, of the game, and its key
static const char *GameSpyKey = "y6E3c9";                // 0x00663050
static const char *GameSpyListTitle = "mclub2pc";       // 0x00663054, the same again for the list of games
static const char *GameSpyListKey = "y6E3c9";            // 0x00663058
static const char *GameSpyVersion = "2.00";              // 0x0066305C
const char *RoomNames[] = { "TitleRoom", "GroupRoom", "StagingRoom" };	// 0x00663088

mcLobby *p_mcLobby;                                      // 0x006C2C40

// What we want to know about each game of the list.
static const unsigned char ListFields[] = {
	NUMPLAYERS_KEY, MAXPLAYERS_KEY, mcLobby::KEY_CITY, mcLobby::KEY_TYPE, mcLobby::KEY_HOOK, mcLobby::KEY_RACE, mcLobby::KEY_TEAM,
	mcLobby::KEY_TIME_OF_DAY, mcLobby::KEY_WEATHER, mcLobby::KEY_POWERUPS, mcLobby::KEY_CARS, mcLobby::KEY_HAS_PASSWORD, mcLobby::KEY_VERSION
};
static int NumListFields = sizeof(ListFields);           // 0x00663060

// The names of the players in the chat have a color each. Our name.
// 0x00537B70
unsigned int __fastcall HashName(const char *name)
{
	unsigned int hash = 0;
	const char *s = name;
	while (*s) {
		hash = (hash << 4) + *s;
		unsigned int high = hash & 0xF0000000;
		if (high)
			hash ^= (high >> 24) ^ high;
		s++;
	}
	return hash;
}

// 0x00537BB0
void mcLobby::Destroy()
{
	delete p_mcLobby;
	p_mcLobby = 0;
}

// 0x00537BD0
mcLobby::~mcLobby()
{
}

// The callbacks of the SDK. Our names.
// 0x00537BE0
static void EnumPlayersCallback(PEER peer, PEERBool success, RoomType roomType, int index, const char *nick, int flags, void *param)
{
	((mcLobby *)param)->HandleEnumPlayers(peer, success, roomType, index, nick, flags);
}

// 0x00537C10
static void ListingGamesCallback(PEER peer, PEERBool success, const char *name, SBServer server, PEERBool staging, int msg, int progress, void *param)
{
	((mcLobby *)param)->HandleListingGames(peer, success, name, server, staging, msg, progress);
}

// 0x00537C40
static void DisconnectedCallback(PEER peer, const char *reason, void *param)
{
	((mcLobby *)param)->HandleDisconnected(peer, reason);
}

// 0x00537C60
static void RoomMessageCallback(PEER peer, RoomType roomType, const char *nick, const char *message, MessageType messageType, void *param)
{
	((mcLobby *)param)->HandleRoomMessage(peer, roomType, nick, message, messageType);
}

// 0x00537C90
static void RoomUTMCallback(PEER peer, RoomType roomType, const char *nick, const char *command, const char *parameters, PEERBool authenticated, void *param)
{
	((mcLobby *)param)->HandleRoomUTM(peer, roomType, nick, command, parameters, authenticated);
}

// 0x00537CC0
static void RoomNameChangedCallback(PEER peer, RoomType roomType, void *param)
{
	((mcLobby *)param)->HandleRoomNameChanged(peer, roomType);
}

// 0x00537CE0
static void RoomModeChangedCallback(PEER peer, RoomType roomType, CHATChannelMode *mode, void *param)
{
	((mcLobby *)param)->HandleRoomModeChanged(peer, roomType, mode);
}

// 0x00537D00
static void PlayerMessageCallback(PEER peer, const char *nick, const char *message, MessageType messageType, void *param)
{
	((mcLobby *)param)->HandlePlayerMessage(peer, nick, message, messageType);
}

// 0x00537D20
static void PlayerUTMCallback(PEER peer, const char *nick, const char *command, const char *parameters, PEERBool authenticated, void *param)
{
	((mcLobby *)param)->HandlePlayerUTM(peer, nick, command, parameters, authenticated);
}

// 0x00537D50
static void ReadyChangedCallback(PEER peer, const char *nick, PEERBool ready, void *param)
{
	((mcLobby *)param)->HandleReadyChanged(peer, nick, ready == PEERTrue);
}

// 0x00537D70
static void GameStartedCallback(PEER peer, unsigned int IP, const char *message, void *param)
{
	((mcLobby *)param)->HandleGameStarted(peer, IP, message);
}

// 0x00537D90
static void PlayerJoinedCallback(PEER peer, RoomType roomType, const char *nick, void *param)
{
	((mcLobby *)param)->HandlePlayerJoined(peer, roomType, nick);
}

// 0x00537DB0
static void PlayerLeftCallback(PEER peer, RoomType roomType, const char *nick, const char *reason, void *param)
{
	((mcLobby *)param)->HandlePlayerLeft(peer, roomType, nick, reason);
}

// 0x00537DD0
static void KickedCallback(PEER peer, RoomType roomType, const char *nick, const char *reason, void *param)
{
	((mcLobby *)param)->HandleKicked(peer, roomType, nick, reason);
}

// 0x00537DF0
static void NewPlayerListCallback(PEER peer, RoomType roomType, void *param)
{
	((mcLobby *)param)->HandleNewPlayerList(peer, roomType);
}

// 0x00537E10
static void PlayerChangedNickCallback(PEER peer, RoomType roomType, const char *oldNick, const char *newNick, void *param)
{
	((mcLobby *)param)->HandlePlayerChangedNick(peer, roomType, oldNick, newNick);
}

// 0x00537E30
static void PlayerInfoCallback(PEER peer, RoomType roomType, const char *nick, unsigned int IP, int profileID, void *param)
{
	((mcLobby *)param)->HandlePlayerInfo(peer, roomType, nick, IP, profileID);
}

// 0x00537E60
static void PlayerFlagsChangedCallback(PEER peer, RoomType roomType, const char *nick, int oldFlags, int newFlags, void *param)
{
	((mcLobby *)param)->HandlePlayerFlagsChanged(peer, roomType, nick, oldFlags, newFlags);
}

// 0x00537E90
static void PingCallback(PEER peer, const char *nick, int ping, void *param)
{
	((mcLobby *)param)->HandlePing(peer, nick, ping);
}

// 0x00537EB0
static void CrossPingCallback(PEER peer, const char *nick1, const char *nick2, int crossPing, void *param)
{
	((mcLobby *)param)->HandleCrossPing(peer, nick1, nick2, crossPing);
}

// 0x00537ED0
static void GlobalKeyChangedCallback(PEER peer, const char *nick, const char *key, const char *value, void *param)
{
	((mcLobby *)param)->HandleGlobalKeyChanged(peer, nick, key, value);
}

// 0x00537EF0
static void RoomKeyChangedCallback(PEER peer, RoomType roomType, const char *nick, const char *key, const char *value, void *param)
{
	((mcLobby *)param)->HandleRoomKeyChanged(peer, roomType, nick, key, value);
}

// 0x00537F20
static void QRServerKeyCallback(PEER peer, int key, qr2_buffer_t buffer, void *param)
{
	((mcLobby *)param)->HandleQRServerKey(peer, key, buffer);
}

// 0x00537F40
static void QRPlayerKeyCallback(PEER peer, int key, int index, qr2_buffer_t buffer, void *param)
{
	((mcLobby *)param)->HandleQRPlayerKey(peer, key, index, buffer);
}

// 0x00537F60
static void QRTeamKeyCallback(PEER peer, int key, int index, qr2_buffer_t buffer, void *param)
{
	((mcLobby *)param)->HandleQRTeamKey(peer, key, index, buffer);
}

// 0x00537F80
static void QRKeyListCallback(PEER peer, qr2_key_type type, qr2_keybuffer_t keyBuffer, void *param)
{
	((mcLobby *)param)->HandleQRKeyList(peer, type, keyBuffer);
}

// 0x00537FA0
static int QRCountCallback(PEER peer, qr2_key_type type, void *param)
{
	return ((mcLobby *)param)->HandleQRCount(peer, type);
}

// 0x00537FC0
static void QRAddErrorCallback(PEER peer, int error, char *errorString, void *param)
{
	((mcLobby *)param)->HandleQRAddError(peer, error, errorString);
}

// The negotiation can also belong to a game that has already started: then the net manager has it.
// 0x00537FE0
static void QRNatNegotiateCallback(PEER peer, int cookie, void *param)
{
	if (p_mcLobby && param == p_mcLobby)
		((mcLobby *)param)->HandleQRNatNegotiate(peer, cookie);
	else
		NETMGR->BeginNat(cookie, param);
}

// 0x00538060, not matched yet: docs/wip/lobby.cpp
void NegotiateCompletedCallback(NegotiateResult result, unsigned int gamesocket, sockaddr_in *remoteaddr, void *userdata);

// 0x00538020
static void NegotiateProgressCallback(NegotiateState state, void *userdata)
{
	if (p_mcLobby && userdata == p_mcLobby)
		((mcLobby *)userdata)->HandleNatProgress(state);
	else
		NETMGR->HandleNatProgress(state, userdata);
}


// 0x00538060
void NegotiateCompletedCallback(NegotiateResult result, unsigned int gamesocket, sockaddr_in *remoteaddr, void *userdata)
{
	Displayf("Got NegotiateCompletedCallback - result=%d  gamesocket=%d  param=0x%08X", result, gamesocket, userdata);
	if (p_mcLobby && userdata == p_mcLobby) {
		((mcLobby *)userdata)->HandleNatCompleted(result, gamesocket, remoteaddr);
	} else {
		netAddress address;
		if (remoteaddr)
			address.Set(SwapBytes((unsigned int)remoteaddr->sin_addr.s_addr), SwapBytes(remoteaddr->sin_port));
		NETMGR->HandleNegotiateCompleted(result, address, userdata);
	}
}

// 0x00538160
void mcLobby::HandleConnect(PEER peer, int success)
{
	Connected = success;
	Print("Connected to Server", 0, 0);
	if (!Connected) {
		State = STATE_OFFLINE;
		Errorf("Failed to connect");
	} else {
		State = STATE_CONNECTED;
	}
}

// Tries again with one more digit at the end.
// 0x005381C0
void mcLobby::HandleNickError(PEER peer, int type, const char *badNick)
{
	Errorf("Nickname error - '%s' probably already taken", Nick);
	if (strlen(Nick) > 100)
		Nick[0] = 0;
	NumNickErrors++;
	datRandom random;
	random.SetSeed(current_time());
	int digit = random.irand() % 10 + '0';
	int length = strlen(Nick);
	Nick[length] = digit;
	Nick[length + 1] = 0;
	peerRetryWithNick(peer, Nick);
}

// 0x00538250
void mcLobby::HandleRoomMessage(PEER peer, int roomType, const char *nick, const char *message, int messageType)
{
	char text[256];
	formatf(text, sizeof(text), "(%s) %s: %s", RoomNames[roomType], nick, message);
	Print(text, HashName(nick), 0);
	if (strlen(message) > 5 && !strnicmp(message, "echo", 4))
		peerMessageRoom(peer, (RoomType)roomType, message + 5, (MessageType)messageType);
}

// 0x00538310
void mcLobby::HandleRoomUTM(PEER peer, int roomType, const char *nick, const char *command, const char *parameters, int authenticated)
{
}

// 0x00538320
void mcLobby::HandlePlayerMessage(PEER peer, const char *nick, const char *message, int messageType)
{
	char text[256];
	formatf(text, sizeof(text), "(PRIVATE) %s: %s", nick, message);
	Print(text, HashName(nick), 0);
}

// 0x00538380
void mcLobby::HandleGameStarted(PEER peer, unsigned int ip, const char *message)
{
	char text[256];
	in_addr address;
	address.s_addr = ip;
	formatf(text, sizeof(text), "The game is starting at %s%s%s", inet_ntoa(address), message && message[0] ? ": " : "", message);
	Print(text, 0, 0);
}

// 0x005383F0
void mcLobby::HandleKicked(PEER peer, int roomType, const char *nick, const char *reason)
{
}

// 0x00538400
void mcLobby::HandleNatCompleted(int result, int socket, const sockaddr_in *from)
{
	switch (result) {
	case NatSuccess:
		return;
	case NatInitTimeout:
		Errorf("Unable to communicate with NAT negotiation server");
		break;
	case NatPingTimeout:
		Errorf("NAT negotiation failure - ping to guessed port failed");
		break;
	case NatUnknownError:
		Errorf("Unknown error with NAT negotiation server");
		break;
	case NatDeadbeatPartner:
		Errorf("Partner did not register with the NAT server");
		break;
	}
}

// 0x00538470
void mcLobby::Print(const char *text, unsigned int color, int)
{
	Displayf(text);
}

// 0x00538480
void mcLobby::SendMessageToRoom(const char *message, int roomType, int messageType)
{
	peerMessageRoom(Peer, (RoomType)roomType, message, (MessageType)messageType);
}

// 0x005384A0
void mcLobby::ReceiveGameSpyPacket(const char *data, int size, const netAddress &from)
{
	peerParseQuery(Peer, (char *)data, size, (sockaddr *)&from);
}

// 0x005384C0
void mcLobby::ReceiveNatPacket(const char *data, int size, const netAddress &from)
{
	NNProcessData((char *)data, size, (sockaddr_in *)&from);
}

// 0x005384E0
unsigned int mcLobby::GetPublicIP()
{
	return SwapBytes(peerGetPublicIP(Peer));
}

// 0x00538510
void mcLobby::SendNatCookie(const netAddress &to, int cookie)
{
	peerSendNatNegotiateCookie(Peer, SwapBytes(to.GetIP()), to.GetPort(), cookie);
}

// 0x00538590
void mcLobby::BeginNat(int cookie, bool client, void *user)
{
	NNBeginNegotiationWithSocket(netIO::GetSocket(), cookie, client, NegotiateProgressCallback, NegotiateCompletedCallback, user);
	NatTimeout = -1;
}

// 0x005385D0
void mcLobby::StopNat(int cookie)
{
	NatTimeout = 500;
	NNCancel(cookie);
}

// 0x005385F0
void mcLobby::ShutdownNat()
{
	NNFreeNegotiateList();
}

// 0x00538600
bool mcLobby::StartReporting()
{
	State = STATE_REPORTING;
	return peerStartReportingWithSocket(Peer, netIO::GetSocket(), netIO::LocalAddress.GetPort()) == PEERTrue;
}

// 0x00538640
void mcLobby::MatchChanged()
{
	peerStateChanged(Peer);
}

// 0x00538650
const char *mcLobby::GetKeyName(int key)
{
	return qr2_registered_key_list[key];
}

// 0x00538660
const char *mcLobby::GetKeyTypeName(int type)
{
	switch (type) {
	case key_server:
		return "server";
	case key_player:
		return "player";
	case key_team:
		return "team";
	default:
		return "unknown";
	}
}

// 0x005386B0
mcLobby::mcLobby()
{
	int i;
	Peer = 0;
	Nick[0] = 0;
	Unknown10C = 0;
	Title[0] = 0;
	SecretKey[0] = 0;
	ListTitle[0] = 0;
	ListSecretKey[0] = 0;
	MaxUpdates = 20;
	for (i = 0; i < NumRooms; i++) {
		CrossPingRooms[i] = PEERFalse;
		PingRooms[i] = PEERFalse;
	}
	Unknown2A8 = 1;
	State = STATE_OFFLINE;
	Unknown1A4 = 0;
	UserName[0] = 0;
	NatEnabled = PEERFalse;
	NatTimeout = 0;
	for (i = 0; i < NumRooms; i++)
		InRoom[i] = 0;
	Connected = 0;
	Listing = false;
	ListComplete = false;
	SelectedRoom = 0;
	SelectedServer = 0;
}

// 0x005387C0
bool mcLobby::Init(const char *userName, const char *nick)
{
	strcpy(Nick, nick);
	strcpy(Title, GameSpyTitle);
	strcpy(SecretKey, GameSpyKey);
	strcpy(ListTitle, GameSpyListTitle);
	strcpy(ListSecretKey, GameSpyListKey);
	strcpy(Version, GameSpyVersion);
	strcpy(UserName, userName);

	static PEERCallbacks callbacks;
	memset(&callbacks, 0, sizeof(callbacks));
	callbacks.disconnected = DisconnectedCallback;
	callbacks.roomMessage = RoomMessageCallback;
	callbacks.roomUTM = RoomUTMCallback;
	callbacks.roomNameChanged = RoomNameChangedCallback;
	callbacks.roomModeChanged = RoomModeChangedCallback;
	callbacks.playerMessage = PlayerMessageCallback;
	callbacks.playerUTM = PlayerUTMCallback;
	callbacks.readyChanged = ReadyChangedCallback;
	callbacks.gameStarted = GameStartedCallback;
	callbacks.playerJoined = PlayerJoinedCallback;
	callbacks.playerLeft = PlayerLeftCallback;
	callbacks.kicked = KickedCallback;
	callbacks.newPlayerList = NewPlayerListCallback;
	callbacks.playerChangedNick = PlayerChangedNickCallback;
	callbacks.playerInfo = PlayerInfoCallback;
	callbacks.playerFlagsChanged = PlayerFlagsChangedCallback;
	callbacks.ping = PingCallback;
	callbacks.crossPing = CrossPingCallback;
	callbacks.globalKeyChanged = GlobalKeyChangedCallback;
	callbacks.roomKeyChanged = RoomKeyChangedCallback;
	callbacks.qrServerKey = QRServerKeyCallback;
	callbacks.qrPlayerKey = QRPlayerKeyCallback;
	callbacks.qrTeamKey = QRTeamKeyCallback;
	callbacks.qrKeyList = QRKeyListCallback;
	callbacks.qrCount = QRCountCallback;
	callbacks.qrAddError = QRAddErrorCallback;
	callbacks.qrNatNegotiateCallback = QRNatNegotiateCallback;
	callbacks.param = this;

	qr2_register_key(MAXPLAYERS_KEY, "maxplayers");
	qr2_register_key(NUMPLAYERS_KEY, "numplayers");
	qr2_register_key(KEY_CITY, "city");
	qr2_register_key(KEY_TYPE, "type");
	qr2_register_key(KEY_HOOK, "hook");
	qr2_register_key(KEY_RACE, "race");
	qr2_register_key(KEY_TEAM, "team");
	qr2_register_key(KEY_TIME_OF_DAY, "tod");
	qr2_register_key(KEY_WEATHER, "weather");
	qr2_register_key(KEY_POWERUPS, "powerups");
	qr2_register_key(KEY_CARS, "cars");
	qr2_register_key(KEY_HAS_PASSWORD, "haspass");
	qr2_register_key(KEY_VERSION, "protover");

	NETMGR->GameSpyReady = true;
	Peer = peerInitialize(&callbacks);
	if (!Peer) {
		Errorf("Failed to init");
		NETMGR->GameSpyReady = false;
		return false;
	}
	NatEnabled = PEERTrue;
	if (!peerSetTitle(Peer, Title, SecretKey, ListTitle, ListSecretKey, NETMGR->GetVersion(), MaxUpdates, PEERTrue, PingRooms, CrossPingRooms)) {
		peerShutdown(Peer);
		Errorf("Failed to set the title");
		Peer = 0;
		return false;
	}
	return true;
}

// 0x00538AF0
void mcLobby::HandlePlayerChangedNick(PEER peer, int roomType, const char *oldNick, const char *newNick)
{
	mcLobbyList<mcLobbyPlayer>::Node *player = Players[roomType].First;
	while (player) {
		if (!strcmp(oldNick, player->Data.Name)) {
			player->Data.Name = newNick;
			char text[256];
			formatf(text, sizeof(text), "%s in %s changed nicks to %s", oldNick, RoomNames[roomType], newNick);
			Print(text, HashName(oldNick), 0);
			return;
		}
		player = player->Next;
	}
	Errorf("HandlePlayerChangedNick - couldn't find player %s in %s", oldNick, RoomNames[roomType]);
}

// The names of the keys are not used: messages that this build does not have, a guess.
// 0x00538C00
void mcLobby::HandleQRServerKey(PEER peer, int key, qr2_buffer_t buffer)
{
	GetKeyName(key);
}

// 0x00538C10
void mcLobby::HandleQRPlayerKey(PEER peer, int key, int index, qr2_buffer_t buffer)
{
	GetKeyName(key);
}

// 0x00538C20
void mcLobby::HandleQRTeamKey(PEER peer, int key, int index, qr2_buffer_t buffer)
{
	Warningf("Got QR Team Key - index=%d  key=%s", index, GetKeyName(key));
}

// 0x00538C40
void mcLobby::HandleQRNatNegotiate(PEER peer, int cookie)
{
	BeginNat(cookie, false, this);
}

// 0x00538C50
void mcLobby::Update()
{
	if (Peer)
		peerThink(Peer);
	if (NatTimeout) {
		NNThink();
		if (NatTimeout > 0)
			NatTimeout--;
	}
	if (SelectedRoom > Rooms.Count)
		SelectedRoom = Rooms.Count;
	if (SelectedServer > Servers.Count)
		SelectedServer = Servers.Count;
}

// 0x00538E10
void mcLobby::HandleEnumPlayers(PEER peer, int success, int roomType, int index, const char *nick, int flags)
{
	if (!success) {
		Errorf("Enum %s players failed", RoomNames[roomType]);
		return;
	}
	if (index != -1) {
#line 600
		mcLobbyList<mcLobbyPlayer>::Node *player = NEW mcLobbyList<mcLobbyPlayer>::Node;
		player->Data.Name = nick;
		Players[roomType].Add(player);
	}
}

// The values that are read and not used belong to messages that this build does not have, a guess.
// 0x00538EC0
void mcLobby::HandleListingGames(PEER peer, int success, const char *name, SBServer server, int staging, int message, int progress)
{
	if (!success) {
		Errorf("HandleListingGames() - error");
		ListComplete = true;
		return;
	}
	switch (message) {
	case PEER_CLEAR:
		{
			mcLobbyList<mcLobbyServer>::Node *game;
			while ((game = Servers.RemoveFirst()) != 0)
				delete game;
		}
		break;
	case PEER_ADD:
		{
			if (Servers.Count >= MaxGames) {
				Warningf("Maximum number of games reached (%d)", MaxGames);
				return;
			}
#line 644
			mcLobbyList<mcLobbyServer>::Node *game = NEW mcLobbyList<mcLobbyServer>::Node;
			game->Data.SetName(name);
			game->Data.Server = server;
			game->Data.Staging = staging;
			Servers.Add(game);
			SBServerGetStringValue(server, "hostname", "UNKNOWN");
			SBServerGetIntValue(server, "numplayers", 0);
			SBServerGetPing(server);
			SBServerGetStringValue(server, "hostname", "UNKNOWN");
			SBServerGetIntValue(server, "numplayers", 0);
			SBServerGetIntValue(server, "maxplayers", 0);
			SBServerGetIntValue(server, "city", mcRaceConfig::CITY_NONE);
			SBServerGetPing(server);
			if (SBServerGetIntValue(server, "city", mcRaceConfig::CITY_NONE) == mcRaceConfig::CITY_NONE)
				peerUpdateGame(Peer, server, PEERFalse);
			if (SelectedServer == 0)
				SelectedServer = 1;
		}
		break;
	case PEER_UPDATE:
		{
			mcLobbyList<mcLobbyServer>::Node *game = Servers.First;
			while (game) {
				if (game->Data.Server == server)
					break;
				game = game->Next;
			}
			if (!game) {
				Warningf("HandleListingGames() - game server not found");
				return;
			}
			game->Data.SetName(name);
			game->Data.Staging = staging;
			SBServerGetStringValue(server, "hostname", "UNKNOWN");
			SBServerGetIntValue(server, "numplayers", 0);
			SBServerGetPing(server);
		}
		break;
	case PEER_REMOVE:
		{
			mcLobbyList<mcLobbyServer>::Node *previous = 0;
			int index = 1;
			mcLobbyList<mcLobbyServer>::Node *game = Servers.First;
			while (game) {
				if (game->Data.Server == server)
					break;
				previous = game;
				game = game->Next;
				index++;
			}
			if (!game) {
				Errorf("HandleListingGames() - game server not found");
				return;
			}
			SBServerGetStringValue(server, "hostname", "UNKNOWN");
			SBServerGetIntValue(server, "numplayers", 0);
			SBServerGetPing(server);
			if (!previous)
				Servers.RemoveFirst();
			else
				Servers.RemoveNext(previous);
			delete game;
			if (index == SelectedServer)
				Warningf("My selected staging room just disappeared");
		}
		break;
	case PEER_COMPLETE:
		ListComplete = true;
		break;
	default:
		Errorf("HandleListingGames() - unrecognized message");
		break;
	}
}

// 0x005391C0
void mcLobby::HandleListGroupRooms(PEER peer, int success, int groupID, SBServer server, const char *name, int numWaiting, int maxWaiting,
	int numGames, int numPlaying)
{
	if (!success) {
		Errorf("HandleListGroupRooms - failed");
		return;
	}
	if (groupID) {
#line 773
		mcLobbyList<mcLobbyRoom>::Node *room = NEW mcLobbyList<mcLobbyRoom>::Node;
		room->Data.Name = name;
		room->Data.GroupID = groupID;
		room->Data.Server = server;
		room->Data.NumWaiting = numWaiting;
		room->Data.MaxWaiting = maxWaiting;
		room->Data.NumGames = numGames;
		room->Data.NumPlaying = numPlaying;
		Rooms.Add(room);
	}
}

// 0x005392A0
void mcLobby::HandlePlayerJoined(PEER peer, int roomType, const char *nick)
{
#line 978
	mcLobbyList<mcLobbyPlayer>::Node *player = NEW mcLobbyList<mcLobbyPlayer>::Node;
	player->Data.Name = nick;
	Players[roomType].Add(player);
	char text[256];
	formatf(text, sizeof(text), "%s joined the %s", nick, RoomNames[roomType]);
	Print(text, HashName(nick), 0);
}

// 0x00539370
void mcLobby::HandlePlayerLeft(PEER peer, int roomType, const char *nick, const char *reason)
{
	mcLobbyList<mcLobbyPlayer> &players = Players[roomType];
	mcLobbyList<mcLobbyPlayer>::Node *previous = 0;
	mcLobbyList<mcLobbyPlayer>::Node *player = players.First;
	while (player) {
		if (!strcmp(nick, player->Data.Name)) {
			if (previous)
				players.RemoveAfter(previous);
			else
				players.RemoveFirst();
			char text[256];
			if (reason)
				formatf(text, sizeof(text), "%s left the %s: %s", nick, RoomNames[roomType], reason);
			else
				formatf(text, sizeof(text), "%s left the %s", nick, RoomNames[roomType]);
			Print(text, HashName(nick), 0);
			return;
		}
		previous = player;
		player = player->Next;
	}
	Errorf("HandlePlayerLeft - couldn't find player %s in %s", nick, RoomNames[roomType]);
}

// 0x005394B0
void mcLobby::ClearRooms()
{
	mcLobbyList<mcLobbyRoom>::Node *node;
	while ((node = Rooms.RemoveFirst()) != 0)
		delete node;
}

// 0x00539500
void mcLobby::ClearPlayers(int roomType)
{
	mcLobbyList<mcLobbyPlayer>::Node *node;
	while ((node = Players[roomType].RemoveFirst()) != 0)
		delete node;
}

// 0x00539560
void mcLobby::ClearPlayers()
{
	for (int i = 0; i < NumRooms; i++)
		ClearPlayers(i);
}

// 0x00539580
void mcLobby::ClearServers()
{
	mcLobbyList<mcLobbyServer>::Node *node;
	while ((node = Servers.RemoveFirst()) != 0)
		delete node;
}

// 0x005395D0
void mcLobby::StartListing(const char *filter)
{
	ClearServers();
	peerStartListingGames(Peer, ListFields, NumListFields, filter, ListingGamesCallback, this);
	ListComplete = false;
	Listing = true;
}

// 0x00539610
void mcLobby::StopListing()
{
	peerStopListingGames(Peer);
	ListComplete = true;
	Listing = true;
	ClearServers();
}

// 0x00539640
void mcLobby::ListPlayers(int roomType)
{
	ClearPlayers(roomType);
	peerEnumPlayers(Peer, (RoomType)roomType, EnumPlayersCallback, this);
}

// 0x00539670
void mcLobby::LeaveTitleRoom()
{
	peerLeaveRoom(Peer, TitleRoom, "gotta go");
	ClearPlayers(TitleRoom);
	InRoom[TitleRoom] = 0;
	State = InRoom[StagingRoom] ? STATE_IN_STAGING_ROOM : STATE_CONNECTED;
}

// 0x005396C0
void mcLobby::LeaveGroupRoom()
{
	peerLeaveRoom(Peer, GroupRoom, "gotta go");
	ClearPlayers(GroupRoom);
	InRoom[GroupRoom] = 0;
	if (InRoom[StagingRoom])
		State = STATE_IN_STAGING_ROOM;
	else
		State = InRoom[TitleRoom] ? STATE_IN_TITLE_ROOM : STATE_CONNECTED;
}

// 0x00539720
bool mcLobby::StopReporting()
{
	peerStopGame(Peer);
	ClearPlayers(StagingRoom);
	InRoom[StagingRoom] = 0;
	return true;
}

// 0x00539750
void mcLobby::LeaveStagingRoom()
{
	peerLeaveRoom(Peer, StagingRoom, "gotta go");
	ClearPlayers(StagingRoom);
	InRoom[StagingRoom] = 0;
	if (InRoom[TitleRoom])
		State = STATE_IN_TITLE_ROOM;
	else
		State = InRoom[GroupRoom] ? STATE_IN_GROUP_ROOM : STATE_CONNECTED;
}

// 0x005397B0
void mcLobby::Shutdown()
{
	peerStopListingGames(Peer);
	if (InRoom[TitleRoom] == 1)
		LeaveTitleRoom();
	if (InRoom[GroupRoom] == 1)
		LeaveGroupRoom();
	if (InRoom[StagingRoom] == 1)
		LeaveStagingRoom();
	ClearRooms();
	ClearPlayers();
	ClearServers();
	peerDisconnect(Peer);
	peerShutdown(Peer);
	State = STATE_OFFLINE;
	Peer = 0;
}

// 0x00539830
void mcLobby::HandleJoinRoom(PEER peer, int success, int result, int roomType)
{
	if (!success) {
		Warningf("HandleJoinRoom - join failed");
		InRoom[roomType] = 0;
		return;
	}
	InRoom[roomType] = 1;
	ListPlayers(roomType);
	if (roomType == TitleRoom)
		State = STATE_IN_TITLE_ROOM;
	else if (roomType == GroupRoom)
		State = STATE_IN_GROUP_ROOM;
	else if (roomType == StagingRoom)
		State = STATE_IN_STAGING_ROOM;
}

// 0x005398B0
void mcLobby::HandleCreateStagingRoom(PEER peer, int success, int result, int roomType)
{
	if (!success) {
		State = STATE_FAILED;
		Warningf("HandleCreateStagingRoom - create failed");
		InRoom[roomType] = 0;
		return;
	}
	peerStateChanged(Peer);
	InRoom[roomType] = 1;
	ListPlayers(roomType);
	if (roomType == TitleRoom)
		State = STATE_IN_TITLE_ROOM;
	else if (roomType == GroupRoom)
		State = STATE_IN_GROUP_ROOM;
	else if (roomType == StagingRoom)
		State = STATE_IN_STAGING_ROOM;
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void mcLobby::Draw()
{
}
