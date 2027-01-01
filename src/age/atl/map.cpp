// The names here are ours. The functions stand between data/wstring.cpp and data/string.cpp in the exe, and only the maps of
// atl/map.h use them, so the file is probably atl/map.cpp.
#include "atl/map.h"
#include "atl/string.h"


// The sizes a map grows through. 0 if there is none after size.
// 0x00606240
unsigned short atNextPrime(unsigned short size)
{
	if (size == 11) return 29;
	if (size == 29) return 59;
	if (size == 59) return 107;
	if (size == 107) return 191;
	if (size == 191) return 331;
	if (size == 331) return 563;
	if (size == 563) return 953;
	if (size == 953) return 1609;
	if (size == 1609) return 2729;
	if (size == 2729) return 4621;
	if (size == 4621) return 7841;
	if (size == 7841) return 13297;
	if (size == 13297) return 22571;
	if (size == 22571) return 38351;
	if (size == 38351) return 65167;
	return 0;
}

// The hash function of ELF files.
// 0x00606300
unsigned int atHash(const char *string)
{
	unsigned int hash = 0;
	while (*string) {
		hash = (hash << 4) + *string++;
		unsigned int high = hash & 0xF0000000;
		if (high)
			hash ^= high >> 24 ^ high;
	}
	return hash;
}

// 0x00606340
unsigned int atHash(const atString &string)
{
	return atHash((const char *)string);
}
