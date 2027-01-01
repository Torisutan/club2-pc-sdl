// The names are explained in zipfile.h. Those of the static functions here are ours.
#include "zipfile.h"
#include "core/new.h"
#include "core/output.h"
#include "data/memory.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/timer.h"
#include <stdlib.h>
#include <string.h>
#include <windows.h>


enum { MaxHandles = 16, BufferSize = 4096, SectorShift = 11, SectorSize = 1 << SectorShift, Alignment = 128 };

// The key of an encrypted directory. All zero in this build: nothing is encrypted.
static GUID DirectoryKey;

int zipFile::sm_SeekCount;
bool zipFile::s_8to6CompressNameHeap;
float zipFile::sm_SeekTime;
bool zipFile::s_PrefixCompressNameHeap;
static zipHandle Handles[MaxHandles];
float zipFile::sm_ReadTime;
bool zipFile::sm_LogOpen;
zipFile *zipFile::sm_First;
static coreFileMethods *PreviousMethods;

coreFileMethods zipFile::sm_ZipMethods = {
	zipFile::zipOpen, zipFile::zipCreate, zipFile::zipRead, zipFile::zipWrite, zipFile::zipSeek,
	zipFile::zipClose, zipFile::zipEnumFiles, zipFile::zipSize, 0, zipFile::zipPaging
};

// File names can be packed: 6 bits for each character, and a prefix that is shared with the name before.
// Codes from FirstPrefixCode on are not characters. Two of them start a name that shares a prefix.
enum { FirstPrefixCode = 56 };
static const char CodeToChar[64] = "\0 #$()-./?0123456789_abcdefghijklmnopqrstuvwxyz~";

// 0x005FC600
int zipFile::zipCreate(const char *name)
{
	Errorf("Cannot create on zip file");
	return -1;
}

// 0x005FC620
int zipFile::zipWrite(int handle, const void *data, int size)
{
	Errorf("Cannot write on zip file");
	return -1;
}

// 0x005FC640
int zipFile::zipClose(int handle)
{
	inflateEnd(&Handles[handle].Inflater);
	Handles[handle].Entry = 0;
	return 0;
}

// 0x005FC670
int zipFile::zipSize(int handle)
{
	return Handles[handle].Entry->Size;
}

// 0x005FC690
zipFile::zipFile()
{
	EntryCount = 0;
	Methods = 0;
	FileHandle = -1;
	Next = sm_First;
	sm_First = this;
	Names = 0;
	Entries = 0;
}

// 0x005FC6C0
zipFile::~zipFile()
{
	FreeAligned(Names);
	FreeAligned(Entries);
	if (FileHandle != -1 && Methods) {
		Methods->Close(FileHandle);
		CloseHandle(PagingHandle);
	}
	sm_First = Next;
}

// 0x005FC720
int zipFile::internalSeek(int offset)
{
	if (CurrentOffset != offset) {
		sm_SeekCount++;
		Timer timer;
		CurrentOffset = offset;
		if (Methods)
			Methods->Seek(FileHandle, offset, SEEK_SET);
		sm_SeekTime += timer.Time();
	}
	return CurrentOffset;
}

// 0x005FC7A0
static void ReadError()
{
	Errorf("Error reading zipfile from host, was fileserver reset?");
	for (;;)
		;
}

// 0x005FC7C0
int zipFile::internalRead(void *data, int size, bool)
{
	if (!Methods) {
		memcpy(data, (char *)FileHandle + CurrentOffset, size);
		return size;
	}
	if (size > 0) {
		Timer timer;
		if (Methods->Read(FileHandle, data, size) != size)
			ReadError();
		sm_ReadTime += timer.Time();
		CurrentOffset += size;
	}
	return size;
}

// Compares two paths. Case does not count, and a backslash is a slash.
// 0x005FC860
static int ComparePaths(const unsigned char *a, const unsigned char *b)
{
	int ca, cb;
	do {
		ca = *a++;
		if (ca >= 'A' && ca <= 'Z')
			ca += 'a' - 'A';
		else if (ca == '\\')
			ca = '/';
		cb = *b++;
		if (cb >= 'A' && cb <= 'Z')
			cb += 'a' - 'A';
		else if (cb == '\\')
			cb = '/';
	} while (ca && ca == cb);
	return ca - cb;
}

