// Names: Midtown Madness 2 linker map (memstream.obj).
#include "data/memstream.h"
#include <string.h>


// 0x006179B0
int datMemStream::Read(void *data, int size)
{
	if (Current - File->Data + size > File->Size)
		return 0;
	memcpy(data, Current, size);
	Current += size;
	return size;
}

// 0x00617A00
int datMemStream::Write(const void *data, int size)
{
	if (File->Size + size > File->Capacity)
		return 0;
	memcpy(Current, data, size);
	File->Size += size;
	Current += size;
	return size;
}

// 0x00617A50
int datMemStream::GetCh()
{
	unsigned char ch;
	return Read(&ch, 1) == 1 ? ch : -1;
}

// 0x00617A70
int datMemStream::PutCh(unsigned char ch)
{
	return Write(&ch, 1) == 1 ? ch : -1;
}

// 0x00617A90
int datMemStream::Close()
{
	Current = File->Data;
	return 1;
}

// 0x00617AA0
int datMemStream::Size()
{
	return File->Size;
}

// 0x00617AB0
int datMemStream::Capacity()
{
	return File->Capacity;
}
