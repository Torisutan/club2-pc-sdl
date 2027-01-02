#include "atl/string.h"


// 0x00606370
void atString::Append(const char *string, int length)
{
	int needed = Length + length + 1;
	if (needed > Size) {
		needed = (needed + 15) & ~15;
		char *data = NEW char[needed];
		if (Data)
			memcpy(data, Data, Size);
		Size = (unsigned short)needed;
		delete[] Data;
		Data = data;
	}
	memcpy(Data + Length, string, length);
	Data[Length + length] = 0;
	Length += length;
}
