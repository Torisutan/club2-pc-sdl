// Names: netSendBuffer::Allocate is in a message of the exe; the others are ours.
#ifndef NET_PEER_H
#define NET_PEER_H

#include "atl/binheap.h"
#include "atl/bitset.h"
#include "net/packet.h"

// A packet that may have to be sent again, shared by all the peers it goes to.
class netSendBuffer {
public:
	netSendBuffer();

	static void Init(int maxBuffers);
	static void Kill();
	static netSendBuffer *Create(netPacket *packet);

	int AddRef();
	int Release();

	int RefCount;                        // +0x00
	netPacket Packet;                    // +0x04
	char Data[MaxPacketSize - sizeof(netPacket)];

private:
	static netSendBuffer *Allocate();
	static void Free(netSendBuffer *buffer);

	static int MaxBuffers;               // 0x008582E8
	static netSendBuffer *Buffers;       // 0x008582EC
	static atBitSet Used;                // 0x008582F0
};

struct netSendEntry {
	netSendEntry() { Buffer = 0; Sequence = 0; }
	netSendEntry(netSendBuffer *buffer, unsigned int sequence) { Buffer = buffer; Sequence = sequence; }

	bool operator==(const netSendEntry &entry) const { return Sequence == entry.Sequence; }

	netSendBuffer *Buffer;
	unsigned int Sequence;
};

typedef atBinHeap<unsigned int, netSendEntry> netSendQueue;

enum { SendQueueSize = 32 };

enum { TrafficRates = 4 };

// How much was sent and received, in all and at the last measurement. The rates are averages over four different times.
struct netTraffic {
	unsigned int BytesSent;              // +0x00
	unsigned int LastBytesSent;          // +0x04
	unsigned int PacketsSent;            // +0x08
	unsigned int LastPacketsSent;        // +0x0C
	unsigned int BytesReceived;          // +0x10
	unsigned int LastBytesReceived;      // +0x14
	unsigned int PacketsReceived;        // +0x18
	unsigned int LastPacketsReceived;    // +0x1C
	float SendRates[TrafficRates];       // +0x20, kilobits a second
	float ReceiveRates[TrafficRates];    // +0x30
};

// Another computer in the game.
class netPeer {
public:
	netPeer();

	void Reset();
	void ClearSendQueue();
	void SetName(const wchar_t *name);
	void UpdateTraffic(float seconds, const float *weights);

	void SetPublicAddress(const netAddress &address) { PublicAddress = address; }
	void SetPublicAddress(unsigned int ip, unsigned short port) { PublicAddress.Set(ip, port); }
	void SetLocalAddress(unsigned int ip, unsigned short port) { LocalAddress.Set(ip, port); }

	// Tells the other side with the next packet that we have all before Expected.
	void UpdateAck()
	{
		if (Expected - Acked > 1)
			Acked = Expected - 1;
	}

	unsigned int Expected;               // +0x00, number of the next reliable packet
	unsigned int Acked;                  // +0x04, the last one we have confirmed
	unsigned int AckReceived;            // +0x08, the last one of ours that it has confirmed
	unsigned int ReliableSent;           // +0x0C
	unsigned int ExpectedUnreliable;     // +0x10
	unsigned int UnreliableSent;         // +0x14
	netTraffic Traffic;                  // +0x18
	unsigned int ConnectedMask;          // +0x58
	unsigned int Unknown5C;              // +0x5C
	netSendQueue SendQueue;              // +0x60
	netAddress Address;                  // +0x70
	netAddress PublicAddress;            // +0x80
	netAddress LocalAddress;             // +0x90
	wchar_t Name[MaxNameLength];         // +0xA0
	unsigned __int64 PublicKey;          // +0xE0
	unsigned __int64 SharedKey;          // +0xE8, 0 until the keys are exchanged
};

#endif
