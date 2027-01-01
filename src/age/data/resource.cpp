// The file name is in the exe, next to its allocations.
#include "data/resource.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/memory.h"
#include "data/pager.h"
#include "data/stream.h"
#include <stdlib.h>
#include <string.h>


// For %c%c%c%c. Our name.
#define MAGIC_LETTERS(magic) (magic) & 0xFF, (magic) >> 8 & 0xFF, (magic) >> 16 & 0xFF, (magic) >> 24 & 0xFF

datResourceType *datResourceType::First;
datResourceHeader *datResourceHeader::Loaded[Slots];
datResourceNames *datResourceNames::First;

// #line gives an allocation its original line number, which the exe holds.

// 0x00614AD0
void *datResourceLoader::FUN_00614ad0(int size)
{
#line 214
	return AllocateAligned(size, 64, __FILE__, __LINE__);
}

// 0x00614AF0
void datResourceLoader::FUN_00614af0(void *block)
{
	FreeAligned(block);
}

// Places every resource of a file that was just loaded.
// 0x00614B00
void datResourceHeader::FUN_00614b00(int slot)
{
	Magic = MAKE_MAGIC('r', 's', 'c', 0);
	char *base = (char *)this;
	for (int i = 0; i < Count; i++) {
		int offset = Entries[i].Offset;
		int magic = Entries[i].Magic;
		int size = Entries[i + 1].Offset - offset;
		if (magic > 0xFF) {
			datResourceType *type = datResourceType::Find(magic);
			if (type) {
				datResource resource((char *)this + offset, base + offset, size);
				Loaded[slot] = this;
				type->Place(resource);
			} else {
				Quitf("Unknown resource %c%c%c%c", MAGIC_LETTERS(magic));
			}
		} else if (magic == 0) {
			base -= offset;
		}
	}
}

// The resource with this number, 0 for none.
// 0x00614BD0
void *datResourceHeader::Translate(int number, int magic)
{
	if (!number)
		return 0;
	if (number < 0)
		number += Count;
	else
		number--;
	int found = Entries[number].Magic;
	if (found != magic)
		Quitf("datResourceHeader::Translate(%d) - Expected %c%c%c%c, got %c%c%c%c", number,
			MAGIC_LETTERS(magic), MAGIC_LETTERS(found));
	return (char *)this + Entries[number].Offset;
}

// Places a resource that lies inside another one.
// 0x00614C50
void *datResourceHeader::FUN_00614c50(int offset, int magic, char *base)
{
	datResourceType *type = datResourceType::Find(magic);
	if (type) {
		datResource resource(base + offset, base, 0);
		Loaded[0] = this;
		type->Place(resource);
	} else {
		Quitf("Unknown resource %c%c%c%c", MAGIC_LETTERS(magic));
	}
	return base + offset;
}

// The number of a resource, 0 if it is not from this file.
// 0x00614CF0
int datResourceHeader::FUN_00614cf0(const void *resource)
{
	int offset = (const char *)resource - (const char *)this;
	for (int i = 0; i < Count; i++)
		if (Entries[i].Offset == offset)
			return i + 1;
	return 0;
}

// 0x00614D20
datResourceNames *datResourceNames::FUN_00614d20(datResourceHeader *header, Stream *stream)
{
#line 425
	datResourceNames *names = (datResourceNames *)NEW char[stream->Size()];
	stream->Read(names, stream->Size());
	for (int i = 0; i < names->Count; i++)
		names->Entries[i].Name += (int)names;
	names->Header = header;
	names->Next = First;
	First = names;
	return names;
}

// 0x00614D90
void datResourceNames::FUN_00614d90()
{
	datResourceNames **link = &First;
	while (*link && *link != this)
		link = &(*link)->Next;
	*link = Next;
	delete[] (char *)this;
}

// 0x00614DC0
void datResourceNames::FUN_00614dc0(datResourceHeader *header)
{
	Header = header;
}

// 0x00614DD0
static int CompareEntries(const void *a, const void *b)
{
	const datResourceNames::Entry *first = (const datResourceNames::Entry *)a;
	const datResourceNames::Entry *second = (const datResourceNames::Entry *)b;
	int order = _stricmp(first->Name, second->Name);
	if (!order)
		order = first->Magic - second->Magic;
	return order;
}

