#include "allocator.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/memory.h"
#include "data/stack.h"
#include "data/stream.h"
#include <stdio.h>
#include <string.h>


static const unsigned int LowerGuard = 0x55555555;
static const unsigned int UpperGuard = 0xAAAAAAAA;

memMemoryAllocator *memMemoryAllocator::First;
memMemoryAllocator *memMemoryAllocator::Current;

// The original has these breakpoints.
#define DEBUG_BREAK() __asm int 3

extern int CurrentHeap;

const char *SourceFile;
static int AllocCount;
static int BreakAllocId;
int SourceLine;
static bool UseAllocIds;
static int AllocCountWraps;
static void *WatchList[32];
static bool ShowLeaks = true;

// 0x00575B10
void memMemoryAllocator::node::SetSource(const char *file, int line)
{
	Line = line;
	if (UseAllocIds)
		AllocId = AllocCount;
	else
		File = file;
}

// 0x00575B40
void memMemoryAllocator::DisableSmallocator()
{
	Warningf("Disabling smallocator");
	NoSmallocator = true;
}

// 0x00575B60
memMemoryAllocator *memMemoryAllocator::FindHeap(void *block)
{
	for (memMemoryAllocator *heap = First; heap; heap = heap->Next)
		if (block >= heap->Heap && block < heap->Heap + heap->HeapSize)
			return heap;
	Abortf("memMemoryAllocator::FindHeap failed on ptr %x", block);
	return 0;
}

// 0x00575BA0
memMemoryAllocator::~memMemoryAllocator()
{
	memMemoryAllocator **link = &First;
	while (*link != this)
		link = &(*link)->Next;
	*link = Next;
	Heap = 0;
}

// 0x00575BD0
void memMemoryAllocator::Init(void *heap, unsigned int size, bool useNodes, bool checkAlloc)
{
	Heap = (char *)heap;
	Unknown14 = 0;
	Small8.Clear();
	Small12.Clear();
	Small16.Clear();
	Small32.Clear();
	Small48.Clear();
	Small64.Clear();
	if (datArgParser::Get("allocid")) {
		UseAllocIds = true;
		datArgParser::Get("allocid", 0, BreakAllocId);
	}
	HeapSize = size;
	HeapOffset = 0;
	Initialized = true;
	UseNodes = useNodes;
	CheckAlloc = checkAlloc;
	NoSmallocator = false;
	Last = 0;
	if (useNodes)
		memset(Buckets, 0, sizeof(Buckets));
	memset(NotReclaimable, 0, sizeof(NotReclaimable));
}

// 0x00575C80
void memMemoryAllocator::Kill()
{
	Heap = 0;
	Initialized = false;
}

// Writes the memory around a block to the log if something is wrong with it.
// 0x00575CC0
static int HeapAssert(int condition, const unsigned char *block, const char *what, unsigned int caller)
{
	if (!condition) {
		char name[128];
		datStack::LookupAddress(name, caller);
		Errorf("Heap node @ 0x%08x: %s (allocated by %s).", block, what, name);

		const unsigned char *data = block - 64;
		int left = 144;
		do {
			char text[128];
			int isBlock = left == 80;
			text[0] = 0;
			for (int i = 0; i < 16; i++)
				sprintf(text + i * 3, "%02x ", data[i]);
			for (int j = 0; j < 16; j++)
				text[48 + j] = data[j] < ' ' || data[j] >= 127 ? '.' : data[j];
			text[64] = 0;
			Displayf(isBlock ? "[%08x]: %s" : " %08x : %s", data, text);
			left -= 16;
			data += 16;
		} while (left);
		return 1;
	}
	return 0;
}

// 0x00575E50
void memMemoryAllocator::Unlink(freenode *n)
{
	int bucket = GetBucket(n->Size);
	if (n->PrevFree)
		n->PrevFree->NextFree = n->NextFree;
	else
		Buckets[bucket] = n->NextFree;
	if (n->NextFree)
		n->NextFree->PrevFree = n->PrevFree;
	n->NextFree = 0;
	n->PrevFree = 0;
}

// 0x00575EB0
void memMemoryAllocator::Link(freenode *n)
{
	int bucket = GetBucket(node::Align(n->Size));
	n->PrevFree = 0;
	n->NextFree = Buckets[bucket];
	if (Buckets[bucket])
		Buckets[bucket]->PrevFree = n;
	Buckets[bucket] = n;
}

