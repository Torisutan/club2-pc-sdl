#include "memory/valloc.h"
#include "memory/allocator.h"
#include "core/output.h"
#include <SDL3/SDL_stdinc.h>
#include <string.h>


memMemoryAllocator *memSafeHeap::Allocator;

// 0x00577540
memSafeHeap::memSafeHeap()
{
	Heap = 0;
	Block = 0;
	Size = 0;
}

// 0x00577550
void memSafeHeap::Activate()
{
	Heap = Block;
	Allocator->Init(Heap, Size, UseNodes, CheckAlloc);
}

// 0x005775A0
void memSafeHeap::Deactivate()
{
	Heap = 0;
	Allocator->Kill();
}

// 0x005775D0
void memSafeHeap::Init(memMemoryAllocator *allocator, unsigned int size, bool useNodes, bool checkAlloc)
{
	Allocator = allocator;
	Size = size;
	UseNodes = useNodes;
	CheckAlloc = checkAlloc;

	Block = (char *)SDL_aligned_alloc(BlockAlignment, Size);
	if (!Block)
		Quitf("No memory for a heap of %u bytes", Size);
	memset(Block, 0, Size);
	Activate();
}

// 0x00577640
void memSafeHeap::Restart()
{
	Deactivate();
	Activate();
}

// 0x00577670
void memSafeHeap::Kill()
{
	if (Block) {
		Deactivate();
		SDL_aligned_free(Block);
		Block = 0;
	}
}

// 0x005776A0
memSafeHeap::~memSafeHeap()
{
	Kill();
	Allocator = 0;
}
