// Stands in for the GameSpy library when the exe is linked from our sources: its servers are gone, and its code is not done.
// Every call fails the way it does without a connection to the internet. Games in the local network do not use it.
#include "core/time.h"
#include "gamespy/natneg.h"
#include "gamespy/peer.h"

extern "C" {

PEER peerInitialize(PEERCallbacks *callbacks) { return 0; }
PEERBool peerSetTitle(PEER peer, const char *title, const char *qrSecretKey, const char *sbName, const char *sbSecretKey, int sbGameVersion,
	int sbMaxUpdates, PEERBool natNegotiate, PEERBool pingRooms[NumRooms], PEERBool crossPingRooms[NumRooms]) { return PEERFalse; }
void peerRetryWithNick(PEER peer, const char *nick) {}
void peerDisconnect(PEER peer) {}
void peerShutdown(PEER peer) {}
void peerThink(PEER peer) {}
unsigned int peerGetPublicIP(PEER peer) { return 0; }
void peerParseQuery(PEER peer, char *query, int len, struct sockaddr *sender) {}
void peerSendNatNegotiateCookie(PEER peer, unsigned int ip, unsigned short port, int cookie) {}
void peerLeaveRoom(PEER peer, RoomType roomType, const char *reason) {}
void peerMessageRoom(PEER peer, RoomType roomType, const char *message, MessageType messageType) {}
void peerStartListingGames(PEER peer, const unsigned char *fields, int numFields, const char *filter, peerListingGamesCallback callback, void *param) {}
void peerStopListingGames(PEER peer) {}
void peerUpdateGame(PEER peer, SBServer server, PEERBool fullUpdate) {}
void peerEnumPlayers(PEER peer, RoomType roomType, peerEnumPlayersCallback callback, void *param) {}
PEERBool peerStartReportingWithSocket(PEER peer, unsigned int socket, unsigned short port) { return PEERFalse; }
void peerStopGame(PEER peer) {}
void peerStateChanged(PEER peer) {}
unsigned int current_time() { return coreGetTime(); }

int NNBeginNegotiationWithSocket(unsigned int gamesocket, int cookie, int clientindex, NegotiateProgressFunc progresscallback,
	NegotiateCompletedFunc completedcallback, void *userdata) { return 1; }	// not 0: an error
void NNThink() {}
void NNProcessData(char *data, int len, struct sockaddr_in *fromaddr) {}
void NNCancel(int cookie) {}
void NNFreeNegotiateList() {}

const char *SBServerGetStringValue(SBServer server, const char *keyname, const char *def) { return def; }
int SBServerGetIntValue(SBServer server, const char *key, int idefault) { return idefault; }
unsigned short SBServerGetPublicQueryPort(SBServer server) { return 0; }
int SBServerHasPrivateAddress(SBServer server) { return 0; }
int SBServerDirectConnect(SBServer server) { return 0; }
unsigned int SBServerGetPrivateInetAddress(SBServer server) { return 0; }
unsigned short SBServerGetPrivateQueryPort(SBServer server) { return 0; }
int SBServerGetPing(SBServer server) { return 0; }
unsigned int SBServerGetPublicInetAddress(SBServer server) { return 0; }

const char *qr2_registered_key_list[254];
void qr2_keybuffer_add(qr2_keybuffer_t keybuffer, int keyid) {}
void qr2_buffer_add(qr2_buffer_t outbuf, const char *value) {}
void qr2_buffer_add_int(qr2_buffer_t outbuf, int value) {}
void qr2_register_key(int keyid, const char *key)
{
	if (keyid >= NUM_RESERVED_KEYS && keyid < 254)
		qr2_registered_key_list[keyid] = key;
}

}
