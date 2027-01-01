// The part of the NAT negotiation SDK of GameSpy that the game calls. Third-party code: the names are those of the public SDK, and what the
// functions do proves which is which.
#ifndef GAMESPY_NATNEG_H
#define GAMESPY_NATNEG_H

struct sockaddr_in;

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { ns_initsent, ns_initack, ns_connectping } NegotiateState;
typedef enum { nr_success, nr_deadbeatpartner, nr_inittimeout, nr_pingtimeout, nr_unknownerror } NegotiateResult;

typedef void (*NegotiateProgressFunc)(NegotiateState state, void *userdata);
typedef void (*NegotiateCompletedFunc)(NegotiateResult result, unsigned int gamesocket, struct sockaddr_in *remoteaddr, void *userdata);

int NNBeginNegotiationWithSocket(unsigned int gamesocket, int cookie, int clientindex, NegotiateProgressFunc progresscallback,
	NegotiateCompletedFunc completedcallback, void *userdata);	// 0x00555860
void NNThink();                                          // 0x00555DA0
void NNProcessData(char *data, int len, struct sockaddr_in *fromaddr);	// 0x00555B40
void NNCancel(int cookie);                               // 0x005558F0
void NNFreeNegotiateList();                              // 0x005554F0

#ifdef __cplusplus
}
#endif

#endif
