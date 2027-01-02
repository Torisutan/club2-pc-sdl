// The part of the server browsing SDK of GameSpy that the game calls. Third-party code: the names are those of the public SDK, and what the
// functions do proves which is which.
#ifndef GAMESPY_SB_SERVERBROWSING_H
#define GAMESPY_SB_SERVERBROWSING_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _SBServer *SBServer;

const char *SBServerGetStringValue(SBServer server, const char *keyname, const char *def);	// 0x00552CD0
int SBServerGetIntValue(SBServer server, const char *key, int idefault);	// 0x00553210
unsigned short SBServerGetPublicQueryPort(SBServer server);	// 0x00552D10
int SBServerHasPrivateAddress(SBServer server);          // 0x00552D40
int SBServerDirectConnect(SBServer server);              // 0x00552D50
unsigned int SBServerGetPrivateInetAddress(SBServer server);	// 0x00552D60, with the highest byte first, like the public one
unsigned short SBServerGetPrivateQueryPort(SBServer server);	// 0x00552D70
int SBServerGetPing(SBServer server);                    // 0x005530B0
unsigned int SBServerGetPublicInetAddress(SBServer server);	// 0x00557690

#ifdef __cplusplus
}
#endif

#endif
