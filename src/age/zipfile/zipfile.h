// Names: zipFile and zipHandle in OpenMM2, code/midtown2/stream/zipfile.h and ziphandle.h (GPL-3.0), the Midtown Madness 2
// linker map, and mc2hook, mc2hook/age/zipfile/zipfile.h (MIT). Where none of them has a name, a comment says that it is ours.
#ifndef ZIPFILE_ZIPFILE_H
#define ZIPFILE_ZIPFILE_H

#include "core/file.h"
#include "zlib/zlib.h"

class Stream;
class zipFile;

// A file in the archive. Paging hands these out as they are.
typedef corePagingInfo zipEntry;

// An open file.
class zipHandle {
public:
	int Read(void *data, int size);
	int Seek(int offset, int whence);

	zipFile *File;                       // +0x00
	zipEntry *Entry;                     // +0x04, 0 when the handle is free
	unsigned int Offset;                 // +0x08
	unsigned int RawOffset;              // +0x0C, the same in the compressed data
	z_stream Inflater;                   // +0x10
};

// An archive: a zip file, or one of our own with a prepared directory.
class zipFile {
public:
	zipFile();
	~zipFile();

	bool Init(const char *name);
	bool InitStandard(const char *name);                            // our name
	bool Init(const char *name, coreFileMethods *methods, bool install);
	bool Init(const char *name, char *data, int size);              // an archive in memory
	int Open(const char *name);
	int EnumFiles(const char *path, coreEnumFilesCallback callback, void *data);
	zipEntry *Locate(const char *name);

	static void KillAll();
	static void SetLogOpen(bool log, bool);                         // our name
	static coreFileMethods *GetMethods();                           // our name

	static int zipOpen(const char *name, bool readOnly);
	static int zipCreate(const char *name);
	static int zipRead(int handle, void *data, int size);
	static int zipWrite(int handle, const void *data, int size);
	static int zipSeek(int handle, int offset, int whence);
	static int zipClose(int handle);
	static int zipEnumFiles(const char *path, coreEnumFilesCallback callback, void *data);
	static int zipSize(int handle);
	static bool zipPaging(const char *name, corePagingInfo *info, int *handle);

	static int sm_SeekCount;
	static bool sm_LogOpen;
	static float sm_ReadTime;
	static float sm_SeekTime;
	static bool s_8to6CompressNameHeap;
	static bool s_PrefixCompressNameHeap;
	static coreFileMethods sm_ZipMethods;

private:
	friend class zipHandle;

	bool ReadDirectory(const char *name, Stream *stream);           // our name
	int internalSeek(int offset);
	int internalRead(void *data, int size, bool);

	zipFile *Next;                       // +0x00
	int FileHandle;                      // +0x04, or the address of an archive in memory
	void *PagingHandle;                  // +0x08, our name: a second, unbuffered handle for the pager
	char *Names;                         // +0x0C
	zipEntry *Entries;                   // +0x10
	int EntryCount;                      // +0x14
	int CurrentOffset;                   // +0x18
	coreFileMethods *Methods;            // +0x1C, our name: 0 for an archive in memory

	static zipFile *sm_First;
};

#endif