// 0x005FC8B0
static int CompareEntries(const void *a, const void *b)
{
	return ComparePaths((const unsigned char *)((const zipEntry *)a)->Name, (const unsigned char *)((const zipEntry *)b)->Name);
}

// 0x005FC8D0
static int ComparePackedEntries(const void *a, const void *b)
{
	const unsigned char *nameA = (const unsigned char *)((const zipEntry *)a)->Name;
	const unsigned char *nameB = (const unsigned char *)((const zipEntry *)b)->Name;
	int bit = 0;
	int ca = 0;
	int cb = 0;
	do {
		int i = bit >> 3;
		switch (bit & 7) {
		case 0:
			ca = nameA[i] & 63;
			cb = nameB[i] & 63;
			break;
		case 2:
			ca = nameA[i] >> 2;
			cb = nameB[i] >> 2;
			break;
		case 4:
			ca = nameA[i] >> 4 | (nameA[i + 1] & 3) << 4;
			cb = nameB[i] >> 4 | (nameB[i + 1] & 3) << 4;
			break;
		case 6:
			ca = nameA[i] >> 6 | (nameA[i + 1] & 15) << 2;
			cb = nameB[i] >> 6 | (nameB[i + 1] & 15) << 2;
			break;
		}
		bit += 6;
	} while (ca && ca == cb);
	return ca - cb;
}

// 0x005FC9B0
coreFileMethods *zipFile::GetMethods()
{
	return &sm_ZipMethods;
}

// Unpacks the 6-bit codes from a given bit on. Returns the length with the 0 at the end. dest can be 0.
// 0x005FC9C0
static int UnpackName(char *dest, const unsigned char *src, int bit)
{
	int length = 0;
	int code = 0;
	do {
		int i = bit >> 3;
		switch (bit & 7) {
		case 0:
			code = src[i] & 63;
			break;
		case 2:
			code = src[i] >> 2;
			break;
		case 4:
			code = src[i] >> 4 | (src[i + 1] & 3) << 4;
			break;
		case 6:
			code = src[i] >> 6 | (src[i + 1] & 15) << 2;
			break;
		}
		bit += 6;
		if (dest)
			dest[length] = CodeToChar[code];
		length++;
	} while (code);
	return length;
}

// At 0x005FCA60, still open: docs/wip/zipfile.c. Returns the packed size. dest can be 0.
int PackName(char *dest, const char *name);


// 0x005FCA60
int PackName(char *dest, const char *name)
{
	int bits = 0;
	int buffer = 0;
	int size = 0;
	int code;
	do {
		code = (unsigned char)*name++;
		if (code >= 'A' && code <= 'Z')
			code = code - 'A' + 21;
		else if (code >= 'a' && code <= 'z')
			code = code - 'a' + 21;
		else if (code >= '0' && code <= '9')
			code = code - '0' + 10;
		else {
			switch (code) {
			case 0: break;
			case ' ': code = 1; break;
			case '#': code = 2; break;
			case '$': code = 3; break;
			case '(': code = 4; break;
			case ')': code = 5; break;
			case '-': code = 6; break;
			case '.': code = 7; break;
			case '/':
			case '\\': code = 8; break;
			case '_': code = 20; break;
			case '~': code = 47; break;
			default:
				if (code >= 128 && code < 192) {
					code -= 128;
				} else {
					Warningf("Character %c (%d) in zipfile name", code, code);
					code = 48;	// a 0 in CodeToChar, but not the end of the name
				}
			}
		}
		buffer |= code << bits;
		bits += 6;
		if (bits >= 8) {
			if (dest)
				dest[size] = buffer;
			size++;
			buffer >>= 8;
			bits -= 8;
		}
	} while (code);
	if (bits) {
		if (dest)
			dest[size] = buffer;
		size++;
	}
	return size;
}