// 0x00575F00
void memMemoryAllocator::BlockError()
{
	int lockCount = LockCount;
	LockCount = 0;
	Warningf("Memory allocated or freed while locked!");
	datStack::Traceback(16, 0);
	LockCount = lockCount;
}


// 0x00575F30
void memMemoryAllocator::GetStats(memMemStats *stats, bool display)
{
	static const unsigned char padding[16] = { 0, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };
	int used[MemoryBucketCount];
	int total[MemoryBucketCount];

	memset(stats, 0, sizeof(*stats));
	memset(used, 0, sizeof(used));
	memset(total, 0, sizeof(total));

	for (char *block = GetFirstBlock(); block < GetEnd(); block = GetNextBlock(block)) {
		node *n = GetNode(block);
		stats->Blocks++;
		stats->Overhead += padding[n->Size & 15] + sizeof(node);
		if (n->IsFree()) {
			stats->FreeBlocks++;
			stats->FreeBytes += n->Size;
		} else {
			stats->UsedBlocks++;
			stats->UsedBytes += n->Size;
			used[n->MemoryBucket & 15] += n->Size;
			total[n->MemoryBucket & 15] += n->Size + padding[n->Size & 15] + sizeof(node);
		}
	}

	if (display) {
		Displayf("[R]=Reclaimable memory; [O]=Overhead for recl.memory; [NR]=Non-reclaimable");
		int reclaimable = 0;
		int overhead = 0;
		int notReclaimable = 0;
		int all = 0;
		for (int i = 0; i < 12; i++) {
			if (used[i] || NotReclaimable[i]) {
				reclaimable += used[i];
				overhead += total[i] - used[i];
				notReclaimable += NotReclaimable[i];
				all += total[i] + NotReclaimable[i];
			}
		}
		Displayf("Total Used:   %u[R] + %u[O] + %u[NR] = %u", reclaimable, overhead, notReclaimable, all);
		Displayf("Total Free:   %u internal + %u free after top = %u total free", stats->FreeBytes, HeapSize - HeapOffset, HeapSize - HeapOffset + stats->FreeBytes);
	}
}

// 0x00576160
int memMemoryAllocator::GetUsed(int bucket)
{
	static const unsigned char padding[16] = { 0, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };
	memMemStats stats;
	int used[MemoryBucketCount];
	int total[MemoryBucketCount];

	memset(&stats, 0, sizeof(stats));
	memset(used, 0, sizeof(used));
	memset(total, 0, sizeof(total));

	for (char *block = GetFirstBlock(); block < GetEnd(); block = GetNextBlock(block)) {
		node *n = GetNode(block);
		stats.Blocks++;
		stats.Overhead += padding[n->Size & 15] + sizeof(node);
		if (n->IsFree()) {
			stats.FreeBlocks++;
			stats.FreeBytes += n->Size;
		} else {
			stats.UsedBlocks++;
			stats.UsedBytes += n->Size;
			used[n->MemoryBucket & 15] += n->Size;
			total[n->MemoryBucket & 15] += n->Size + padding[n->Size & 15] + sizeof(node);
		}
	}
	return total[bucket] + NotReclaimable[bucket];
}

// 0x00576240
void memMemoryAllocator::SanityCheck()
{
	if (!Initialized || !UseNodes)
		return;

	char *block = GetFirstBlock();
	int errors = 0;
	node *prev = 0;
	for (; block < GetEnd(); block = GetNextBlock(block)) {
		node *n = GetNode(block);
		if (CheckAlloc && !n->IsFree()) {
			unsigned int *guard = (unsigned int *)block;
			unsigned int caller = guard[0];
			unsigned int lower = guard[1];
			unsigned int size = GetNode(block)->Size;
			errors |= HeapAssert(lower == LowerGuard, (unsigned char *)guard, "Lower guard word", caller);
			errors |= HeapAssert(!memcmp(block + size - 4, &UpperGuard, sizeof(UpperGuard)), (unsigned char *)guard, "Upper guard word", guard[0]);
		}
		errors |= HeapAssert(n->GetPrev() == prev, (unsigned char *)n, "Linked list", 0);
		prev = n;
		if (n->IsFree())
			n->IsChecked = true;
	}
	if (errors)
		*(volatile int *)0 = 0;    // without volatile, clang leaves it out

	for (int bucket = 3; bucket < BucketCount; bucket++)
		for (freenode *f = Buckets[bucket]; f; f = f->NextFree)
			f->IsChecked = false;

	for (char *rest = GetFirstBlock(); rest < GetEnd(); rest = GetNextBlock(rest))
		;
}

