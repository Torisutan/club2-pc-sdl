// The names of the types are in the exe (netPeerManager::GetPacketName), and PacketType is in a message. The others are ours.
#ifndef NET_PACKET_H
#define NET_PACKET_H

#include "net/netio.h"
#include "data/unicode.h"
#include <string.h>

enum {
	PEER_ACK = 1,
	PEER_QUERY_HOSTS = 2,
	PEER_HOST_INFO = 3,
	PEER_REQUEST_JOIN = 4,
	PEER_NEW_JOIN = 5,
	PEER_WELCOME = 6,
	PEER_QUIT = 7,
	PEER_PHASE_STARTING = 15,
	PEER_PHASE_READY = 16,
	PEER_PHASE_GO = 17,
	PEER_PHASE_GO_ACK = 18,
	PEER_FIRST_GAME_PACKET = 32
};

enum { MaxNameLength = 32 };

// The numbers of the packets that are sent again until the other side has them have the highest bit set.
inline unsigned int MakeSequence(unsigned int number, unsigned int reliable) { return (reliable << 31) | (number & 0x7FFFFFFF); }
inline unsigned int GetSequenceNumber(unsigned int sequence) { return sequence & 0x7FFFFFFF; }
inline unsigned char IsReliable(unsigned int sequence) { return (sequence >> 31) & 1; }

inline void CopyName(wchar_t *dest, const wchar_t *name)
{
	WStringCopy(dest, name, MaxNameLength);
	dest[MaxNameLength - 1] = 0;
}

// What every packet starts with.
struct netPacket {
	enum { PACKET_PLAIN = 0, PACKET_ENCRYPTED = 0x80 };

	netPacket() { PacketType = PACKET_PLAIN; Command = 0; Ack = 0; Sequence = 0; Size = sizeof(*this); }
	netPacket(int command, int size) { PacketType = PACKET_PLAIN; Command = (unsigned char)command; Ack = 0; Sequence = 0; Size = (unsigned short)size; }

	// sequence with the bit for reliable packets already in it
	void SetSequence(unsigned int sequence) { Sequence = MakeSequence(sequence, IsReliable(sequence)); }
	void MakeDigest();
	bool CheckDigest();

	unsigned char PacketType;            // +0x00
	unsigned char Command;               // +0x01
	unsigned short Size;                 // +0x02
	unsigned int Ack;                    // +0x04, the next packet the sender expects
	unsigned int Sequence;               // +0x08
	unsigned int Digest[4];              // +0x0C, MD5
};

struct netAckPacket : public netPacket {
	netAckPacket() { Size = sizeof(*this); }
};

struct netQueryHostsPacket : public netPacket {
	netQueryHostsPacket() : netPacket(PEER_QUERY_HOSTS, sizeof(*this)) {}
};

struct netHostInfoPacket : public netPacket {
	netHostInfoPacket() { Size = sizeof(*this); }

	int Version;                         // +0x1C
};

struct netRequestJoinPacket : public netPacket {
	netRequestJoinPacket(int command = 0) : netPacket(command, sizeof(*this))
	{
		Version = 0;
		Unknown20 = 0;
		PublicIP = 0;
		LocalIP = 0;
		Port = 0;
		Size = sizeof(*this);
		memset(Password, 0, sizeof(Password));
		memset(Name, 0, sizeof(Name));
		Key = 0;
	}

	void SetPassword(const char *password);
	void SetName(const wchar_t *name);

	int Version;                         // +0x1C
	int Unknown20;                       // +0x20
	char Password[32];                   // +0x24
	wchar_t Name[MaxNameLength];         // +0x44
	unsigned int PublicIP;               // +0x84
	unsigned int LocalIP;                // +0x88
	unsigned short Port;                 // +0x8C
	unsigned long long Key;              // +0x90
};

struct netNewJoinPacket : public netPacket {
	netNewJoinPacket()
	{
		PeerIndex = 0;
		IP = 0;
		Port = 0;
		Size = sizeof(*this);
		memset(Name, 0, sizeof(Name));
		Unknown68 = 0;
	}

	unsigned char PeerIndex;             // +0x1C
	unsigned int IP;                     // +0x20
	unsigned short Port;                 // +0x24
	wchar_t Name[MaxNameLength];         // +0x26
	int Unknown68;                       // +0x68
	unsigned long long Key;              // +0x70
};

struct netWelcomePacket : public netPacket {
	netWelcomePacket();

	unsigned char PeerIndex;             // +0x1C
	unsigned char MaxPeers;              // +0x1D
	unsigned int IP;                     // +0x20
	unsigned short Port;                 // +0x24
	wchar_t Name[MaxNameLength];         // +0x26
	wchar_t HostName[MaxNameLength];     // +0x66
	int UnknownA8;                       // +0xA8
	unsigned long long Key;              // +0xB0
};

struct netQuitPacket : public netPacket {
	netQuitPacket() { PeerIndex = 0; Reason = 0; Command = PEER_QUIT; Size = sizeof(*this); }

	unsigned char PeerIndex;             // +0x1C
	unsigned char Reason;                // +0x1D
};

// PEER_PHASE_STARTING, READY, GO and GO_ACK
struct netPhasePacket : public netPacket {
	netPhasePacket(int command) : netPacket(command, sizeof(*this)) { Phase = 0; }

	unsigned char Phase;                 // +0x1C
};

#endif