// Packs the names of a sorted directory. Returns the new names and frees the old ones.
// 0x005FCC20
char *PackNames(zipEntry *entries, int count, char *names, int *packedSize)
{
	char *shared = 0;
	int size;
	for (int pass = 1; pass <= 2; pass++) {
		char previous[256];
		previous[0] = 0;
		int lastWhole = 0;
		size = 0;
		for (int i = 0; i < count; i++) {
			char *name = entries[i].Name;
			if (pass == 2)
				entries[i].Name = shared + size;
			int prefix = 0;
			if (i - lastWhole < 32) {
				while (name[prefix] && previous[prefix] == name[prefix])
					prefix++;
			}
			if (prefix) {
				if (pass == 2) {	// from 128 on, PackName takes a character as a code
					shared[size] = 128 + FirstPrefixCode + (prefix & 7);
					shared[size + 1] = 128 + 32 + (prefix >> 3);
				}
				size += 2;
			} else {
				lastWhole = i;
			}
			for (; name[prefix]; prefix++, size++) {
				if (pass == 2)
					shared[size] = name[prefix];
			}
			if (pass == 2)
				shared[size] = 0;
			size++;
			strcpy(previous, name);
		}
		if (pass == 1)
#line 983
			shared = (char *)AllocateAligned(size, Alignment, __FILE__, __LINE__);
	}
	FreeAligned(names);
	zipFile::s_PrefixCompressNameHeap = true;
	Displayf("Prefix compression reduces name heap to %d bytes", size);

	int total = 0;
	for (int i = 0; i < count; i++)
		total += PackName(0, entries[i].Name);
	Displayf("Compressing name heap down to %d", total);
	if (packedSize)
		*packedSize = total;
#line 1004
	char *packed = (char *)AllocateAligned(total, Alignment, __FILE__, __LINE__);
	for (i = 0; i < count; i++) {
		total -= PackName(0, entries[i].Name);
		PackName(packed + total, entries[i].Name);
		entries[i].Name = packed + total;
	}
	FreeAligned(shared);
	zipFile::s_8to6CompressNameHeap = true;
	return packed;
}

// Does not know packed names. A backslash ends the path; a slash in its place was probably meant.
// 0x005FCE60
int zipFile::EnumFiles(const char *path, coreEnumFilesCallback callback, void *data)
{
	int count = 0;
	char folder[256];
	strcpy(folder, path);
	while (strchr(folder, '\\'))
		*strchr(folder, '\\') = 0;
	int length = strlen(folder);
	if (length && folder[length - 1] != '/') {
		folder[length++] = '/';
		folder[length] = 0;
	}
	for (int i = 0; i < EntryCount; i++) {
		zipEntry &entry = Entries[i];
		if (!strnicmp(entry.Name, folder, length)) {
			count++;
			callback(entry.Name + length, false, data);
		}
	}
	return count;
}

// 0x005FCF70
void zipFile::SetLogOpen(bool log, bool)
{
	sm_LogOpen = log;
}

// XTEA with 32 rounds, as its authors published it.
// 0x005FCF80
void Decipher(const unsigned int *v, unsigned int *w, const unsigned int *key)
{
	unsigned int y = v[0], z = v[1], sum = 0xC6EF3720, delta = 0x9E3779B9, n = 32;
	while (n-- > 0) {
		z -= (y << 4 ^ y >> 5) + y ^ sum + key[sum >> 11 & 3];
		sum -= delta;
		y -= (z << 4 ^ z >> 5) + z ^ sum + key[sum & 3];
	}
	w[0] = y;
	w[1] = z;
}

// 0x005FD000
void Decrypt(unsigned int *data, int size)
{
	if (DirectoryKey.Data1 || DirectoryKey.Data2 || DirectoryKey.Data3) {
		for (int i = 0; i < size; i += 8, data += 2)
			Decipher(data, data, (unsigned int *)&DirectoryKey);
	}
}

