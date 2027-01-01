// The file name (lobbyderived.c), the class name, HandleListingGames, HandleQRPlayerKey and HandleQRCount are in the exe. The other names are
// ours.
#ifndef MCFE_LOBBYDERIVED_H
#define MCFE_LOBBYDERIVED_H

#include "mcgame/lobby.h"

// The lobby with what the front end does with its answers.
class mcLobbyDerived : public mcLobby {
public:
	virtual ~mcLobbyDerived() {}

	virtual void HandleListingGames(void *peer, int success, const char *name, SBServer server, int staging, int message, int progress);
	virtual void HandleCreateStagingRoom(void *peer, int success, int result, int room);
	virtual void HandleQRServerKey(void *peer, int key, qr2_buffer_t buffer);
	virtual void HandleQRPlayerKey(void *peer, int key, int index, qr2_buffer_t buffer);
	virtual void HandleQRTeamKey(void *peer, int key, int index, qr2_buffer_t buffer);
	virtual void HandleQRKeyList(void *peer, int type, qr2_keybuffer_t keys);
	virtual int HandleQRCount(void *peer, int type);
	virtual void HandleNatCompleted(int result, int socket, const sockaddr_in *from);

	static mcLobby *Create();                            // 0x00426840
	static void Destroy();                               // 0x00426880
};

#endif
