// The file name is in the exe (the allocation of the buffers, in line 42). For the names see peer.h.
#include "net/peer.h"
#include "core/output.h"
#include "data/unicode.h"


int netSendBuffer::MaxBuffers;           // 0x008582E8
netSendBuffer *netSendBuffer::Buffers;   // 0x008582EC
atBitSet netSendBuffer::Used;            // 0x008582F0

// 0x005E7340
netSendBuffer::netSendBuffer()
{
}

// 0x005E7360
void netSendBuffer::Kill()
{
	Used.Kill();
	delete[] Buffers;
	Buffers = 0;
	MaxBuffers = 0;
}

// 0x005E73A0
int netSendBuffer::AddRef()
{
	return ++RefCount;
}

// 0x005E73B0
netSendBuffer *netSendBuffer::Allocate()
{
	for (int i = 0; i < MaxBuffers; i++) {
		if (!Used.IsSet(i)) {
			Used.Set(i);
			return &Buffers[i];
		}
	}
	Errorf("netSendBuffer::Allocate() - Out of buffers.  Increase maxBuffers (currently maxBuffers=%d).", MaxBuffers);
	return 0;
}

// 0x005E7420
void netSendBuffer::Free(netSendBuffer *buffer)
{
	Used.Clear(buffer - Buffers);
}


// 0x005E7460
void netPeer::UpdateTraffic(float seconds, const float *weights)
{
	float sent = (Traffic.BytesSent - Traffic.LastBytesSent) * (1.0f / seconds) * 0.008f;
	float received = (Traffic.BytesReceived - Traffic.LastBytesReceived) * (1.0f / seconds) * 0.008f;
	for (int i = 0; i < TrafficRates; i++) {
		Traffic.SendRates[i] = sent * (1.0f - weights[i]) + Traffic.SendRates[i] * weights[i];
		Traffic.ReceiveRates[i] = received * (1.0f - weights[i]) + Traffic.ReceiveRates[i] * weights[i];
	}
	Traffic.LastBytesSent = Traffic.BytesSent;
	Traffic.LastPacketsSent = Traffic.PacketsSent;
	Traffic.LastBytesReceived = Traffic.BytesReceived;
	Traffic.LastPacketsReceived = Traffic.PacketsReceived;
}

// 0x005E7590
void netPeer::SetName(const wchar_t *name)
{
	WStringCopy(Name, name, MaxNameLength);
	Name[MaxNameLength - 1] = 0;
}

// 0x005E75C0
void netSendBuffer::Init(int maxBuffers)
{
	MaxBuffers = maxBuffers;
	Buffers = NEW netSendBuffer[MaxBuffers];
	Used.Init(MaxBuffers);
}

// A copy of the packet with one reference, 0 if all buffers are taken.
// 0x005E7640
netSendBuffer *netSendBuffer::Create(netPacket *packet)
{
	netSendBuffer *buffer = Allocate();
	if (!buffer)
		return 0;
	if (packet->Size > MaxPacketSize)
		packet->Size = MaxPacketSize;
	memcpy(&buffer->Packet, packet, packet->Size);
	buffer->RefCount = 1;
	return buffer;
}

// 0x005E7680
int netSendBuffer::Release()
{
	if (--RefCount == 0) {
		Free(this);
		return 0;
	}
	return RefCount;
}

// 0x005E7710
void netPeer::ClearSendQueue()
{
	unsigned int time;
	netSendEntry entry;
	while (SendQueue.RemoveFirst(time, entry))
		entry.Buffer->Release();
}

// 0x005E77A0
void netPeer::Reset()
{
	ReliableSent = 0;
	Acked = 0;
	AckReceived = 0;
	Expected = 1;
	UnreliableSent = 0;
	ExpectedUnreliable = 1;
	Traffic.BytesSent = Traffic.LastBytesSent = 0;
	Traffic.PacketsSent = Traffic.LastPacketsSent = 0;
	Traffic.BytesReceived = Traffic.LastBytesReceived = 0;
	Traffic.PacketsReceived = Traffic.LastPacketsReceived = 0;
	for (int i = 0; i < TrafficRates; i++) {
		Traffic.SendRates[i] = 0.0f;
		Traffic.ReceiveRates[i] = 0.0f;
	}
	ConnectedMask = 0;
	Unknown5C = 0;
	Address.Reset();
	PublicAddress.Reset();
	LocalAddress.Reset();
	memset(Name, 0, sizeof(Name));
	ClearSendQueue();
	PublicKey = 0;
	SharedKey = 0;
}

// 0x005E7880
netPeer::netPeer() : SendQueue(SendQueueSize)
{
	Reset();
}
