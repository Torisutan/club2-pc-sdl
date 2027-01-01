// The file name is lobby.cpp and the class name mcLobby is in its messages. p_mcLobby is in the community list.
#ifndef MCGAME_LOBBY_H
#define MCGAME_LOBBY_H

#include "atl/string.h"
#include "data/base.h"
#include "gamespy/peer.h"

class netAddress;
struct sockaddr_in;

// A list with one pointer to the next in each entry. The names of the methods are ours. The compiler's own copies start at 0x00538CB0.
template <class T> class mcLobbyList {
public:
	struct Node {
		Node() { Next = 0; }

		T Data;
		Node *Next;
	};

	mcLobbyList() { First = 0; Last = 0; Count = 0; }

	T &operator[](int index);                            // the one with this number
	void Add(Node *node);
	Node *RemoveFirst();
	Node *RemoveNext(Node *previous);                    // the one after this, or the first one without it
	Node *RemoveAfter(Node *previous);

	Node *First;
	Node *Last;
	int Count;
};

// The exe has it for the servers at 0x00418FC0.
template <class T> T &mcLobbyList<T>::operator[](int index)
{
	Node *node = First;
	while (index) {
		index--;
		node = node->Next;
	}
	return node->Data;
}

template <class T> void mcLobbyList<T>::Add(Node *node)
{
	Node *last = Last;
	Last = node;
	if (last)
		last->Next = node;
	if (!First)
		First = node;
	Count++;
}

template <class T> typename mcLobbyList<T>::Node *mcLobbyList<T>::RemoveFirst()
{
	Node *node = First;
	if (node) {
		First = node->Next;
		node->Next = 0;
		if (Last == node)
			Last = 0;
		Count--;
	}
	return node;
}

template <class T> typename mcLobbyList<T>::Node *mcLobbyList<T>::RemoveNext(Node *previous)
{
	if (!previous)
		return RemoveFirst();
	Node *node = previous->Next;
	if (node) {
		previous->Next = node->Next;
		node->Next = 0;
		if (!previous->Next)
			Last = previous;
		Count--;
	}
	return node;
}

template <class T> typename mcLobbyList<T>::Node *mcLobbyList<T>::RemoveAfter(Node *previous)
{
	Node *node = previous->Next;
	if (node) {
		previous->Next = node->Next;
		node->Next = 0;
		if (!previous->Next)
			Last = previous;
		Count--;
	}
	return node;
}

// A group of chat rooms.
class mcLobbyRoom : public datBase {
public:
	mcLobbyRoom() { GroupID = 0; Server = 0; NumPlaying = 0; NumGames = 0; MaxWaiting = 0; NumWaiting = 0; }
	virtual ~mcLobbyRoom() {}

	atString Name;                                       // +0x04
	int GroupID;                                         // +0x0C
	SBServer Server;
	int NumWaiting;                                      // +0x14
	int MaxWaiting;
	int NumGames;                                        // +0x1C
	int NumPlaying;
};

// A game in the list of games.
class mcLobbyServer : public datBase {
public:
	mcLobbyServer() { Server = 0; Staging = 0; }
	virtual ~mcLobbyServer() {}

	void SetName(const char *name) { Name = name; }

	atString Name;                                       // +0x04
	SBServer Server;                                     // +0x0C
	int Staging;                                         // +0x10, not 0 if the game has not started yet
};

// Someone in a chat room.
class mcLobbyPlayer : public datBase {
public:
	virtual ~mcLobbyPlayer() {}

	atString Name;                                       // +0x04
};

// What the list of games says about our own game.
struct mcLobbyMatch {
	bool HasPassword;                                    // +0x00
	int City;                                            // +0x04
	int Type;
	int Hook;                                            // +0x0C, the hookman
	int Race;
	int Team;                                            // +0x14
	int TimeOfDay;
	int Weather;                                         // +0x1C
	int Powerups;
	int Cars;                                            // +0x24
};

// The connection to the servers of GameSpy: chat rooms, the list of games, and the report of our own game.
class mcLobby : public datBase {
public:
	// The results of HandleNatCompleted: those of NegotiateResult in the NAT negotiation SDK.
	enum { NatSuccess, NatDeadbeatPartner, NatInitTimeout, NatPingTimeout, NatUnknownError };
	// What the list of games says about a game, beside the keys of the SDK: the members of mcLobbyMatch.
	enum {
		KEY_CITY = NUM_RESERVED_KEYS, KEY_TYPE, KEY_HOOK, KEY_RACE, KEY_TEAM, KEY_TIME_OF_DAY, KEY_WEATHER, KEY_POWERUPS, KEY_CARS,
		KEY_HAS_PASSWORD, KEY_UNMANGLED_NAME = 62, KEY_VERSION
	};
	enum { MaxGames = 50 };
	enum {
		STATE_OFFLINE = 1,
		STATE_REPORTING = 2,
		STATE_CONNECTED = 4,
		STATE_FAILED = 6,
		STATE_IN_TITLE_ROOM = 7,
		STATE_IN_GROUP_ROOM = 8,
		STATE_IN_STAGING_ROOM = 9
	};

