// Names: Midtown Madness 2 linker map (file.obj). The functions of the disk behind them have our names.
#include "core/file.h"
#include "core/output.h"
#include <string.h>
#include <windows.h>


coreFileMethods coreFileStandard = {
	coreRawOpenFile, coreRawCreateFile, coreRawReadFile, coreRawWriteFile, coreRawSeekFile, coreRawCloseFile, coreRawEnumFiles, 0, 0, 0
};

// 0x00618790
static int DiskOpenFile(const char *name, bool readOnly)
{
	if (readOnly)
		return (int)CreateFile(name, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
	else
		return (int)CreateFile(name, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
}

// 0x006187D0
static int DiskCreateFile(const char *name)
{
	return (int)CreateFile(name, GENERIC_READ | GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
}

// 0x006187F0
static int DiskSeekFile(int handle, int offset, int whence)
{
	return SetFilePointer((HANDLE)handle, offset, 0, whence);
}

// 0x00618810
static int DiskWriteFile(int handle, const void *data, int size)
{
	DWORD written;
	return WriteFile((HANDLE)handle, data, size, &written, 0) ? written : -1;
}

// 0x00618840
static int DiskReadFile(int handle, void *data, int size)
{
	DWORD read;
	while (!ReadFile((HANDLE)handle, data, size, &read, 0))
		Errorf("ReadFile returned %d, retrying", GetLastError());
	return read;
}

// 0x006188A0
static int DiskCloseFile(int handle)
{
	return CloseHandle((HANDLE)handle) ? 0 : -1;
}

// 0x006188C0
int coreRawEnumFiles(const char *path, coreEnumFilesCallback callback, void *data)
{
	int count = 0;
	char pattern[256];
	strcpy(pattern, path);
	strcat(pattern, "\\*");
	WIN32_FIND_DATA find;
	HANDLE handle = FindFirstFile(pattern, &find);
	if (handle != INVALID_HANDLE_VALUE) {
		do {
			count++;
			if (callback)
				callback(find.cFileName, (find.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0, data);
		} while (FindNextFile(handle, &find));
		FindClose(handle);
	}
	return count;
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
