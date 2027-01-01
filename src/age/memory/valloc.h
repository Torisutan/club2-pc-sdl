// Names: memSafeHeap in OpenMM2, code/midtown2/memory/memsafeheap.h (GPL-3.0), and the Midtown Madness 2 linker map.
#ifndef MEMORY_VALLOC_H
#define MEMORY_VALLOC_H

class memMemoryAllocator;

// The memory of a heap. In safe mode each restart moves it to the next of four places, and the pages of the old place
// go back to Windows, so that a pointer into the old heap crashes. Init always turns safe mode off.
class memSafeHeap {
public:
	memSafeHeap();
	~memSafeHeap();

	void Init(memMemoryAllocator *allocator, unsigned int size, bool safe, bool useNodes, bool checkAlloc);
	void Restart();
	void Kill();

private:
	enum { PlaceCount = 4 };

	void Activate();
	void Deactivate();

	char *Heap;                                          // +0x00
	char *Block;                                         // +0x04
	int Index;                                           // +0x08
	unsigned int Size;                                   // +0x0C
	bool Safe;                                           // +0x10
	bool UseNodes;                                       // +0x11
	bool CheckAlloc;                                     // +0x12

	static memMemoryAllocator *Allocator;
};

#endif