	mcLobby();                                           // 0x005386B0
	virtual ~mcLobby();                                  // 0x00537BD0

	// The answers of the peer SDK, with the arguments of its callbacks. HandleListingGames, HandleListGroupRooms, HandleJoinRoom,
	// HandleCreateStagingRoom, HandlePlayerLeft, HandlePlayerChangedNick, HandleQRPlayerKey and HandleQRCount are in the messages or the
	// community list; the other names are ours, after those of the callbacks.
	virtual void HandleConnect(PEER peer, int success);  // +0x04
	virtual void HandleEnumPlayers(PEER peer, int success, int roomType, int index, const char *nick, int flags);	// +0x08
	virtual void HandleListingGames(PEER peer, int success, const char *name, SBServer server, int staging, int message, int progress);	// +0x0C
	virtual void HandleListGroupRooms(PEER peer, int success, int groupID, SBServer server, const char *name, int numWaiting, int maxWaiting,
		int numGames, int numPlaying);                   // +0x10
	virtual void HandleJoinRoom(PEER peer, int success, int result, int roomType);	// +0x14
	virtual void HandleCreateStagingRoom(PEER peer, int success, int result, int roomType);	// +0x18
	virtual void HandleNickError(PEER peer, int type, const char *badNick);	// +0x1C
	virtual void HandleDisconnected(PEER peer, const char *reason) {}	// +0x20
	virtual void HandleRoomMessage(PEER peer, int roomType, const char *nick, const char *message, int messageType);	// +0x24
	virtual void HandleRoomUTM(PEER peer, int roomType, const char *nick, const char *command, const char *parameters, int authenticated);	// +0x28
	virtual void HandleRoomNameChanged(PEER peer, int roomType) {}	// +0x2C
	virtual void HandleRoomModeChanged(PEER peer, int roomType, CHATChannelMode *mode) {}	// +0x30
	virtual void HandlePlayerMessage(PEER peer, const char *nick, const char *message, int messageType);	// +0x34
	virtual void HandlePlayerUTM(PEER peer, const char *nick, const char *command, const char *parameters, int authenticated) {}	// +0x38
	virtual void HandleReadyChanged(PEER peer, const char *nick, bool ready) {}	// +0x3C
	virtual void HandleGameStarted(PEER peer, unsigned int ip, const char *message);	// +0x40
	virtual void HandlePlayerJoined(PEER peer, int roomType, const char *nick);	// +0x44
	virtual void HandlePlayerLeft(PEER peer, int roomType, const char *nick, const char *reason);	// +0x48
	virtual void HandleKicked(PEER peer, int roomType, const char *nick, const char *reason);	// +0x4C
	virtual void HandleNewPlayerList(PEER peer, int roomType) {}	// +0x50
	virtual void HandlePlayerChangedNick(PEER peer, int roomType, const char *oldNick, const char *newNick);	// +0x54
	virtual void HandlePlayerInfo(PEER peer, int roomType, const char *nick, unsigned int ip, int profileID) {}	// +0x58
	virtual void HandlePlayerFlagsChanged(PEER peer, int roomType, const char *nick, int oldFlags, int newFlags) {}	// +0x5C
	virtual void HandlePing(PEER peer, const char *nick, int ping) {}	// +0x60
	virtual void HandleCrossPing(PEER peer, const char *nick1, const char *nick2, int crossPing) {}	// +0x64
	virtual void HandleGlobalKeyChanged(PEER peer, const char *nick, const char *key, const char *value) {}	// +0x68
	virtual void HandleRoomKeyChanged(PEER peer, int roomType, const char *nick, const char *key, const char *value) {}	// +0x6C
	// The server of GameSpy asks for the settings of our game.
	virtual void HandleQRServerKey(PEER peer, int key, qr2_buffer_t buffer);	// +0x70
	virtual void HandleQRPlayerKey(PEER peer, int key, int index, qr2_buffer_t buffer);	// +0x74
	virtual void HandleQRTeamKey(PEER peer, int key, int index, qr2_buffer_t buffer);	// +0x78
	virtual void HandleQRKeyList(PEER peer, int type, qr2_keybuffer_t keys) {}	// +0x7C
	virtual int HandleQRCount(PEER peer, int type) { return 0; }	// +0x80
	virtual void HandleQRAddError(PEER peer, int error, const char *message) {}	// +0x84
	// Someone behind a router wants to join. Those two are the answers of the NAT negotiation SDK.
	virtual void HandleQRNatNegotiate(PEER peer, int cookie);	// +0x88
	virtual void HandleNatProgress(int state) {}         // +0x8C
	virtual void HandleNatCompleted(int result, int socket, const sockaddr_in *from);	// +0x90
	// Shows a line of the chat. The color comes from the name of the sender, a guess: this one does not use it.
	virtual void Print(const char *text, unsigned int color, int);	// +0x94, our name
	virtual void SendMessageToRoom(const char *message, int roomType, int messageType);	// +0x98, our name
	// A packet for GameSpy that came to the port of the game. Our names.
	virtual void ReceiveGameSpyPacket(const char *data, int size, const netAddress &from);	// +0x9C
	virtual void ReceiveNatPacket(const char *data, int size, const netAddress &from);	// +0xA0

