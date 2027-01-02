// Names: memSafeHeap in OpenMM2, code/midtown2/memory/memsafeheap.h (GPL-3.0), and the Midtown Madness 2 linker map.
#ifndef MEMORY_VALLOC_H
#define MEMORY_VALLOC_H

class memMemoryAllocator;

// The memory of a heap, at first all 0.
class memSafeHeap {
public:
	memSafeHeap();
	~memSafeHeap();

	void Init(memMemoryAllocator *allocator, unsigned int size, bool useNodes, bool checkAlloc);
	void Restart();
	void Kill();

private:
	enum { BlockAlignment = 0x10000 };                   // that of Windows

	void Activate();
	void Deactivate();

	char *Heap;                                          // +0x00
	char *Block;                                         // +0x04
	unsigned int Size;                                   // +0x0C
	bool UseNodes;                                       // +0x11
	bool CheckAlloc;                                     // +0x12

	static memMemoryAllocator *Allocator;
};

#endif