// 0x005763B0
void memMemoryAllocator::WriteSummary(const char *name)
{
	if (!Initialized || !UseNodes || UseAllocIds)
		return;

	Stream *stream = Stream::Create(name ? name : "c:\\summary.txt");
	for (char *block = GetFirstBlock(); block < GetEnd(); block = GetNextBlock(block)) {
		node *n = GetNode(block);
		if (n->IsUsed) {
			if (strlen(n->File) >= 512) {
				char file[512];
				strncpy(file, n->File, sizeof(file) - 1);
				file[sizeof(file) - 1] = 0;
				fprintf(stream, "\"%s\",%d,%d,%d\n", file, n->Line & ~node::Flags, n->Size, node::Align(n->Size + sizeof(node)));
			} else {
				fprintf(stream, "\"%s\",%d,%d,%d\n", n->File, n->Line & ~node::Flags, n->Size, node::Align(n->Size + sizeof(node)));
			}
		}
	}
	stream->Close();
}

// 0x005764D0
void memMemoryAllocator::DisplayUsed(const char *title)
{
	if (Current) {
		memMemStats stats;
		Current->GetStats(&stats, false);
		int used = stats.Overhead + stats.UsedBytes;
		for (int i = 0; i < MemoryBucketCount; i++)
			used += Current->NotReclaimable[i];
		Displayf("\x1b[35mHeap MemUsed (%s): %5.3fM\x1b[0m", title, used * (1.0f / (1024 * 1024)));
	}
}

// 0x00576560
int memMemoryAllocator::GetCurrentUsed(int bucket)
{
	int used = -1;
	if (Current) {
		if (bucket != -1)
			return Current->GetUsed(bucket);
		memMemStats stats;
		Current->GetStats(&stats, false);
		used = stats.Overhead + stats.UsedBytes;
		for (int i = 0; i < MemoryBucketCount; i++)
			used += Current->NotReclaimable[i];
	}
	return used;
}

// 0x005765E0
memSmallocator *memMemoryAllocator::GetSmallocator(unsigned int size)
{
	if (!NoSmallocator) {
		if (size <= 8)
			return &Small8;
		if (size <= 12)
			return &Small12;
		if (size <= 16)
			return &Small16;
		if (size <= 32)
			return &Small32;
		if (size <= 48)
			return &Small48;
		if (size <= 64)
			return &Small64;
	}
	return 0;
}

// 0x00576650
void memMemoryAllocator::MarkAllocations()
{
	for (char *block = GetFirstBlock(); block < GetEnd(); block = GetNextBlock(block))
		if (GetNode(block)->IsUsed)
			GetNode(block)->Line |= node::IsOld;
}


// 0x00576690
void memMemoryAllocator::DumpBlock(const void *block, int size)
{
	for (int row = 0; row < 4 && size > 0; row++, block = (const char *)block + 8) {
		int i;
		int left = size;
		Printf("     ");
		for (i = 0; i < 8 && left > 0; i++, left--)
			Printf(" %02x", ((const unsigned char *)block)[i]);
		for (; i < 8; i++)
			Printf("   ");
		Printf("    ");
		left = size;
		for (i = 0; i < 8 && left > 0; i++, left--) {
			int ch = ((const unsigned char *)block)[i];
			Printf("%c", ch < ' ' || ch >= 127 ? '.' : ch);
		}
		size -= 8;
		Printf("\n");
	}
}