// 0x005FD050
int zipHandle::Read(void *data, int size)
{
	if ((int)(Entry->Size - Offset) < size)
		size = Entry->Size - Offset;
	if (Entry->Size != Entry->CompressedSize) {
		char buffer[BufferSize];
		Inflater.next_out = (Bytef *)data;
		Inflater.avail_out = size;
		while (Inflater.avail_out) {
			if (!Inflater.avail_in) {
				unsigned int rawSize = BufferSize;
				if (Entry->CompressedSize - RawOffset < rawSize)
					rawSize = Entry->CompressedSize - RawOffset;
				File->internalSeek(Entry->Offset + RawOffset);
				Inflater.avail_in = File->internalRead(buffer, rawSize, true);
				RawOffset += Inflater.avail_in;
				Inflater.next_in = (Bytef *)buffer;
			}
			int result = inflate(&Inflater, Z_SYNC_FLUSH);
			if (result == Z_STREAM_END)
				break;
			if (result < 0)
				Quitf("Fatal disc error");
		}
		size -= Inflater.avail_out;
		Offset += size;
		RawOffset -= Inflater.avail_in;
		Inflater.next_in = 0;
		Inflater.avail_in = 0;
	} else {
		File->internalSeek(Entry->Offset + Offset);
		File->internalRead(data, size, false);
		Offset += size;
	}
	return size;
}

// 0x005FD170
int zipHandle::Seek(int offset, int whence)
{
	if (Entry->Size != Entry->CompressedSize) {
		unsigned int target;
		switch (whence) {
		case SEEK_SET:
			target = offset;
			break;
		case SEEK_CUR:
			target = Offset + offset;
			break;
		case SEEK_END:
			target = Entry->Size + offset;
			break;
		default:
			return -1;
		}
		if (target > Entry->Size)
			target = Entry->Size;
		if (target < Offset) {
			Offset = RawOffset = 0;
			inflateReset(&Inflater);
		}
		while (target > Offset) {
			char buffer[BufferSize];
			unsigned int size = target - Offset;
			if (size > BufferSize)
				size = BufferSize;
			Read(buffer, size);
		}
		return target;
	}

	int start = Entry->Offset;
	switch (whence) {
	case SEEK_SET:
		return Offset = File->internalSeek(start + offset) - start;
	case SEEK_CUR:
		return Offset = File->internalSeek(start + Offset + offset) - start;
	case SEEK_END:
		return Offset = File->internalSeek(start + Entry->Size + offset) - start;
	default:
		return -1;
	}
}

// 0x005FD280
int zipFile::zipRead(int handle, void *data, int size)
{
	return Handles[handle].Read(data, size);
}

// 0x005FD2A0
int zipFile::zipSeek(int handle, int offset, int whence)
{
	return Handles[handle].Seek(offset, whence);
}

// 0x005FD2C0
int zipFile::zipEnumFiles(const char *path, coreEnumFilesCallback callback, void *data)
{
	int count = 0;
	for (zipFile *file = sm_First; file; file = file->Next)
		count += file->EnumFiles(path, callback, data);
	return count;
}

// 0x005FD300
void zipFile::KillAll()
{
	while (sm_First)
		delete sm_First;
}

// Unpacks a name. Its prefix comes from the entries before it.
// 0x005FD330
static void UnpackSharedName(char *dest, const zipEntry *entry)
{
	const unsigned char *name = (const unsigned char *)entry->Name;
	if ((name[0] & 63) >= FirstPrefixCode) {
		int prefix = (name[0] & 63) - FirstPrefixCode | name[0] >> 6 << 3 | (name[1] & 7) << 5;
		UnpackSharedName(dest, entry - 1);
		UnpackName(dest + prefix, name, 12);
	} else {
		UnpackName(dest, name, 0);
	}
}

// 0x005FD3A0
static int CompareNameToEntry(const void *name, const void *entry)
{
	char entryName[256];
	UnpackSharedName(entryName, (const zipEntry *)entry);
	return ComparePaths((const unsigned char *)name, (const unsigned char *)entryName);
}

