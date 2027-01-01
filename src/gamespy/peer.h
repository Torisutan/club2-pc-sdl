// The part of the peer SDK of GameSpy that the game calls. Third-party code: the names are those of the public SDK, and what the functions do
// proves which is which.
#ifndef GAMESPY_PEER_H
#define GAMESPY_PEER_H

#include "gamespy/qr2.h"
#include "gamespy/sb_serverbrowsing.h"

struct sockaddr;

#ifdef __cplusplus
extern "C" {
#endif

typedef void *PEER;
typedef enum { PEERFalse, PEERTrue } PEERBool;
typedef enum { TitleRoom, GroupRoom, StagingRoom, NumRooms } RoomType;
typedef enum { NormalMessage, ActionMessage, NoticeMessage } MessageType;

// The messages of peerListingGamesCallback.
enum { PEER_ADD, PEER_UPDATE, PEER_REMOVE, PEER_CLEAR, PEER_COMPLETE };

struct CHATChannelMode;

typedef void (*peerDisconnectedCallback)(PEER peer, const char *reason, void *param);
typedef void (*peerRoomMessageCallback)(PEER peer, RoomType roomType, const char *nick, const char *message, MessageType messageType, void *param);
typedef void (*peerRoomUTMCallback)(PEER peer, RoomType roomType, const char *nick, const char *command, const char *parameters, PEERBool authenticated, void *param);
typedef void (*peerRoomNameChangedCallback)(PEER peer, RoomType roomType, void *param);
typedef void (*peerRoomModeChangedCallback)(PEER peer, RoomType roomType, CHATChannelMode *mode, void *param);
typedef void (*peerPlayerMessageCallback)(PEER peer, const char *nick, const char *message, MessageType messageType, void *param);
typedef void (*peerPlayerUTMCallback)(PEER peer, const char *nick, const char *command, const char *parameters, PEERBool authenticated, void *param);
typedef void (*peerReadyChangedCallback)(PEER peer, const char *nick, PEERBool ready, void *param);
typedef void (*peerGameStartedCallback)(PEER peer, unsigned int IP, const char *message, void *param);
typedef void (*peerPlayerJoinedCallback)(PEER peer, RoomType roomType, const char *nick, void *param);
typedef void (*peerPlayerLeftCallback)(PEER peer, RoomType roomType, const char *nick, const char *reason, void *param);
typedef void (*peerKickedCallback)(PEER peer, RoomType roomType, const char *nick, const char *reason, void *param);
typedef void (*peerNewPlayerListCallback)(PEER peer, RoomType roomType, void *param);
typedef void (*peerPlayerChangedNickCallback)(PEER peer, RoomType roomType, const char *oldNick, const char *newNick, void *param);
typedef void (*peerPlayerInfoCallback)(PEER peer, RoomType roomType, const char *nick, unsigned int IP, int profileID, void *param);
typedef void (*peerPlayerFlagsChangedCallback)(PEER peer, RoomType roomType, const char *nick, int oldFlags, int newFlags, void *param);
typedef void (*peerPingCallback)(PEER peer, const char *nick, int ping, void *param);
typedef void (*peerCrossPingCallback)(PEER peer, const char *nick1, const char *nick2, int crossPing, void *param);
typedef void (*peerGlobalKeyChangedCallback)(PEER peer, const char *nick, const char *key, const char *value, void *param);
typedef void (*peerRoomKeyChangedCallback)(PEER peer, RoomType roomType, const char *nick, const char *key, const char *value, void *param);
typedef void (*peerQRServerKeyCallback)(PEER peer, int key, qr2_buffer_t buffer, void *param);
typedef void (*peerQRPlayerKeyCallback)(PEER peer, int key, int index, qr2_buffer_t buffer, void *param);
typedef void (*peerQRTeamKeyCallback)(PEER peer, int key, int index, qr2_buffer_t buffer, void *param);
typedef void (*peerQRKeyListCallback)(PEER peer, qr2_key_type type, qr2_keybuffer_t keyBuffer, void *param);
typedef int (*peerQRCountCallback)(PEER peer, qr2_key_type type, void *param);
typedef void (*peerQRAddErrorCallback)(PEER peer, int error, char *errorString, void *param);
typedef void (*peerQRNatNegotiateCallback)(PEER peer, int cookie, void *param);

typedef struct PEERCallbacks {
	peerDisconnectedCallback disconnected;
	peerRoomMessageCallback roomMessage;
	peerRoomUTMCallback roomUTM;
	peerRoomNameChangedCallback roomNameChanged;
	peerRoomModeChangedCallback roomModeChanged;
	peerPlayerMessageCallback playerMessage;
	peerPlayerUTMCallback playerUTM;
	peerReadyChangedCallback readyChanged;
	peerGameStartedCallback gameStarted;
	peerPlayerJoinedCallback playerJoined;
	peerPlayerLeftCallback playerLeft;
	peerKickedCallback kicked;
	peerNewPlayerListCallback newPlayerList;
	peerPlayerChangedNickCallback playerChangedNick;
	peerPlayerInfoCallback playerInfo;
	peerPlayerFlagsChangedCallback playerFlagsChanged;
	peerPingCallback ping;
	peerCrossPingCallback crossPing;
	peerGlobalKeyChangedCallback globalKeyChanged;
	peerRoomKeyChangedCallback roomKeyChanged;
	peerQRServerKeyCallback qrServerKey;
	peerQRPlayerKeyCallback qrPlayerKey;
	peerQRTeamKeyCallback qrTeamKey;
	peerQRKeyListCallback qrKeyList;
	peerQRCountCallback qrCount;
	peerQRAddErrorCallback qrAddError;
	peerQRNatNegotiateCallback qrNatNegotiateCallback;
	void *param;
} PEERCallbacks;

typedef void (*peerListingGamesCallback)(PEER peer, PEERBool success, const char *name, SBServer server, PEERBool staging, int msg, int progress, void *param);
typedef void (*peerEnumPlayersCallback)(PEER peer, PEERBool success, RoomType roomType, int index, const char *nick, int flags, void *param);

PEER peerInitialize(PEERCallbacks *callbacks);           // 0x005474C0
PEERBool peerSetTitle(PEER peer, const char *title, const char *qrSecretKey, const char *sbName, const char *sbSecretKey, int sbGameVersion,
	int sbMaxUpdates, PEERBool natNegotiate, PEERBool pingRooms[NumRooms], PEERBool crossPingRooms[NumRooms]);	// 0x00547560
void peerRetryWithNick(PEER peer, const char *nick);     // 0x00546EE0
void peerDisconnect(PEER peer);                          // 0x005477D0
void peerShutdown(PEER peer);                            // 0x00547730
void peerThink(PEER peer);                               // 0x005477A0
unsigned int peerGetPublicIP(PEER peer);                 // 0x00547100
void peerParseQuery(PEER peer, char *query, int len, struct sockaddr *sender);	// 0x00547110
void peerSendNatNegotiateCookie(PEER peer, unsigned int ip, unsigned short port, int cookie);	// 0x00547130
void peerLeaveRoom(PEER peer, RoomType roomType, const char *reason);	// 0x00547140
void peerMessageRoom(PEER peer, RoomType roomType, const char *message, MessageType messageType);	// 0x00547250
void peerStartListingGames(PEER peer, const unsigned char *fields, int numFields, const char *filter, peerListingGamesCallback callback, void *param);	// 0x005471A0
void peerStopListingGames(PEER peer);                    // 0x00547210
void peerUpdateGame(PEER peer, SBServer server, PEERBool fullUpdate);	// 0x00547230
void peerEnumPlayers(PEER peer, RoomType roomType, peerEnumPlayersCallback callback, void *param);	// 0x005472E0
PEERBool peerStartReportingWithSocket(PEER peer, unsigned int socket, unsigned short port);	// 0x00547340
void peerStopGame(PEER peer);                            // 0x00547380
void peerStateChanged(PEER peer);                        // 0x005473D0

unsigned int current_time();                             // 0x005571C0

#ifdef __cplusplus
}
#endif

#endif
