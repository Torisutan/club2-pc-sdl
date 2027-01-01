// The exe does not hold this file name; it is the one of the Midtown Madness 2 linker map.
#include "data/asset.h"
#include "core/file.h"
#include "data/stream.h"
#include "data/string.h"
#include <string.h>


char datAssetManager::sm_Path[MaxPath];
datAssetManager *ASSETP;

// 0x00613360
datAssetManager::datAssetManager()
{
	ASSETP = this;
}

// 0x00613370
datAssetManager::~datAssetManager()
{
	ASSETP = 0;
}

// 0x00613390
datFolderAssetManager::datFolderAssetManager()
{
	Depth = 0;
}

// 0x006133B0
void datFolderAssetManager::PushFolder(const char *folder)
{
	if (!Depth) {
		if (IsRelative(folder)) {
			strcpy(Folder, sm_Path);
			if (folder && *folder) {
				strcat(Folder, folder);
				strcat(Folder, "\\");
			}
		} else {
			strcpy(Folder, folder);
			strcat(Folder, "\\");
		}
	}
	Depth++;
}

// 0x006134A0
void datFolderAssetManager::PopFolder()
{
	Depth--;
}

// 0x006134B0
static void CopyFolder(char *destination, const char *source, int size)	// our name
{
	FUN_006149f0(destination, source, size);
	if (*destination) {
		int length = strlen(destination);
		for (char *s = destination; *s; s++)
			if (*s == '/')
				*s = '\\';
		if (length && destination[--length] != '\\') {
			destination[++length] = '\\';
			destination[length + 1] = 0;
		}
	}
}

// 0x00613500
void datAssetManager::SetPath(const char *path)
{
	CopyFolder(sm_Path, path, sizeof(sm_Path));
}

// 0x00613520
bool datAssetManager::IsRelative(const char *path)
{
	if (!path || !path[0])
		return true;
	return path[0] != '\\' && path[0] != '/' && path[1] != ':';
}

// 0x00613550
void datAssetManager::AddExtension(char *path, const char *name, const char *extension)
{
	strcat(path, name);
	if (!strrchr(name, '.') || (*extension && _stricmp(strrchr(name, '.') + 1, extension))) {
		strcat(path, ".");
		strcat(path, extension);
	}
}

// 0x00613600
void datExtensionAssetManager::FullPath(char *path, int size, const char *name, const char *extension)
{
	if (IsRelative(name)) {
		strcpy(path, sm_Path);
		strcat(path, extension);
		strcat(path, "\\");
	} else {
		*path = 0;
	}
	AddExtension(path, name, extension);
}

// 0x00613690
void datFlatAssetManager::FullPath(char *path, int size, const char *name, const char *extension)
{
	if (IsRelative(name))
		strcpy(path, sm_Path);
	else
		*path = 0;
	AddExtension(path, name, extension);
}

// 0x006136F0
void datFolderAssetManager::FullPath(char *path, int size, const char *name, const char *extension)
{
	if (IsRelative(name))
		strcpy(path, Depth ? Folder : sm_Path);
	else
		*path = 0;
	AddExtension(path, name, extension);
}

// 0x00613760
void datAssetManager::FullPath(char *path, int size, const char *dir, const char *name, const char *extension)
{
	PushFolder(dir);
	FullPath(path, size, name, extension);
	PopFolder();
}

// 0x006137A0
const char *datAssetManager::FUN_006137a0(int)
{
	return "";
}

// 0x006137B0
Stream *datAssetManager::Open(const char *name, const char *extension, bool binary, bool readOnly)
{
	char path[MaxPath];
	FullPath(path, sizeof(path), name, extension);
	return Stream::Open(path, readOnly);
}

// 0x006137F0
Stream *datAssetManager::Open(const char *dir, const char *name, const char *extension, bool binary, bool readOnly)
{
	PushFolder(dir);
	Stream *stream = Open(name, extension, binary, readOnly);
	PopFolder();
	return stream;
}

// 0x00613830
Stream *datAssetManager::Create(const char *name, const char *extension, bool binary)
{
	char path[MaxPath];
	FullPath(path, sizeof(path), name, extension);
	return Stream::Create(path);
}

// 0x00613870
Stream *datAssetManager::Create(const char *dir, const char *name, const char *extension, bool binary)
{
	PushFolder(dir);
	Stream *stream = Create(name, extension, binary);
	PopFolder();
	return stream;
}

// 0x006138B0
bool datAssetManager::Exists(const char *dir, const char *name, const char *extension)
{
	Stream *stream = Open(dir, name, extension, true, true);
	if (stream) {
		stream->Close();
		return true;
	}
	return false;
}

// 0x006138E0
int datAssetManager::EnumFiles(const char *path, void (*callback)(const char *, bool, void *), void *data, bool useCore)
{
	char fullPath[MaxPath];
	if (!strchr(path, '/') && !strchr(path, '\\') && path[1] != ':')
		strcpy(fullPath, sm_Path);
	else
		fullPath[0] = 0;
	strcat(fullPath, path);
	if (!useCore)
		return CurrentFileMethods->EnumFiles(fullPath, callback, data);
	return coreRawEnumFiles(fullPath, callback, data);
}
