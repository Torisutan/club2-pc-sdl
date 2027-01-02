// The names of the packets and of their members are ours. The numbers of the packets and the layouts are what the server sees.
#include "core/remote.h"
#include "core/file.h"
#include "core/output.h"
#include "core/socket.h"
#include <string.h>
#ifndef _WIN32
#include <errno.h>
#include <fcntl.h>
#endif


enum {
	PACKET_HELLO, PACKET_HELLO_REPLY,
	PACKET_OPEN, PACKET_OPEN_REPLY,
	PACKET_SEEK,
	PACKET_WRITE = 6, PACKET_WRITE_REPLY,
	PACKET_READ, PACKET_READ_REPLY,
	PACKET_CLOSE, PACKET_RESULT,
	PACKET_PRINT, PACKET_PRINT_REPLY
};

enum { HeaderSize = 16, MaxData = 4096 };

struct Packet {
	Packet(int type, int result = 0, int length = HeaderSize) { Unknown00 = 0; Type = type; Result = result; Length = length; }

	int Unknown00;
	int Type;
	int Result;
	int Length;                          // of the whole packet
};

struct OpenPacket : public Packet {
	OpenPacket(const char *name, bool readOnly, bool create);

	int ReadOnly;
	int Create;
	char Name[256];
};

struct SeekPacket : public Packet {
	SeekPacket(int handle, int offset, int whence) : Packet(PACKET_SEEK, 0, sizeof(SeekPacket)) { Handle = handle; Offset = offset; Whence = whence; }

	int Handle;
	int Offset;
	int Whence;
};

struct WritePacket : public Packet {
	WritePacket(int handle, const void *data, int size) : Packet(PACKET_WRITE, 0, sizeof(WritePacket) - MaxData + size)
	{
		Handle = handle;
		Size = size;
		memcpy(Data, data, size);
	}

	int Handle;
	int Size;
	char Data[MaxData];
};

struct ReadPacket : public Packet {
	ReadPacket(int handle, int size) : Packet(PACKET_READ, 0, sizeof(ReadPacket)) { Handle = handle; Size = size; }

	int Handle;
	int Size;
};

struct ReadReplyPacket : public Packet {
	ReadReplyPacket() : Packet(PACKET_READ_REPLY, -1) { }

	char Data[MaxData];
};

struct ClosePacket : public Packet {
	ClosePacket(int handle) : Packet(PACKET_CLOSE, 0, sizeof(ClosePacket)) { Handle = handle; }

	int Handle;
};

struct PrintPacket : public Packet {
	PrintPacket(const char *text);

	char Text[512];
};

#ifdef _WIN32
static int WinSockCount;
#endif
static unsigned int RemoteSocket;

// 0x006189E0
void InitWinSock()
{
#ifdef _WIN32
	if (++WinSockCount > 1)
		return;
	WSADATA data;
	if (WSAStartup(MAKEWORD(2, 0), &data))
		Quitf("InitWinSock - Couldn't find a usable WinSock DLL");
	if (LOBYTE(data.wVersion) != 2 || HIBYTE(data.wVersion) != 0) {
		WSACleanup();
		Quitf("InitWinSock - Couldn't find a usable WinSock DLL (version=%x)", data.wVersion);
	}
#endif
}

// 0x00618A50
void CloseWinSock()
{
#ifdef _WIN32
	if (--WinSockCount == 0)
		WSACleanup();
#endif
}

void CloseSocket(unsigned int socket)
{
#ifdef _WIN32
	closesocket(socket);
#else
	close(socket);
#endif
}

bool SetNonBlocking(unsigned int socket)
{
#ifdef _WIN32
	unsigned long nonBlocking = 1;
	return ioctlsocket(socket, FIONBIO, &nonBlocking) == 0;
#else
	return fcntl(socket, F_SETFL, O_NONBLOCK) == 0;
#endif
}

int GetSocketError()
{
#ifdef _WIN32
	return WSAGetLastError();
#else
	return errno;
#endif
}

bool IsNothingReceived()
{
#ifdef _WIN32
	return WSAGetLastError() == WSAEWOULDBLOCK;
#else
	return errno == EAGAIN || errno == EWOULDBLOCK;
#endif
}

// 0x00618A60
OpenPacket::OpenPacket(const char *name, bool readOnly, bool create)
	: Packet(PACKET_OPEN, 0, sizeof(OpenPacket) - sizeof(Name) + strlen(name) + 1)
{
	ReadOnly = readOnly;
	Create = create;
	strcpy(Name, name);
}

// 0x00618AC0
PrintPacket::PrintPacket(const char *text)
	: Packet(PACKET_PRINT, 0, sizeof(PrintPacket) - sizeof(Text) + strlen(text) + 1)
{
	strcpy(Text, text);
}

// The address of this computer if host is 0.
// 0x00618B10
static bool GetAddress(const char *host, int port, sockaddr_in *address)
{
	char name[64];
	memset(address, 0, sizeof(*address));
	if (!host) {
		gethostname(name, sizeof(name) - 1);
		host = name;
	}
	address->sin_addr.s_addr = inet_addr(host);
	if (address->sin_addr.s_addr != INADDR_NONE) {
		address->sin_family = AF_INET;
	} else {
		hostent *entry = gethostbyname(host);
		if (entry) {
			address->sin_family = (u_short)entry->h_addrtype;
			memcpy(&address->sin_addr, entry->h_addr_list[0], entry->h_length);
		} else {
			Quitf("GetAddress - gethostbyname failed.");
		}
	}
	address->sin_port = htons((u_short)port);
	return true;
}

