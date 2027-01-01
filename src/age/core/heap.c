#include "core/heap.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/hash.h"
#include "data/stream.h"
#include "gfx/pipeline.h"
#include "memory/allocator.h"
#include "memory/valloc.h"
#include "zipfile/autoinit.h"
#include "zipfile/zipfile.h"


void ageInit(const char *path, bool hierarchical, bool addExtension);

static memMemoryAllocator *SavedAllocator;
static memSafeHeap *SafeHeap;
static memMemoryAllocator *Allocator;

// 0x005773C0
void InitHeap(const char *path, int heapSize, bool setRes, bool hierarchical, bool addExtension)
{
	ageInit(path, hierarchical, addExtension);
	if (setRes)
		gfxPipeline::SetRes(640, 480, 32, 32, false);
	if (!gfxPipeline::BeginGfx())
		Quitf("Could not start graphics.  Please check that you're in 32bpp mode and you have a DX9-class video driver.");

#line 42
	SafeHeap = NEW memSafeHeap;
	Allocator = NEW memMemoryAllocator;
	SafeHeap->Init(Allocator, heapSize << 20, true, true, datArgParser::Get("checkalloc"));
	SavedAllocator = memMemoryAllocator::GetCurrent();
	memMemoryAllocator::SetCurrent(Allocator);
}

// 0x005774B0
void InitArchives(const char *archive)
{
	if (datArgParser::Get("archive"))
		zipAutoInit();
	gfxPipeline::Begin();
}

// 0x005774D0
void ShutdownArchives()
{
	gfxPipeline::End();
	zipFile::KillAll();
	HashTable::KillAll();
	SafeHeap->Restart();
	Stream::DumpOpenFiles();
}

// 0x005774F0
void ShutdownHeap()
{
	memMemoryAllocator::SetCurrent(SavedAllocator);
	delete Allocator;
	Allocator = 0;
	delete SafeHeap;
	SafeHeap = 0;
	gfxPipeline::EndGfx();
}
