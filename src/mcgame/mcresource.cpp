// The file name is in the exe, next to its allocation. The names are ours.
#include "mcgame/mcresource.h"

#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"


static mcResourceLoader *ResourceLoader;

// 0x0053CA10
void CreateResourceLoader()
{
#line 18
	ResourceLoader = NEW mcResourceLoader;
}

// 0x0053CA30
mcResourceLoader *GetResourceLoader()
{
	return ResourceLoader;
}

// 0x0053CA40
datResourceHeader *mcResourceLoader::Reload(datResourceHeader *header, const char *name, int slot)
{
	Stream *stream = ASSETP->Open(name, "rsc", false, true);
	if (!stream) {
		Errorf("Failed to open '%s'", name);
		return 0;
	}
	stream->Read(header, stream->Size());
	stream->Close();
	// The slot belongs to another file.
	datResourceHeader *loaded = datResourceHeader::Loaded[slot];
	header->FUN_00614b00(slot);
	datResourceHeader::Loaded[slot] = loaded;
	return header;
}

// 0x0053CAC0
datResourceHeader *mcResourceLoader::Reload(datResourceHeader *memory, int size, const char *name, int slot)
{
	Stream *stream = ASSETP->Open(name, "rsc", false, true);
	if (!stream) {
		Errorf("Failed to open '%s'", name);
		return 0;
	}
	stream->Read(memory, stream->Size());
	stream->Close();
	datResourceHeader *loaded = datResourceHeader::Loaded[slot];
	memory->FUN_00614b00(slot);
	datResourceHeader::Loaded[slot] = loaded;
	return memory;
}

// 0x0053CB40
void DestroyResourceLoader()
{
	if (ResourceLoader)
		delete ResourceLoader;
	ResourceLoader = 0;
}
