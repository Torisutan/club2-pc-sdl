#include "data/tagfile.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/resource.h"
#include "data/stream.h"


// 0x006172B0
datTagFile::datTagFile()
{
	File = 0;
	NextOffset = 0;
	Writing = false;
	CloseAtEnd = true;
}

// 0x006172D0
datTagFile::~datTagFile()
{
	if (File)
		File->Close();
}

// 0x006172E0
Stream *datTagFile::Open(Stream *file)
{
	Writing = false;
	File = file;
	if (file) {
		int magic;
		if (File->ReadInt(&magic, 1) == 1 && magic == MAKE_MAGIC('T', 'S', 'V', '1')) {
			NextOffset = sizeof(magic);
			return File;
		}
		File->Close();
		File = 0;
	}
	return 0;
}

// 0x00617330
void datTagFile::Close()
{
	if (File) {
		if (Writing) {
			int end = 0;
			File->WriteShort(&end, 1);
		}
		File->Close();
		File = 0;
		NextOffset = 0;
	}
}

// 0x00617370
bool datTagFile::NextTag(unsigned short &tag, int &size)
{
	if (!File || Writing)
		return false;
	int offset = File->Tell();
	if (offset < NextOffset) {
		File->Seek(NextOffset);
	} else if (offset > NextOffset) {
		Errorf("Last tag overran by %d bytes!  Aborting file.", offset - NextOffset);
		if (CloseAtEnd)
			Close();
		return false;
	}
	tag = 0;
	if (File->ReadShort(&tag, 1) == 1 && tag) {
		size = 0;
		if (File->ReadInt(&size, 1) == 1) {
			NextOffset += sizeof(tag) + sizeof(size) + size;
			return true;
		}
	}
	if (CloseAtEnd)
		Close();
	return false;
}

// 0x00617420
Stream *datTagFile::Open(const char *name)
{
	return Open(Stream::Open(name, true));
}

// 0x00617440
Stream *datTagFile::Open(const char *dir, const char *name, const char *extension)
{
	return Open(ASSETP->Open(dir, name, extension, false, true));
}
