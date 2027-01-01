// Names: datReplay in the Midtown Madness 2 linker map (replay.obj). The packing of a frame is new here, and so are its names.
#include "data/replay.h"
#include "data/memstream.h"
#include "data/resource.h"
#include <string.h>


static const int ReplayMagic = MAKE_MAGIC('R', 'P', 'Y', '0');

// The first bytes of each frame are only stored where they differ from the frame before. A mask in front has a bit for each byte that does not.
const int PackedBytes = 16;

bool datReplay::Playback;
static int Bytes[PackedBytes];
static bool InFrame;
datMemStream *datReplay::File;
static int Index;
static int Remaining;
int datReplay::FramesRecorded;
static int FramesPlayed;
static unsigned int SameMask;
static unsigned int SameBit;

// 0x006145A0
void datReplay::Reset()
{
	Index = 0;
	Remaining = 0;
	File = 0;
	Playback = false;
	InFrame = false;
}

// 0x006145C0
int datReplay::GetByte()
{
	if (Index < PackedBytes)
		return Bytes[Index++];
	int value = File->GetCh();
	Index++;
	return value;
}

// Our name.
// 0x006145F0
int datReplay::GetShort()
{
	int value = (unsigned short)GetByte() << 8;
	return value + GetByte();
}

// 0x00614610
int datReplay::GetInt()
{
	int value = GetByte() << 24;
	value += GetByte() << 16;
	value += GetByte() << 8;
	return value + GetByte();
}

// 0x00614640
void datReplay::RecordByte(unsigned char value)
{
	if (!File)
		return;
	if (Index < PackedBytes) {
		if (value == Bytes[Index])
			SameMask |= SameBit;
		else
			Bytes[Index] = value;
		SameBit <<= 1;
		if (++Index == PackedBytes) {
			File->PutCh(SameMask >> 8);
			File->PutCh(SameMask);
			for (int i = 0; i < PackedBytes; i++) {
				if (!(SameMask & 1))
					File->PutCh(Bytes[i]);
				SameMask >>= 1;
			}
		}
	} else {
		File->PutCh(value);
		Index++;
	}
}

// Our name.
// 0x00614710
void datReplay::RecordShort(short value)
{
	RecordByte(value >> 8);
	RecordByte(value);
}

// 0x00614730
void datReplay::RecordInt(int value)
{
	RecordByte(value >> 24);
	RecordByte(value >> 16);
	RecordByte(value >> 8);
	RecordByte(value);
}

// 0x00614770
void datReplay::Close()
{
	if (File) {
		File->Close();
		File = 0;
		Index = 0;
	}
	Playback = false;
}

// 0x006147A0
void datReplay::BeginFrame()
{
	InFrame = true;
	if (File && Playback) {
		SameMask = File->GetCh() << 8;
		SameMask += File->GetCh() & 0xFF;
		for (int i = 0; i < PackedBytes; i++) {
			if (!(SameMask & 1)) {
				Bytes[i] = File->GetCh();
				Remaining--;
			}
			SameMask >>= 1;
		}
	} else {
		SameMask = 0;
	}
	SameBit = 1;
}

// 0x00614840
bool datReplay::EndFrame()
{
	if (File) {
		if (Playback) {
			FramesPlayed++;
		} else {
			while (Index < PackedBytes)
				RecordByte(0);
			if (File->Size() < File->Capacity())
				FramesRecorded++;
		}
	}
	Index = 0;
	InFrame = false;
	if (File && Playback && FramesPlayed == FramesRecorded) {
		Close();
		return false;
	}
	return true;
}

// 0x006148F0
bool datReplay::BeginRecord(datMemStream *file)
{
	Close();
	FramesRecorded = 0;
	File = file;
	Playback = false;
	if (File) {
		Index = 0;
		File->Write(&ReplayMagic, sizeof(ReplayMagic));
		memset(Bytes, 0, sizeof(Bytes));
		return true;
	}
	return false;
}

// 0x00614940
bool datReplay::BeginPlayback(datMemStream *file)
{
	Close();
	File = file;
	Playback = true;
	Index = 0;
	FramesPlayed = 0;
	if (!File)
		return false;
	int magic;
	File->Read(&magic, sizeof(magic));
	if (magic != ReplayMagic) {
		File->Close();
		File = 0;
		return false;
	}
	Remaining = File->Size() - sizeof(magic);
	memset(Bytes, 0, sizeof(Bytes));
	return true;
}