// 0x00576770
void memMemoryAllocator::ReportLeaks()
{
	int bytes = 0;
	int count = 0;
	int reportedBytes = 0;
	int reportedCount = 0;

	for (char *block = GetFirstBlock(); block < GetEnd(); block = GetNextBlock(block)) {
		node *n = GetNode(block);
		if (n->IsUsed && n->File && !(n->Line & node::IsOld)) {
			if (!(n->Line & node::IsReported)) {
				if (ShowLeaks) {
					if (UseAllocIds)
						Displayf("%d bytes at 0x%08X from -allocid=%d", n->Size, block, n->AllocId);
					else
						Displayf("%d bytes at 0x%08X from %s, line %d", n->Size, block, n->File, n->Line & ~node::Flags);
					DumpBlock(block, n->Size);
				}
				n->Line |= node::IsReported;
			} else {
				reportedBytes += n->Size;
				reportedCount++;
			}
			bytes += n->Size;
			count++;
		}
	}

	if (reportedCount) {
		Displayf("Bytes leaked: %d (%d previously reported)", bytes, reportedBytes);
		Displayf("Number of leaks: %d (%d previously reported)", count, reportedCount);
	} else {
		Displayf("Bytes leaked: %d", bytes);
		Displayf("Number of leaks: %d", count);
	}
}

// 0x005768B0
void memMemoryAllocator::ReportLeaks(const void *start)
{
	int bytes = 0;
	int count = 0;
	int reportedBytes = 0;
	int reportedCount = 0;

	for (char *block = GetFirstBlock(); block < GetEnd(); block = GetNextBlock(block)) {
		node *n = GetNode(block);
		if (n->IsUsed && block >= start) {
			if (!(n->Line & node::IsReported)) {
				if (UseAllocIds)
					Displayf("-allocid=%d leaked %d bytes at 0x%08X", n->AllocId, n->Size, block);
				else if (n->File)
					Displayf("%s(%d): leaked %d bytes at 0x%08X", n->File, n->Line & ~node::Flags, n->Size, block);
				else
					Displayf("%d bytes leaked at 0x%08X", n->Size, block);
				DumpBlock(block, n->Size);
				n->Line |= node::IsReported;
			} else {
				reportedBytes += n->Size;
				reportedCount++;
			}
			bytes += n->Size;
			count++;
		}
	}

	if (reportedCount) {
		Displayf("Bytes leaked: %d (%d previously reported)", bytes, reportedBytes);
		Displayf("Number of leaks: %d (%d previously reported)", count, reportedCount);
	} else {
		Displayf("Bytes leaked: %d", bytes);
		Displayf("Number of leaks: %d", count);
	}
}

// 0x005769F0
void memMemoryAllocator::MarkCurrentAllocations()
{
	Current->MarkAllocations();
}

// 0x00576A00
void memMemoryAllocator::ReportCurrentLeaks()
{
	Current->ReportLeaks();
}

// 0x00576A10
memMemoryAllocator::memMemoryAllocator() : Heap(0), HeapSize(0), LockCount(0), LowWater(0),
	Small8(8), Small12(12), Small16(16), Small32(32), Small48(48), Small64(64)
{
	Next = First;
	First = this;
	if (datDisplayUsed != DisplayUsed)
		datDisplayUsed = DisplayUsed;
	if (datGetUsed != GetCurrentUsed)
		datGetUsed = GetCurrentUsed;
	if (datMarkAllocations != MarkCurrentAllocations)
		datMarkAllocations = MarkCurrentAllocations;
	if (datReportLeaks != ReportCurrentLeaks)
		datReportLeaks = ReportCurrentLeaks;
}


