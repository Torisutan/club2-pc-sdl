// The file name is ours: these functions are between peermanager.c and the socket (0x005E6D20 to 0x005E6E8F). For the names
// see packet.h.
#include "net/packet.h"
#include "net/crypt.h"
#include "data/regress.h"


// The digest is that of the whole packet with a digest of 0.
// 0x005E6D20
void netPacket::MakeDigest()
{
	netMD5 md5;
	memset(Digest, 0, sizeof(Digest));
	datRegress::NotePacket(this, Size);
	md5.Init();
	md5.Update((unsigned char *)this, Size);
	md5.Final((unsigned char *)Digest);
}

// 0x005E6D70
bool netPacket::CheckDigest()
{
	netMD5 md5;
	unsigned int received[4];
	received[0] = Digest[0];
	received[1] = Digest[1];
	received[2] = Digest[2];
	received[3] = Digest[3];
	Digest[0] = 0;
	Digest[1] = 0;
	Digest[2] = 0;
	Digest[3] = 0;
	md5.Init();
	md5.Update((unsigned char *)this, Size);
	md5.Final((unsigned char *)Digest);
	for (int i = 0; i < 4; i++) {
		if (received[i] != Digest[i]) {
			memcpy(Digest, received, sizeof(Digest));
			return false;
		}
	}
	return true;
}

// 0x005E6E20
void netRequestJoinPacket::SetName(const wchar_t *name)
{
	if (name) {
		WStringCopy(Name, name, MaxNameLength);
		Name[MaxNameLength - 1] = 0;
	} else {
		memset(Name, 0, sizeof(Name));
	}
}

// 0x005E6E60
void netRequestJoinPacket::SetPassword(const char *password)
{
	if (password)
		strcpy(Password, password);
	else
		Password[0] = 0;
}
