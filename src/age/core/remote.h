// Files on another computer. Names: coreRemoteInstall, InitWinSock, GetAddress and RequestConnection are in messages of the
// exe; the others are ours.
#ifndef CORE_REMOTE_H
#define CORE_REMOTE_H

// Winsock is started by the first call and closed by the last.
void InitWinSock();
void CloseWinSock();

// From here on the coreRaw functions and the output go to a server.
void coreRemoteInstall(const char *host, int port);

#endif
