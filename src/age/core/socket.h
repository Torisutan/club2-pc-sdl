// The sockets of the system. Everything here is ours; the functions are in core/remote.cpp, next to InitWinSock.
#ifndef CORE_SOCKET_H
#define CORE_SOCKET_H

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#undef GetClassName	// it would rename the virtual functions of the classes that follow
typedef int socklen_t;
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

const unsigned int NoSocket = ~0u;       // what socket returns if it fails

void CloseSocket(unsigned int socket);
bool SetNonBlocking(unsigned int socket);
int GetSocketError();
bool IsNothingReceived();                // after recvfrom has failed: only because there is nothing

#endif