// 0x00576B40
void *memMemoryAllocator::Allocate(unsigned int size, bool isArray, const char *file, int line)
{
	if (LockCount)
		BlockError();

	if (++AllocCount == BreakAllocId) {
		Displayf("Break on -allocid=%d", AllocCount);
		DEBUG_BREAK();
	}
	if (!AllocCount)
		Warningf("Wow, just did about four billion allocations... (wrapped %d time(s))", ++AllocCountWraps);

	if (!size)
		return 0;

	memSmallocator *smallocator = GetSmallocator(size);
	if (smallocator)
		return smallocator->Allocate(this);

	if (CheckAlloc)
		size += GuardSize;

	unsigned int aligned = node::Align(size);
	char *block;
	if (UseNodes) {
		unsigned int bucket = GetBucket(aligned);
		freenode *n;
		for (n = Buckets[bucket]; n; n = n->NextFree)
			if ((n->Size == aligned || n->Size > aligned + sizeof(node)) && n >= LowWater)
				break;
		if (bucket == 3)
			bucket = 4;
		while (!n && bucket < BucketCount - 1) {
			bucket++;
			for (n = Buckets[bucket]; n; n = n->NextFree)
				if (n->Size > aligned + sizeof(node) && n >= LowWater)
					break;
		}

		if (n) {
			int left = n->Size - aligned - sizeof(node);
			Unlink(n);
			n->Size = size;
			n->IsUsed = true;
			n->Links |= isArray << 1;
			if (SourceFile)
				n->SetSource(SourceFile, SourceLine & ~node::Flags);
			else
				n->SetSource(file, line & ~node::Flags);
			if (left > 0) {
				freenode *rest = (freenode *)n->GetNext();
				rest->Size = left;
				rest->Links = (unsigned int)n;
				if (rest->GetNext() < (node *)GetEnd())
					rest->GetNext()->SetPrev(rest);
				Link(rest);
				if (Last == n)
					Last = rest;
			}
			if (FillAllocations)
				FillMemory(n->GetData(), size);
			block = n->GetData();
			n->MemoryBucket = CurrentHeap;
		} else {
			block = (char *)((unsigned int)(Heap + HeapOffset + 31) & ~15);
			HeapOffset += aligned + sizeof(node);
			node *n = GetNode(block);
			n->Links = isArray << 1 | 1;
			n->SetPrev(Last);
			n->Size = size;
			if (SourceFile)
				n->SetSource(SourceFile, SourceLine & ~node::Flags);
			else
				n->SetSource(file, line & ~node::Flags);
			Last = n;
			if (HeapOffset > HeapSize)
				Quitf("Heap overrun (%d bytes requested)", size);
			if (FillAllocations)
				FillMemory(n->GetData(), size);
			n->MemoryBucket = CurrentHeap;
		}
	} else {
		block = Heap + HeapOffset;
		HeapOffset += aligned;
		if (HeapOffset > HeapSize)
			Quitf("Heap overrun (%d bytes requested)", size);
		if (FillAllocations)
			FillMemory(block, size);
	}

	if (CheckAlloc) {
		unsigned int *guard = (unsigned int *)block;
		unsigned int **frame;
		__asm mov frame, ebp
		block += sizeof(node);
		guard[0] = (*frame)[1];
		guard[1] = LowerGuard;
		*(unsigned int *)((char *)guard + size - 4) = UpperGuard;
	}
	return block;
}


// 0x00576E90
void memMemoryAllocator::Free(void *block, bool isArray)
{
	if (LockCount)
		BlockError();
	if (!block)
		return;
	if (Small8.Free(block, this) || Small12.Free(block, this) || Small16.Free(block, this)
		|| Small32.Free(block, this) || Small48.Free(block, this) || Small64.Free(block, this))
		return;
	if (!Initialized)
		return;

	if (CheckAlloc) {
		block = (char *)block - sizeof(node);
		if (((unsigned int *)block)[1] != LowerGuard || memcmp((char *)block + GetNode(block)->Size - 4, &UpperGuard, sizeof(UpperGuard)))
			SanityCheck();
	}
	if (!Initialized || !UseNodes)
		return;

	freenode *n = (freenode *)GetNode(block);
	if (n != (node *)Heap && n->GetPrev()->GetNext() != n)
		Quitf("Free(%p) - Prev node no longer points back to us", block);
	node *next = n->GetNext();
	if (next != (node *)GetEnd() && next->GetPrev() != n)
		Quitf("Free(%p) - Next node no longer points back to us", block);

	n->IsUsed = false;
	n->Size = node::Align(n->Size);
	if (!UseNodes)
		return;

	freenode *prev = (freenode *)n->GetPrev();
	if (prev && prev->IsFree()) {
		Unlink(prev);
		prev->Size = node::Align(n->Size) + ((char *)n - (char *)prev);
		if (Last == n)
			Last = prev;
		n = prev;
		n->GetNext()->SetPrev(n);
	}

	freenode *after = (freenode *)n->GetNext();
	if (after < (node *)GetEnd() && after->IsFree()) {
		Unlink(after);
		n->Size = node::Align(after->Size) + ((char *)after - (char *)n);
		n->GetNext()->SetPrev(n);
		if (Last == after)
			Last = n;
	} else if (after == (node *)GetEnd()) {
		Last = n->GetPrev();
		HeapOffset = (char *)n - Heap;
		return;
	}
	Link(n);
}

