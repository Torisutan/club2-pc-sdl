// All names are ours.
#ifndef NET_NETADDRESS_H
#define NET_NETADDRESS_H

inline unsigned int SwapBytes(unsigned int value)
{
	return (value >> 24) | ((value & 0x00FF0000) >> 8) | ((value & 0x0000FF00) << 8) | (value << 24);
}

inline unsigned short SwapBytes(unsigned short value)
{
	return (value >> 8) | (value << 8);
}

// The address of a computer in the form that winsock wants (sockaddr_in): IP and port with the highest byte first.
class netAddress {
public:
	netAddress() { Reset(); }
	netAddress(unsigned int ip, unsigned short port) { Set(ip, port); Unused[0] = Unused[1] = 0; }

	void Reset() { Family = 2; Port = 0; IP = 0; Unused[0] = Unused[1] = 0; }
	void Set(unsigned int ip, unsigned short port)
	{
		IP = SwapBytes(ip);
		Family = 2;
		Port = SwapBytes(port);
	}

	void SetPort(unsigned short port) { Port = SwapBytes(port); }

	unsigned int GetIP() const { return SwapBytes(IP); }
	unsigned short GetPort() const { return SwapBytes(Port); }
	const char *GetString(char *buffer) const;

	bool operator==(const netAddress &address) const { return IP == address.IP && Port == address.Port; }

private:
	friend class netIO;

	unsigned short Family;               // +0x00, AF_INET
	unsigned short Port;                 // +0x02
	union {                              // +0x04
		unsigned int IP;
		unsigned char Bytes[4];
	};
	int Unused[2];                       // +0x08
};

#endif
