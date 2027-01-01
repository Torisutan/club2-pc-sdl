// Names: memMemoryAllocator in OpenMM2, code/midtown2/memory/memmemoryallocator.h (GPL-3.0), and the Midtown Madness 2 linker map.
// memSmallocator is from a string in the exe. The other names are ours.
#ifndef MEMORY_ALLOCATOR_H
#define MEMORY_ALLOCATOR_H

class memMemoryAllocator;

struct memMemStats {
	int Blocks;
	int FreeBlocks;
	int UsedBlocks;
	int Overhead;                                        // bytes for headers and padding
	int FreeBytes;
	int UsedBytes;
};

// Blocks of one small size, cut out of larger blocks of the heap.
class memSmallocator {
public:
	memSmallocator(int size) : First(0), Size(size), ChunkSize(size * BlocksPerChunk) {}

	void Clear() { First = 0; }
	void *Allocate(memMemoryAllocator *heap);
	bool Free(void *block, memMemoryAllocator *heap);

private:
	enum { WordsPerChunk = 15, BlocksPerChunk = WordsPerChunk * 32 };

	struct Chunk {
		char *GetBlocks() { return (char *)(this + 1); }

		Chunk *Next;
		unsigned int Used[WordsPerChunk];                // a bit for each block
	};

	Chunk *First;                                        // +0x00
	unsigned short Size;                                 // +0x04
	unsigned short ChunkSize;                            // +0x06
};

class memMemoryAllocator {
public:
	memMemoryAllocator();
	virtual ~memMemoryAllocator();
	virtual void BlockError();

	void Init(void *heap, unsigned int size, bool useNodes, bool checkAlloc);
	void Kill();
	void *Allocate(unsigned int size, bool isArray, const char *file, int line);
	void Free(void *block, bool isArray);
	void *Reallocate(void *block, unsigned int size);
	void GetStats(memMemStats *stats, bool display);
	int GetUsed(int bucket);
	void SanityCheck();
	void WriteSummary(const char *name);
	void MarkAllocations();
	void ReportLeaks();
	void ReportLeaks(const void *start);
	void DisableSmallocator();

	unsigned int GetUsed() const { return HeapOffset; }
	unsigned int GetAvailable() const { return HeapSize - HeapOffset; }

	void *GetLowWater() const { return LowWater; }
	void SetLowWater(void *lowWater) { LowWater = lowWater; }
	char *GetTop() const { return Heap + HeapOffset; }

	static memMemoryAllocator *FindHeap(void *block);
	static memMemoryAllocator *GetCurrent() { return Current; }
	static void SetCurrent(memMemoryAllocator *heap) { Current = heap; }

	static void DisplayUsed(const char *title);
	static int GetCurrentUsed(int bucket);
	static void MarkCurrentAllocations();
	static void ReportCurrentLeaks();

private:
	enum { BucketCount = 32, MemoryBucketCount = 16, GuardSize = 20 };

	// In front of each block.
	struct node {
		enum { IsReported = 0x4000, IsOld = 0x8000, Flags = IsReported | IsOld };

		static unsigned int Align(unsigned int size) { return (size + 15) & ~15; }

		char *GetData() { return (char *)(this + 1); }
		node *GetNext() { return (node *)(GetData() + Align(Size)); }
		node *GetPrev() { return (node *)(Links & ~7); }
		void SetPrev(node *prev) { Links = (Links & 7) | (unsigned int)prev; }
		int IsFree() const { return !IsUsed; }
		void SetSource(const char *file, int line);

		union {
			unsigned int Links;                          // the block before this one, with the flags in the low bits
			struct {
				unsigned int IsUsed : 1;
				unsigned int IsArray : 1;
				unsigned int IsChecked : 1;
			};
		};
		unsigned int Size;                               // +0x04, as requested
		unsigned short MemoryBucket;                     // +0x08
		unsigned short Line;                             // +0x0A
		union {
			const char *File;                            // +0x0C
			int AllocId;
		};
	};

	// A free block has the links of its bucket in its first bytes.
	struct freenode : public node {
		freenode *PrevFree;                              // +0x10
		freenode *NextFree;                              // +0x14
	};

	static node *GetNode(void *block) { return (node *)block - 1; }
	static char *GetNextBlock(char *block) { return GetNode(block)->GetNext()->GetData(); }

	char *GetFirstBlock() { return Heap + sizeof(node); }
	char *GetEnd() { return Heap + HeapOffset; }
	void Link(freenode *n);
	void Unlink(freenode *n);
	memSmallocator *GetSmallocator(unsigned int size);

	static void DumpBlock(const void *block, int size);
	static int GetBucket(unsigned int size)
	{
		unsigned int bucket = 0;
		while (size >>= 1)
			bucket++;
		if (bucket < 3)
			bucket = 3;
		return bucket;
	}

	memMemoryAllocator *Next;                            // +0x04
	char *Heap;                                          // +0x08
	unsigned int HeapSize;                               // +0x0C
	unsigned int HeapOffset;                             // +0x10
	int Unknown14;                                       // +0x14
	int LockCount;                                       // +0x18
	void *LowWater;                                      // +0x1C, blocks below it are not used again
	bool UseNodes;                                       // +0x20, without them no block can be freed
	bool Initialized;                                    // +0x21
	bool CheckAlloc;                                     // +0x22, writes guard words around each block
	bool NoSmallocator;                                  // +0x23
	freenode *Buckets[BucketCount];                          // +0x24, free blocks by the logarithm of their size
	int NotReclaimable[MemoryBucketCount];               // +0xA4
	node *Last;                                          // +0xE4
	memSmallocator Small8;                               // +0xE8
	memSmallocator Small12;                              // +0xF0
	memSmallocator Small16;                              // +0xF8
	memSmallocator Small32;                              // +0x100
	memSmallocator Small48;                              // +0x108
	memSmallocator Small64;                              // +0x110

	static memMemoryAllocator *First;
	static memMemoryAllocator *Current;
};

// The kind of memory that new blocks are counted as, one of memMemoryAllocator's MemoryBucketCount.
extern int CurrentHeap;

// Sets CurrentHeap until the end of the scope. Our name. Not inlined at 0x0059D7B0 and 0x0059D7D0.
class memUseHeap {
public:
	memUseHeap(int heap) { Previous = CurrentHeap; CurrentHeap = heap; }
	~memUseHeap() { CurrentHeap = Previous; }

private:
	int Previous;
};

// Checks the current heap.
void HeapSanityCheck();

#endif
