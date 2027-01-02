// Names: coreFileMethods and corePagingInfo in mc2hook, mc2hook/age/core/file.h (MIT).
#ifndef CORE_FILE_H
#define CORE_FILE_H

// Where a file is on the disc, for code that reads it past the Stream class.
struct corePagingInfo {
	char *Name;                          // +0x00
	unsigned int Offset;                 // +0x04, Paging gives it in sectors of 2048 bytes
	int Size;                            // +0x08
	int CompressedSize;                  // +0x0C, the same as Size when the file is not compressed
};

typedef void (*coreEnumFilesCallback)(const char *name, bool isFolder, void *data);

// Names are in UTF-8. The functions a Stream uses to reach its file: disk, memory, an archive, another computer.
struct coreFileMethods {
	int (*Open)(const char *name, bool readOnly);
	int (*Create)(const char *name);
	int (*Read)(int handle, void *data, int size);
	int (*Write)(int handle, const void *data, int size);
	int (*Seek)(int handle, int offset, int whence);
	int (*Close)(int handle);
	int (*EnumFiles)(const char *path, coreEnumFilesCallback callback, void *data);
	int (*Size)(int handle);
	int (*Flush)(int handle);
	bool (*Paging)(const char *name, corePagingInfo *info, void **handle);
};

// Our names. The second is for a stream that is written.
extern coreFileMethods *CurrentFileMethods;
extern coreFileMethods *CreateFileMethods;

extern coreFileMethods coreFileStandard;	// plain files on disk

// A name for the functions of SDL. The game writes \ or /, and capital letters where the file may have small ones, which only Windows
// understands. Our name.
class coreDiskName {
public:
	coreDiskName(const char *name);
	operator const char *() const { return Name; }

private:
	char Name[512];
};

int coreRawOpenFile(const char *name, bool readOnly);
int coreRawCreateFile(const char *name);
int coreRawReadFile(int handle, void *data, int size);
int coreRawWriteFile(int handle, const void *data, int size);
int coreRawSeekFile(int handle, int offset, int whence);
int coreRawCloseFile(int handle);
int coreRawEnumFiles(const char *path, coreEnumFilesCallback callback, void *data);

// What the functions above use: the disk, or another computer after coreRemoteInstall. Our names.
extern int (*RawOpenFile)(const char *name, bool readOnly);
extern int (*RawCreateFile)(const char *name);
extern int (*RawSeekFile)(int handle, int offset, int whence);
extern int (*RawWriteFile)(int handle, const void *data, int size);
extern int (*RawReadFile)(int handle, void *data, int size);
extern int (*RawCloseFile)(int handle);

#endif
