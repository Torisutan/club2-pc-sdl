#include "memory/valloc.h"
#include "memory/allocator.h"
#include <windows.h>


memMemoryAllocator *memSafeHeap::Allocator;

// 0x00577540
memSafeHeap::memSafeHeap()
{
	Heap = 0;
	Block = 0;
	Index = 0;
	Size = 0;
}

// 0x00577550
void memSafeHeap::Activate()
{
	Heap = Block + Index * Size;
	if (Safe)
		VirtualAlloc(Heap, Size, MEM_COMMIT, PAGE_READWRITE);
	Allocator->Init(Heap, Size, UseNodes, CheckAlloc);
}

// 0x005775A0
void memSafeHeap::Deactivate()
{
	if (Safe)
		VirtualFree(Heap, Size, MEM_DECOMMIT);
	Heap = 0;
	Allocator->Kill();
}

// 0x005775D0
void memSafeHeap::Init(memMemoryAllocator *allocator, unsigned int size, bool safe, bool useNodes, bool checkAlloc)
{
	Allocator = allocator;
	Size = size;
	Safe = safe;
	UseNodes = useNodes;
	CheckAlloc = checkAlloc;

	SYSTEM_INFO info;
	GetSystemInfo(&info);
	Size = (info.dwPageSize + Size - 1) & ~(info.dwPageSize - 1);
	Safe = false;
	Block = (char *)VirtualAlloc(0, Size, MEM_COMMIT, PAGE_READWRITE);
	Activate();
}

// 0x00577640
void memSafeHeap::Restart()
{
	Deactivate();
	if (Safe)
		Index = (Index + 1) & (PlaceCount - 1);
	Activate();
}

// 0x00577670
void memSafeHeap::Kill()
{
	if (Block) {
		Deactivate();
		VirtualFree(Block, 0, MEM_RELEASE);
		Block = 0;
	}
}

// 0x005776A0
memSafeHeap::~memSafeHeap()
{
	Kill();
	Allocator = 0;
}