// 0x005FD3D0
bool zipFile::ReadDirectory(const char *name, Stream *stream)
{
	bool packed = false;
	unsigned int magic;
	stream->ReadInt(&magic, 1);
	if (magic == 'EVAD' || magic == 'evaD') {
		Displayf("'%s' is optimized archive.", name);
		packed = magic == 'evaD';
		if (packed) {
			s_PrefixCompressNameHeap = true;
			s_8to6CompressNameHeap = true;
		}
		unsigned int entriesSize, namesSize;
		stream->ReadInt(&EntryCount, 1);
		stream->ReadInt(&entriesSize, 1);
		stream->ReadInt(&namesSize, 1);
#line 1044
		Entries = (zipEntry *)AllocateAligned(entriesSize, Alignment, __FILE__, __LINE__);
		Names = (char *)AllocateAligned(namesSize, Alignment, __FILE__, __LINE__);
		stream->Seek(SectorSize);
		stream->ReadInt(Entries, entriesSize >> 2);
		Decrypt((unsigned int *)Entries, entriesSize);
		stream->Read(Names, namesSize);
		for (int i = 0; i < EntryCount; i++)
			Entries[i].Name += (int)Names;	// an offset in the file
		Displayf("%s: %d files in central directory (%d bytes + %d string heap = %d total).",
			name, EntryCount, entriesSize, namesSize, entriesSize + namesSize);
	} else {
		stream->Seek(stream->Size() - 22);
		unsigned int signature = 0;
		stream->ReadInt(&signature, 1);
		if (signature != 0x06054B50) {
			Warningf("%s: Central directory signature not found (zipfile comments not supported).", name);
			stream->Close();
			return false;
		}

		unsigned short here, all;
		stream->ReadShort(&here, 1);
		stream->ReadShort(&all, 1);
		if (here != all) {
			Warningf("%s: Multi-part zipfiles not supported.", name);
			stream->Close();
			return false;
		}
		stream->ReadShort(&here, 1);
		stream->ReadShort(&all, 1);
		int directorySize, directoryOffset;
		stream->ReadInt(&directorySize, 1);
		stream->ReadInt(&directoryOffset, 1);
		EntryCount = here;
#line 1098
		Entries = (zipEntry *)AllocateAligned(EntryCount * sizeof(zipEntry), Alignment, __FILE__, __LINE__);
		int namesSize = directorySize - EntryCount * (46 - 1);	// the header of each entry goes, a 0 comes
#line 1101
		Names = (char *)AllocateAligned(namesSize, Alignment, __FILE__, __LINE__);
		stream->Seek(directoryOffset);

		int count = 0;
		int namesUsed = 0;
		while (stream->ReadInt(&signature, 1) && signature == 0x02014B50) {
			char skipped[32];
			unsigned short method, nameLength, extraLength, commentLength;
			int size, compressedSize, offset;
			char entryName[256], extra[256], comment[256];
			stream->Read(skipped, 6);
			stream->ReadShort(&method, 1);
			if (method != 0 && method != Z_DEFLATED) {
				Warningf("%s: Compression method besides store or deflate encountered.", name);
				stream->Close();
				return false;
			}
			stream->Read(skipped, 8);
			stream->ReadInt(&compressedSize, 1);
			stream->ReadInt(&size, 1);
			stream->ReadShort(&nameLength, 1);
			stream->ReadShort(&extraLength, 1);
			stream->ReadShort(&commentLength, 1);
			stream->Read(skipped, 8);
			stream->ReadInt(&offset, 1);
			stream->Read(entryName, nameLength);
			entryName[nameLength++] = 0;
			stream->Read(extra, extraLength);
			if (extraLength)
				Displayf("extraLen=%d", extraLength);
			stream->Read(comment, commentLength);
			if (commentLength)
				Displayf("cmtLen=%d", commentLength);

			Entries[count].Name = Names + namesUsed;
			Entries[count].Offset = offset + 30 + nameLength - 1;
			Entries[count].Size = size;
			Entries[count].CompressedSize = compressedSize;
			memcpy(Names + namesUsed, entryName, nameLength);
			namesUsed += nameLength;
			count++;
		}
		Displayf("%s: %d files in central directory (%d bytes + %d(%d) string heap).",
			name, count, count * sizeof(zipEntry), namesUsed, namesSize);
		qsort(Entries, EntryCount, sizeof(zipEntry), CompareEntries);
	}
	if (!packed)
		Names = PackNames(Entries, EntryCount, Names, 0);
	CurrentOffset = 0;
	return true;
}

