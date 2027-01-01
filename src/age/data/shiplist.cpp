#include "data/shiplist.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include <string.h>


int datShiplist::Disabled = 1;
datShiplist::Entry *datShiplist::Section;
char datShiplist::FileName[128];
bool (*datShiplist::PreviousCallback)(const char *name, bool readOnly);
int datShiplist::HeapSize;
char *datShiplist::Heap;
int datShiplist::FolderLength;
char *datShiplist::HeapTop;

// 0x006139C0
static void NormalizeName(char *destination, const char *source, int size)
{
	while (--size) {
		char c = *source++;
		if (c == '\\')
			c = '/';
		else if (c >= 'A' && c <= 'Z')
			c += 'a' - 'A';
		*destination++ = c;
	}
	*destination = 0;
}

// 0x006139F0
void datShiplist::Write()
{
	Stream *stream = Stream::Create(FileName);
	if (!stream) {
		Errorf("Cannot write shiplist '%s'", FileName);
		return;
	}
	for (Entry *entry = (Entry *)Heap; entry; entry = entry->Next)
		fprintf(stream, "%s\r\n", entry->Name);
	stream->Close();
}

// 0x00613A50
void datShiplist::AddEntry(const char *name)
{
	Entry *entry = (Entry *)HeapTop;
	HeapTop += sizeof(Entry *) + ((strlen(name) + 4) & ~3);
	if (HeapTop > Heap + HeapSize)
		Quitf("datShiplist name heap overrun");

	if (!Section) {
		entry->Next = 0;
		Section = entry;
	} else {
		// At the end of the current section.
		Entry *last = Section;
		while (last->Next && last->Next->Name[0] != ':')
			last = last->Next;
		entry->Next = last->Next;
		last->Next = entry;
		if (name[0] == ':')
			Section = entry;
	}
	strcpy(entry->Name, name);
}

// 0x00613AF0
void datShiplist::SetSection(const char *name)
{
	if (Disabled)
		return;
	Entry *entry = (Entry *)Heap;
	do {
		if (!strcmp(entry->Name, name)) {
			Section = entry;
			return;
		}
		entry = entry->Next;
	} while (entry);
	AddEntry(name);
}

// 0x00613B60
void datShiplist::AddFile(const char *name)
{
	Entry *entry = (Entry *)Heap;
	Entry *section = 0;
	if (Heap) {
		do {
			if (!strcmp(name, entry->Name)) {
				if (Section != section)
					Warningf("datShiplist - File '%s' originally in section [%s] now seen in [%s]", name, section->Name, Section->Name);
				return;
			}
			if (entry->Name[0] == ':')
				section = entry;
			entry = entry->Next;
		} while (entry);
	}
	AddEntry(name);
	Displayf("Added [%s] to shiplist in section [%s] (%d bytes)", name, Section->Name, HeapTop - Heap);
	Write();
}

// 0x00613C30
bool datShiplist::FileOpened(const char *name, bool readOnly)
{
	if (Disabled || !strncmp(name, "host0:", 6) || !strncmp(name, "cdrom0:", 7))
		return true;

	if (readOnly) {
		// Leave out the folder that the list itself is in.
		char path[256];
		int i = 0;
		NormalizeName(path, name, sizeof(path));
		while (path[i] == FileName[i] && i < FolderLength)
			i++;
		while (path[i] == '/' || path[i] == '\\')
			i++;
		AddFile(path + i);
	}
	return !PreviousCallback || PreviousCallback(name, readOnly);
}

// 0x00613D20
void datShiplist::Load()
{
	Disabled++;
	Stream *stream = Stream::Open(FileName, true);
	Disabled--;
	HeapTop = Heap;
	if (!stream) {
		AddEntry(":STARTUP");
		return;
	}
	char line[256];
	while (fgets(line, sizeof(line), stream)) {
		int length = strlen(line);
		while (length && line[length - 1] < ' ')
			line[--length] = 0;
		AddEntry(line);
	}
	stream->Close();
	Displayf("%d bytes in shiplist", HeapTop - Heap);
}

// 0x00613E00
void datShiplist::Init(const char *name, char *heap, int heapSize)
{
	PreviousCallback = Stream::OpenCallback;
	Stream::SetOpenCallback(FileOpened);
	strcpy(FileName, datAssetManager::GetPath());
	strcat(FileName, name);
	NormalizeName(FileName, FileName, sizeof(FileName));
	FolderLength = strrchr(FileName, '/') - FileName + 1;
	Displayf("Shipfile name is '%s' (base is %d)", FileName, FolderLength);
	Heap = heap;
	HeapSize = heapSize;
	Load();
	Disabled--;
}