	static void Destroy();                               // 0x00537BB0
	static const char *GetKeyName(int key);              // 0x00538650
	static const char *GetKeyTypeName(int type);         // 0x00538660
	unsigned int GetPublicIP();                          // 0x005384E0
	void SendNatCookie(const netAddress &to, int cookie);	// 0x00538510, by way of the server
	void BeginNat(int cookie, bool client, void *user);  // 0x00538590, opens a way to a computer behind a router
	void StopNat(int cookie);                            // 0x005385D0
	void ShutdownNat();                                  // 0x005385F0
	bool StartReporting();                               // 0x00538600, puts Match in the list of games
	void MatchChanged();                                 // 0x00538640
	bool StopReporting();                                // 0x00539720
	bool Init(const char *userName, const char *nick);   // 0x005387C0
	void Shutdown();                                     // 0x005397B0
	void Update();                                       // 0x00538C50
	void Draw();                                         // 0x005C3560, empty
	void StartListing(const char *filter);               // 0x005395D0
	void StopListing();                                  // 0x00539610
	void ListPlayers(int roomType);                      // 0x00539640
	void LeaveTitleRoom();                               // 0x00539670
	void LeaveGroupRoom();                               // 0x005396C0
	void LeaveStagingRoom();                             // 0x00539750
	void ClearRooms();                                   // 0x005394B0
	void ClearPlayers(int roomType);                     // 0x00539500
	void ClearPlayers();                                 // 0x00539560
	void ClearServers();                                 // 0x00539580

	PEER Peer;                                           // +0x004
	char Nick[256];                                      // +0x008
	int NumNickErrors;                                   // +0x108
	int Unknown10C;                                      // 0
	char Title[32];                                      // +0x110, of the game, for GameSpy, and its key
	char SecretKey[16];                                  // +0x130
	char ListTitle[32];                                  // +0x140, the same for the list of games
	char ListSecretKey[16];                              // +0x160
	int MaxUpdates;                                      // +0x170, at a time, of the list of games
	char Version[16];                                    // +0x174
	PEERBool PingRooms[NumRooms];                        // +0x184
	PEERBool CrossPingRooms[NumRooms];                   // +0x190
	PEERBool NatEnabled;                                 // +0x19C
	int NatTimeout;                                      // +0x1A0, how many updates the NAT negotiation still needs, or -1
	int Unknown1A4;                                      // 0
	char UserName[256];                                  // +0x1A8
	int Unknown2A8;                                      // 1
	mcLobbyList<mcLobbyRoom> Rooms;                      // +0x2AC
	mcLobbyList<mcLobbyServer> Servers;                  // +0x2B8
	mcLobbyList<mcLobbyPlayer> Players[NumRooms];        // +0x2C4, for each type of room
	int State;                                           // +0x2E8, STATE_
	int InRoom[NumRooms];                                // +0x2EC
	int Connected;                                       // +0x2F8
	bool Listing;                                        // +0x2FC
	bool ListComplete;                                   // +0x2FD
	int SelectedRoom;                                    // +0x300, from 1, or 0
	int SelectedServer;                                  // +0x304, the same
	mcLobbyMatch Match;                                  // +0x308
};

extern mcLobby *p_mcLobby;                               // 0x006C2C40

#endif
