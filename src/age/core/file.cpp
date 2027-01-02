// Names: Midtown Madness 2 linker map (file.obj). The functions of the disk behind them have our names.
#include "core/file.h"
#include "core/output.h"
#include <SDL3/SDL.h>
#include <string.h>


coreFileMethods coreFileStandard = {
	coreRawOpenFile, coreRawCreateFile, coreRawReadFile, coreRawWriteFile, coreRawSeekFile, coreRawCloseFile, coreRawEnumFiles, 0, 0, 0
};

#ifndef _WIN32
struct FindNameData {
	char *Name;
	int Length;
};

static SDL_EnumerationResult SDLCALL FindName(void *data, const char *folder, const char *name)
{
	FindNameData &wanted = *(FindNameData *)data;
	if ((int)strlen(name) != wanted.Length || SDL_strncasecmp(name, wanted.Name, wanted.Length))
		return SDL_ENUM_CONTINUE;
	memcpy(wanted.Name, name, wanted.Length);
	return SDL_ENUM_SUCCESS;
}
#endif

coreDiskName::coreDiskName(const char *name)
{
	SDL_strlcpy(Name, name, sizeof(Name));
#ifndef _WIN32
	for (char *c = Name; *c; c++) {
		if (*c == '\\')
			*c = '/';
	}
	if (SDL_GetPathInfo(Name, 0))
		return;
	// Folder by folder; what is not there stays as it is, as the name of a new file.
	for (char *part = Name; *part;) {
		char *end = part + strcspn(part, "/");
		char slash = *end;
		*end = 0;
		if (end > part && !SDL_GetPathInfo(Name, 0)) {
			char folder[sizeof(Name)];
			FindNameData wanted = { part, (int)(end - part) };
			SDL_snprintf(folder, sizeof(folder), "%.*s", part > Name ? (int)(part - Name) : 2, part > Name ? Name : "./");
			SDL_EnumerateDirectory(folder, FindName, &wanted);
		}
		*end = slash;
		part = slash ? end + 1 : end;
	}
#endif
}

// The files that are open. A handle is an index.
enum { MaxFiles = 64 };
static SDL_IOStream *Files[MaxFiles];

static int AddFile(const char *name, const char *mode)
{
	for (int i = 0; i < MaxFiles; i++) {
		if (!Files[i]) {
			Files[i] = SDL_IOFromFile(coreDiskName(name), mode);
			return Files[i] ? i : -1;
		}
	}
	Errorf("Out of file handles.");
	return -1;
}

// 0x00618790
static int DiskOpenFile(const char *name, bool readOnly)
{
	return AddFile(name, readOnly ? "rb" : "r+b");
}

// 0x006187D0
static int DiskCreateFile(const char *name)
{
	return AddFile(name, "w+b");
}

// 0x006187F0
static int DiskSeekFile(int handle, int offset, int whence)
{
	return (int)SDL_SeekIO(Files[handle], offset, (SDL_IOWhence)whence);
}

// 0x00618810
static int DiskWriteFile(int handle, const void *data, int size)
{
	return (int)SDL_WriteIO(Files[handle], data, size) == size ? size : -1;
}

// 0x00618840
static int DiskReadFile(int handle, void *data, int size)
{
	int read = (int)SDL_ReadIO(Files[handle], data, size);
	if (read < size && SDL_GetIOStatus(Files[handle]) == SDL_IO_STATUS_ERROR) {
		Errorf("Cannot read: %s", SDL_GetError());
		return -1;
	}
	return read;
}

// 0x006188A0
static int DiskCloseFile(int handle)
{
	bool closed = SDL_CloseIO(Files[handle]);
	Files[handle] = 0;
	return closed ? 0 : -1;
}

struct EnumFilesData {
	coreEnumFilesCallback Callback;
	void *Data;
	int Count;
};

static SDL_EnumerationResult SDLCALL EnumFile(void *data, const char *folder, const char *name)
{
	EnumFilesData &files = *(EnumFilesData *)data;
	char path[512];
	SDL_PathInfo info;
	SDL_snprintf(path, sizeof(path), "%s%s", folder, name);
	files.Count++;
	if (files.Callback && SDL_GetPathInfo(path, &info))
		files.Callback(name, info.type == SDL_PATHTYPE_DIRECTORY, files.Data);
	return SDL_ENUM_CONTINUE;
}

// 0x006188C0
int coreRawEnumFiles(const char *path, coreEnumFilesCallback callback, void *data)
{
	EnumFilesData files = { callback, data, 0 };
	SDL_EnumerateDirectory(coreDiskName(path), EnumFile, &files);
	return files.Count;
}

// coreRemoteInstall changes these to reach the files of another computer.
int (*RawOpenFile)(const char *name, bool readOnly) = DiskOpenFile;
int (*RawCreateFile)(const char *name) = DiskCreateFile;
int (*RawSeekFile)(int handle, int offset, int whence) = DiskSeekFile;
int (*RawWriteFile)(int handle, const void *data, int size) = DiskWriteFile;
int (*RawReadFile)(int handle, void *data, int size) = DiskReadFile;
int (*RawCloseFile)(int handle) = DiskCloseFile;

// 0x00618980
int coreRawOpenFile(const char *name, bool readOnly)
{
	return RawOpenFile(name, readOnly);
}

// 0x00618990
int coreRawCreateFile(const char *name)
{
	return RawCreateFile(name);
}

// 0x006189A0
int coreRawSeekFile(int handle, int offset, int whence)
{
	return RawSeekFile(handle, offset, whence);
}

// 0x006189B0
int coreRawWriteFile(int handle, const void *data, int size)
{
	return RawWriteFile(handle, data, size);
}

// 0x006189C0
int coreRawReadFile(int handle, void *data, int size)
{
	return RawReadFile(handle, data, size);
}

// 0x006189D0
int coreRawCloseFile(int handle)
{
	return RawCloseFile(handle);
}