// Takes the drive, the folders and the extension off a path, and makes it lower case. Our name.
// 0x00614E00
char *GetBaseName(char *dest, const char *path)
{
	char *out = dest;
	if (path[0] && path[1] == ':')
		path += 2;
	for (const char *s = path; *s; s++)
		if (*s == '/' || *s == '\\')
			path = s + 1;

	const char *end = strrchr(path, '.');
	if (!end)
		end = path + strlen(path);

	while (path < end) {
		char c = *path++;
		if (c >= 'A' && c <= 'Z')
			c += 'a' - 'A';
		*out++ = c;
	}
	*out = 0;
	return dest;
}

// 0x00614E80
int datResourceNames::FUN_00614e80(const char *name, int magic)
{
	char buffer[128];
	Entry key;
	key.Name = GetBaseName(buffer, name);
	key.Magic = magic;
	const Entry *entry = (const Entry *)bsearch(&key, Entries, Count, sizeof(Entry), CompareEntries);
	return entry ? entry->Number : 0;
}

// 0x00614EF0
void *FUN_00614ef0(const char *name, int magic)
{
	char buffer[128];
	const char *base = GetBaseName(buffer, name);
	for (datResourceNames *names = datResourceNames::First; names; names = names->Next) {
		int number = names->FUN_00614e80(base, magic);
		if (number)
			return names->Header->Translate(number & datResourceHeader::NumberMask, magic);
	}
	return 0;
}

// 0x00614F60
const char *datResourceNames::FUN_00614f60(const void *resource, int *magic)
{
	int number = Header->FUN_00614cf0(resource);
	if (number) {
		for (int i = 0; i < Count; i++) {
			if ((Entries[i].Number & datResourceHeader::NumberMask) == number) {
				*magic = Entries[i].Magic;
				return Entries[i].Name;
			}
		}
	}
	return 0;
}

// 0x00614FC0
datResourceHeader *datResourceLoader::FUN_00614fc0(const char *name, int slot)
{
	Stream *stream = ASSETP->Open(name, "rsc", false, true);
	if (!stream) {
		Errorf("Failed to open '%s'", name);
		return 0;
	}
	int size = stream->Size();
	datResourceHeader *header = (datResourceHeader *)FUN_00614ad0(size);
	stream->Read(header, size);
	stream->Close();
	header->FUN_00614b00(slot);
	return header;
}

// Our name.
// 0x00615090
static void PagedIn(void *data, int slot)
{
	((datResourceHeader *)data)->FUN_00614b00(slot);
}

static datPagerCallback PagedInCallback = { PagedIn };

// Reads a resource file through the pager, into `header` if it is given. It is placed once it has arrived.
// 0x00615040
datResourceHeader *datResourceLoader::FUN_00615040(datPager *pager, int slot, datResourceHeader *header)
{
	if (!header)
		header = (datResourceHeader *)FUN_00614ad0(pager->PageCount << datPager::PageShift);
	header->Magic = 0;
	header->Count = 0;
	return FUN_006166b0(header, pager, 0, pager->PageCount, &PagedInCallback, slot) ? header : 0;
}

// 0x006150A0
datResourceNames *FUN_006150a0(const char *name, datResourceHeader *header)
{
	Stream *stream = ASSETP->Open(name, "rnt", false, true);
	if (!stream)
		return 0;
	datResourceNames *names = datResourceNames::FUN_00614d20(header, stream);
	stream->Close();
	return names;
}

// 0x006150E0
datResourceNames *FUN_006150e0(const char *name, datResourceHeader *header, const coreFileMethods *methods)
{
	Stream *stream = methods ? Stream::Open(name, methods, true) : Stream::Open(name, true);
	if (!stream)
		return 0;
	datResourceNames *names = datResourceNames::FUN_00614d20(header, stream);
	stream->Close();
	return names;
}

// 0x00615130
const char *FUN_00615130(const void *resource, int *magic)
{
	for (datResourceNames *names = datResourceNames::First; names; names = names->Next) {
		const char *name = names->FUN_00614f60(resource, magic);
		if (name)
			return name;
	}
	return 0;
}
