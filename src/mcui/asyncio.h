// The file name (asyncio.c), mcUiAsyncIo, its methods Update and GetVehicle and ASynchronousLoadingFixUp are in the exe. mcVehicleResource and
// LoadModel are from mc2hook, mc2hook/mcgame/ui/asyncio.h (MIT). The other names are ours.
#ifndef MCUI_ASYNCIO_H
#define MCUI_ASYNCIO_H

#include "data/pager.h"
#include "data/refcount.h"

#include <set>
#include <string.h>

class datResourceHeader;
class datResourceNames;
class gfxModel;
class gfxTexture;
class zipFile;
struct coreFileMethods;

// Something with a resource file that the menus load when they need it.
class mcUiResource : public datRefCount {
public:
	mcUiResource() : Requested(false), Loaded(false), Slot(-1), HasPage(false), Names(0) {}
	~mcUiResource();

	void Clear();
	void FindFiles(const char *name, const char *folder, const coreFileMethods *methods);

	bool Requested;                      // +0x08
	bool Loaded;                         // +0x09
	int Slot;                            // +0x0C, in the cache
	datPager Page;                       // +0x10, where the file is in the archive
	bool HasPage;                        // +0x20
	datResourceNames *Names;             // +0x24
};

// The models of a car. The body has the driver of a motorcycle too.
struct mcUiVehicleModels {
	mcUiVehicleModels() { Body = 0; Wheels = 0; }

	gfxModel *Body;
	gfxModel *Wheels;
};

// The models of a car, with its textures in all colors.
class mcVehicleResource : public mcUiResource {
public:
	enum { MaxTextures = 8, MaxColors = 5, MaxNameLength = 30 };

	mcVehicleResource(int vehicle);
	~mcVehicleResource();

	void FindFiles(const coreFileMethods *methods);
	void LoadModel(datResourceHeader *memory, int size);
	void ASynchronousLoadingFixUp(datResourceHeader *header);
	void Unload();
	void SetColor(int color);

	int Vehicle;                         // +0x28, an index of CarNames
	mcUiVehicleModels Models;            // +0x2C
	gfxTexture *Textures[MaxTextures][MaxColors];          // +0x34
	gfxTexture *OldTextures[MaxTextures];                  // +0xD4, the ones that the model came with
	char TextureNames[MaxTextures][MaxNameLength];         // +0xF4
	int ColorCount;                      // +0x1E4
	int TextureCount;                    // +0x1E8

private:
	void LoadColors(bool fromResource);
	void RestoreTextures();
};

// A picture.
class mcTextureResource : public mcUiResource {
public:
	enum { MaxNameLength = 30 };

	mcTextureResource(const char *name);
	~mcTextureResource();

	void FindFiles(const coreFileMethods *methods);
	void Load(datResourceHeader *memory, int size);
	void ASynchronousLoadingFixUp(datResourceHeader *header);
	void Unload();

	char Name[MaxNameLength];            // +0x28
	gfxTexture *Texture;                 // +0x48
};

// The few resources that are in memory at the same time.
class mcUiResourceCache {
public:
	enum { SlotCount = 3, SlotSize = 0x5F000 };

	struct Slot {
		enum { EMPTY, VEHICLE, TEXTURE };

		Slot();
		~Slot();

		void Clear();

		unsigned __int64 LastUse;        // +0x00
		int Type;                        // +0x08
		datResourceHeader *Memory;       // +0x0C
		union {                          // +0x10
			mcVehicleResource *Vehicle;
			mcTextureResource *Texture;
		};
	};

	mcUiResourceCache();
	~mcUiResourceCache();

	int FindSlot();                      // an empty one, or the one that was not used for the longest time
	void Use(int slot);
	void SetVehicle(int slot, mcVehicleResource *vehicle);
	void SetTexture(int slot, mcTextureResource *texture);

	Slot Slots[SlotCount];               // +0x00
	unsigned __int64 Time;               // +0x48, counts the uses
};

// Loads the pictures and models of the menus while they are shown.
class mcUiAsyncIo : public datRefCount {
public:
	enum { VehicleCount = 32 };

	mcUiAsyncIo();
	~mcUiAsyncIo();

	void Update();
	mcUiVehicleModels *GetVehicle(int vehicle, int color);	// 0 until it is loaded
	gfxTexture *GetTexture(const char *name);
	bool IsVehicleLoaded(int vehicle);
	int GetColorCount(int vehicle);
	void AddTexture(const char *name);
	void InitTextures();                 // after the last AddTexture

	static mcUiAsyncIo *Instance;

	bool UsesCache() const { return UseCache; }

private:
	struct TextureLess {
		bool operator()(const datRef<mcTextureResource> &a, const datRef<mcTextureResource> &b) const { return strcmp(a->Name, b->Name) < 0; }
	};
	typedef std::set<datRef<mcTextureResource>, TextureLess> TextureSet;

	enum { READ_NONE, READ_VEHICLE, READ_TEXTURE };

	void InitVehicles();
	void LoadVehicles();
	void LoadTextures();

	datRef<mcVehicleResource> Vehicles[VehicleCount];      // +0x08
	TextureSet Textures;                 // +0x88
	mcUiResourceCache *Cache;            // +0x94
	bool UseCache;                       // +0x98
	bool Async;                          // +0x99
	bool LoadAll;                        // +0x9A, at the start
	zipFile *Archive;                    // +0x9C
	bool Reading;                        // +0xA0
	datResourceHeader *ReadMemory;       // +0xA4
	int ReadType;                        // +0xA8
	int ReadVehicle;                     // +0xAC
	datRef<mcTextureResource> ReadTexture;                 // +0xB0
	datRef<mcTextureResource> Key;       // +0xB4, to look for a texture
};

#endif