// 0x005770D0
void *memMemoryAllocator::Reallocate(void *block, unsigned int size)
{
	void *result = Allocate(size, false, 0, 0);
	if (block && result) {
		if (NoSmallocator)
			memcpy(result, block, GetNode(block)->Size);
		else
			memcpy(result, block, size);
		Free(block, false);
	}
	return result;
}

// 0x00577130
bool memSmallocator::Free(void *block, memMemoryAllocator *heap)
{
	Chunk **link = &First;
	Chunk *chunk = First;
	while (chunk) {
		if (block >= chunk->GetBlocks() && block < chunk->GetBlocks() + ChunkSize) {
			int index = ((char *)block - chunk->GetBlocks()) / Size;
			chunk->Used[index >> 5] &= ~(1 << (index & 31));
			for (int i = 0; i < WordsPerChunk; i++) {
				if (chunk->Used[i]) {
					// Move it to the front, it has a free block now.
					if (chunk != First) {
						Chunk *next = chunk->Next;
						chunk->Next = First;
						First = chunk;
						*link = next;
					}
					return true;
				}
			}
			*link = chunk->Next;
			heap->Free(chunk, false);
			return true;
		}
		link = &chunk->Next;
		chunk = chunk->Next;
	}
	return false;
}

// 0x005771D0
void *memSmallocator::Allocate(memMemoryAllocator *heap)
{
	for (Chunk *chunk = First; chunk; chunk = chunk->Next) {
		if (chunk->GetBlocks() >= heap->GetLowWater()) {
			for (int i = 0; i < WordsPerChunk; i++) {
				if (chunk->Used[i] != 0xFFFFFFFF) {
					for (int bit = 0; bit < 32; bit++) {
						if (!(chunk->Used[i] & (1 << bit))) {
							chunk->Used[i] |= 1 << bit;
							return chunk->GetBlocks() + (i * 32 + bit) * Size;
						}
					}
				}
			}
		}
	}

	Chunk *chunk2 = (Chunk *)heap->Allocate(ChunkSize + sizeof(Chunk), false, "memSmallocator", __LINE__);
	chunk2->Next = First;
	chunk2->Used[0] = 1;
	for (int j = 1; j < WordsPerChunk; j++)
		chunk2->Used[j] = 0;
	First = chunk2;
	return chunk2->GetBlocks();
}

// 0x005772A0
static void *CheckWatchList(void *block)
{
	for (unsigned int i = 0; i < 32 && WatchList[i]; i++) {
		if (WatchList[i] == block) {
			Displayf("Allocation on watch list hit - 0x%08X  ", block);
			DEBUG_BREAK();
			break;
		}
	}
	return block;
}

// AddressSanitizer has to see each block, so a build with it does without the heap of the game.
#ifdef __SANITIZE_ADDRESS__
#include <stdlib.h>

void *operator new(unsigned int size) { return malloc(size); }
void *operator new(unsigned int size, const char *, int) { return malloc(size); }
void operator delete(void *block) { free(block); }
void operator delete[](void *block) { free(block); }
#else
// 0x005772D0
void *operator new(unsigned int size)
{
	if (AllocateHook)
		return AllocateHook(size, 16);
	return CheckWatchList(memMemoryAllocator::GetCurrent()->Allocate(size, false, "stlunknown", -1));
}

// 0x00577310
void *operator new(unsigned int size, const char *file, int line)
{
	if (AllocateHook)
		return AllocateHook(size, 16);
	return CheckWatchList(memMemoryAllocator::GetCurrent()->Allocate(size, false, file, line));
}

// 0x00577350
void operator delete(void *block)
{
	if (block) {
		if (FreeHook)
			FreeHook(block);
		else
			memMemoryAllocator::FindHeap(block)->Free(block, false);
	}
}

// 0x00577380
void operator delete[](void *block)
{
	if (block) {
		if (FreeHook)
			FreeHook(block);
		else
			memMemoryAllocator::FindHeap(block)->Free(block, true);
	}
}
#endif

// 0x005773B0
void HeapSanityCheck()
{
	memMemoryAllocator::GetCurrent()->SanityCheck();
}