// 0x005FD8E0
zipEntry *zipFile::Locate(const char *name)
{
	zipEntry key;
	if (s_8to6CompressNameHeap) {
		if (s_PrefixCompressNameHeap)
			return (zipEntry *)bsearch(name, Entries, EntryCount, sizeof(zipEntry), CompareNameToEntry);
		char packed[256];
		key.Name = packed;
		PackName(packed, name);
		return (zipEntry *)bsearch(&key, Entries, EntryCount, sizeof(zipEntry), ComparePackedEntries);
	}
	key.Name = (char *)name;
	return (zipEntry *)bsearch(&key, Entries, EntryCount, sizeof(zipEntry), CompareEntries);
}

// 0x005FD9A0
int zipFile::Open(const char *name)
{
	zipEntry *entry = Locate(name);
	if (!entry)
		return -1;

	for (int i = 0; i < MaxHandles; i++) {
		if (!Handles[i].Entry)
			break;
	}
	if (i == MaxHandles)
		return -1;

	Handles[i].File = this;
	Handles[i].Entry = entry;
	Handles[i].Offset = Handles[i].RawOffset = 0;
	if (entry->Size != entry->CompressedSize) {
		Handles[i].Inflater.next_in = 0;
		Handles[i].Inflater.avail_in = 0;
		if (inflateInit2(&Handles[i].Inflater, -MAX_WBITS) != Z_OK) {
			Errorf("zipFile::Open(%s) - inflateInit failed.", name);
			return -1;
		}
	}
	if (sm_LogOpen) {
		char path[256];
		FUN_006149c0(path, name);
		Displayf("::OPEN::(%s)", path);
	}
	return i;
}

// 0x005FDB00
int zipFile::zipOpen(const char *name, bool readOnly)
{
	if (readOnly) {
		for (zipFile *file = sm_First; file; file = file->Next) {
			int handle = file->Open(name);
			if (handle != -1)
				return handle;
		}
	} else {
		Errorf("zipFile::zipOpen: This shouldn't happen.");
	}
	return -1;
}

// 0x005FDB50
bool zipFile::zipPaging(const char *name, corePagingInfo *info, int *handle)
{
	for (zipFile *file = sm_First; file; file = file->Next) {
		zipEntry *entry = file->Locate(name);
		if (entry) {
			if (entry->Offset & (SectorSize - 1)) {
				Errorf("zipFile::zipPaging(%s) - file not on 2k boundary", name);
				return false;
			}
			if (handle) {
				*info = *entry;
				info->Offset >>= SectorShift;
				*handle = (int)file->PagingHandle;
				if (sm_LogOpen) {
					char path[256];
					FUN_006149c0(path, name);
					Displayf("::OPEN::(%s)", path);
				}
				return true;
			}
		}
	}
	return false;
}

// With install, every stream opened from now on looks in the archives. methods is what the archive itself is read with.
// 0x005FDC20
bool zipFile::Init(const char *name, coreFileMethods *methods, bool install)
{
	if (!PreviousMethods && install) {
		PreviousMethods = CurrentFileMethods;
		CurrentFileMethods = &sm_ZipMethods;
	}
	Methods = methods ? methods : PreviousMethods;
	Stream *stream = Stream::Open(name, Methods, true);
	if (stream) {
		bool result = ReadDirectory(name, stream);
		if (result) {
			stream->Close();
			FileHandle = Methods->Open(name, true);
			PagingHandle = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING,
				FILE_ATTRIBUTE_NORMAL | FILE_FLAG_NO_BUFFERING | FILE_FLAG_OVERLAPPED, 0);
			return result;
		}
	}
	return false;
}

// 0x005FDCC0
bool zipFile::Init(const char *name, char *data, int size)
{
	Stream *stream = Stream::OpenMemory(name, data, size, false);
	bool result = ReadDirectory(name, stream);
	if (result)
		FileHandle = (int)data;
	stream->Close();
	return result;
}

// 0x005FDD10
bool zipFile::Init(const char *name)
{
	return Init(name, 0, true);
}

// 0x005FDD30
bool zipFile::InitStandard(const char *name)
{
	return Init(name, &coreFileStandard, false);
}