// 0x00618BB0
static unsigned int RequestConnection(const char *host, int port)
{
	sockaddr_in address;
	if (!GetAddress(host, port, &address))
		Quitf("RequestConnection(%s) failed.", host);
	unsigned int s = socket(AF_INET, SOCK_STREAM, 0);
	if (s == NoSocket)
		Quitf("socket failed.");
	if (connect(s, (sockaddr *)&address, sizeof(address)) < 0) {
		CloseSocket(s);
		Quitf("connect failed.");
	}
	return s;
}

// 0x00618C30
void ConnectRemote(const char *host, int port)
{
	InitWinSock();
	RemoteSocket = RequestConnection(host, port);
}

// 0x00618C50
static bool ReceiveData(char *data, int size)
{
	while (size) {
		int received = recv(RemoteSocket, data, size, 0);
		if (received < 0)
			return false;
		data += received;
		size -= received;
	}
	return true;
}

// 0x00618C90
static bool SendData(const char *data, int size)
{
	while (size) {
		int sent = send(RemoteSocket, data, size, 0);
		if (sent < 0)
			return false;
		data += sent;
		size -= sent;
	}
	return true;
}

// 0x00618CD0
static bool SendPacket(const Packet *packet)
{
	return SendData((const char *)packet, packet->Length);
}

// Sends a packet and waits for the answer. The size of the reply is given, but nothing checks it.
// 0x00618CE0
static void Exchange(const Packet *request, Packet *reply, int replySize)
{
	SendPacket(request);
	ReceiveData((char *)reply, HeaderSize);
	if (reply->Length > HeaderSize)
		ReceiveData((char *)(reply + 1), reply->Length - HeaderSize);
}

// 0x00618D10
void RemoteHello()
{
	Packet request(PACKET_HELLO);
	Packet reply(PACKET_HELLO_REPLY);
	Exchange(&request, &reply, sizeof(reply));
}

// 0x00618D60
static int RemoteOpenFile(const char *name, bool readOnly)
{
	OpenPacket request(name, readOnly, false);
	Packet reply(PACKET_OPEN_REPLY, -1);
	Exchange(&request, &reply, sizeof(reply));
	return reply.Result;
}

// 0x00618DC0
static int RemoteCreateFile(const char *name)
{
	OpenPacket request(name, false, true);
	Packet reply(PACKET_OPEN_REPLY, -1);
	Exchange(&request, &reply, sizeof(reply));
	return reply.Result;
}

// 0x00618E20
static int RemoteSeekFile(int handle, int offset, int whence)
{
	SeekPacket request(handle, offset, whence);
	Packet reply(PACKET_RESULT, -1);
	Exchange(&request, &reply, sizeof(reply));
	return reply.Result;
}

// 0x00618E90
static int RemoteWriteFile(int handle, const void *data, int size)
{
	int total = 0;
	while (size) {
		int count = size;
		if (count > MaxData)
			count = MaxData;
		WritePacket request(handle, data, count);
		Packet reply(PACKET_WRITE_REPLY, -1);
		Exchange(&request, &reply, sizeof(reply));
		if (reply.Result < 0)
			return reply.Result;
		if (reply.Result == 0)
			break;
		total += reply.Result;
		size -= reply.Result;
		data = (const char *)data + reply.Result;
	}
	return total;
}

// 0x00618F70
static int RemoteReadFile(int handle, void *data, int size)
{
	int total = 0;
	while (size) {
		int count = size;
		if (count > MaxData)
			count = MaxData;
		ReadPacket request(handle, count);
		ReadReplyPacket reply;
		Exchange(&request, &reply, sizeof(reply));
		if (reply.Result < 0)
			return reply.Result;
		if (reply.Result == 0)
			break;
		memcpy(data, reply.Data, reply.Result);
		total += reply.Result;
		size -= reply.Result;
		data = (char *)data + reply.Result;
	}
	return total;
}

// 0x00619050
static int RemoteCloseFile(int handle)
{
	ClosePacket request(handle);
	Packet reply(PACKET_RESULT, -1);
	Exchange(&request, &reply, sizeof(reply));
	return reply.Result;
}

// 0x006190B0
static void RemotePrintString(const char *string)
{
	PrintPacket request(string);
	Packet reply(PACKET_PRINT_REPLY);
	Exchange(&request, &reply, sizeof(reply));
}

// 0x00619100
void coreRemoteInstall(const char *host, int port)
{
	RawOpenFile = RemoteOpenFile;
	RawCreateFile = RemoteCreateFile;
	RawSeekFile = RemoteSeekFile;
	RawWriteFile = RemoteWriteFile;
	RawReadFile = RemoteReadFile;
	RawCloseFile = RemoteCloseFile;
	ConnectRemote(host, port);
	PrintString = RemotePrintString;
	RemoteHello();
	RemotePrintString("coreRemoteInstall: Hello, world!\n");
}
