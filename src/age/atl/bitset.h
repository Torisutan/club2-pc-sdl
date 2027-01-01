// The file name is in the exe; the class and its members have our names.
#ifndef ATL_BITSET_H
#define ATL_BITSET_H

#include "core/new.h"

// A set of small numbers, one bit for each.
class atBitSet {
public:
	atBitSet() { Words = 0; WordCount = 0; }

	void Init(int size);
	void Kill() { delete Words; Words = 0; }

	bool IsSet(int index) const { return (Words[index >> 5] & (1 << (index & 31))) != 0; }
	void Set(int index) { Words[index >> 5] |= 1 << (index & 31); }
	void Clear(int index) { Words[index >> 5] &= ~(1 << (index & 31)); }
	void ClearAll()
	{
		for (unsigned int i = 0; i < WordCount; i++)
			Words[i] = 0;
	}
	int GetSize() const { return Size; }

	atBitSet &operator=(const atBitSet &set)
	{
		if (this != &set) {
			Kill();
			Copy(set);
		}
		return *this;
	}

private:
	void Copy(const atBitSet &set);

	unsigned int *Words;                 // +0x00
	unsigned short WordCount;            // +0x04
	unsigned short Size;                 // +0x06
};

// 0x00529D60
inline void atBitSet::Init(int size)
{
	delete Words;
	Size = size;
	WordCount = (size + 31) >> 5;
#line 29 "../../../age/src\\atl/bitset.h"
	Words = NEW unsigned int[WordCount];
	ClearAll();
}

// 0x0052A1D0
inline void atBitSet::Copy(const atBitSet &set)
{
	WordCount = set.WordCount;
#line 36 "../../../age/src\\atl/bitset.h"
	Words = NEW unsigned int[WordCount];
	Size = set.Size;
	for (int i = 0; i < WordCount; i++)
		Words[i] = set.Words[i];
}

#endif
