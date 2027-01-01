// Names: datAssetManager in OpenMM2, code/midtown2/data7/datassetmanager.h (GPL-3.0), and the Midtown Madness 2 linker map.
// It was a set of static functions there. Here it is an abstract class, and these have our names: PushFolder, PopFolder,
// IsRelative, AddExtension and the three subclasses.
#ifndef DATA_ASSET_H
#define DATA_ASSET_H

class Stream;

// Finds the files of the game. A file has a folder, a name and an extension; the subclass decides where that is on disk.
class datAssetManager {
public:
	enum { MaxPath = 256 };

	datAssetManager();
	virtual ~datAssetManager();

	virtual void FullPath(char *path, int size, const char *name, const char *extension) = 0;
	virtual void PushFolder(const char *folder) = 0;
	virtual void PopFolder() = 0;
	virtual int Unknown10(int, int) { return 0; }
	virtual void Unknown14(int) {}
	virtual const char *FUN_006137a0(int);
	virtual Stream *Open(const char *name, const char *extension, bool binary, bool readOnly);
	virtual Stream *Create(const char *name, const char *extension, bool binary);
	virtual bool IsRelative(const char *path);
	virtual void AddExtension(char *path, const char *name, const char *extension);

	Stream *Open(const char *dir, const char *name, const char *extension, bool binary, bool readOnly);
	Stream *Create(const char *dir, const char *name, const char *extension, bool binary);
	void FullPath(char *path, int size, const char *dir, const char *name, const char *extension);
	bool Exists(const char *dir, const char *name, const char *extension);
	int EnumFiles(const char *path, void (*callback)(const char *name, bool isFolder, void *data), void *data, bool useCore);

	static void SetPath(const char *path);
	static const char *GetPath() { return sm_Path; }

protected:
	static char sm_Path[MaxPath];
};

// Ignores folders: every file is in one called after its extension.
class datExtensionAssetManager : public datAssetManager {
public:
	virtual void FullPath(char *path, int size, const char *name, const char *extension);
	virtual void PushFolder(const char *folder) {}
	virtual void PopFolder() {}
};

// Ignores folders: every file is directly in the path.
class datFlatAssetManager : public datAssetManager {
public:
	virtual void FullPath(char *path, int size, const char *name, const char *extension);
	virtual void PushFolder(const char *folder) {}
	virtual void PopFolder() {}
};

// Uses the folders. Only the first of several nested calls of PushFolder counts.
class datFolderAssetManager : public datAssetManager {
public:
	datFolderAssetManager();
	virtual void FullPath(char *path, int size, const char *name, const char *extension);
	virtual void PushFolder(const char *folder);
	virtual void PopFolder();

private:
	char Folder[MaxPath];   // +0x004
	int Depth;              // +0x104
};

extern datAssetManager *ASSETP;

#endif
