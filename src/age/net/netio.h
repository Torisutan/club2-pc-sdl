// Names: netIO::Send and Recv are in messages of the exe; the others are ours.
#ifndef NET_NETIO_H
#define NET_NETIO_H

#include "net/netaddress.h"

enum { MaxPacketSize = 512 };

// The socket of the game.
class netIO {
public:
	static void Init(unsigned short port, unsigned short broadcastPort);
	static bool Open(int);
	static void Close();
	static int Recv(netAddress *from, void *data, unsigned int size);
	static int Send(const netAddress *to, const void *data, unsigned int size);
	static unsigned int GetSocket();

	// Not inlined at 0x00419E70.
	static bool IsOpen() { return State == STATE_OPEN; }

	enum { STATE_CLOSED = 1, STATE_FAILED = 3, STATE_OPEN = 4 };

	static int State;                    // 0x008582DC
	static netAddress LocalAddress;      // 0x0067461C
	static netAddress BroadcastAddress;  // 0x0067462C
	static int Verbosity;                // 0x008582E0

private:
	static unsigned int Socket;          // 0x008582E4
	static unsigned short Port;          // 0x008582D8, the first one to try
	static unsigned short BroadcastPort; // 0x008582D4
};

#endif
