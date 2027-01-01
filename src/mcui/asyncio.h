// The file name (asyncio.c), mcUiAsyncIo and its method GetVehicle are in the exe. mcVehicleResource and LoadModel are from mc2hook,
// mc2hook/mcgame/ui/asyncio.h (MIT). The other names are ours.
#ifndef MCUI_ASYNCIO_H
#define MCUI_ASYNCIO_H

#include "data/refcount.h"

#include <set>
#include <string.h>

class gfxModel;
class gfxTexture;

// The models of a car. The body has the driver of a motorcycle too.
struct mcUiVehicleModels {
	mcUiVehicleModels() { Body = 0; Wheels = 0; }

	gfxModel *Body;
	gfxModel *Wheels;
};

// The models of a car, with its textures in all colors.
class mcVehicleResource : public datRefCount {
public:
	enum { MaxTextures = 8, MaxColors = 5, MaxNameLength = 30 };

	mcVehicleResource(int vehicle);
	~mcVehicleResource();

	void LoadModel();
	void SetColor(int color);

	int Vehicle;                         // an index of CarNames
	mcUiVehicleModels Models;
	gfxTexture *Textures[MaxTextures][MaxColors];
	gfxTexture *OldTextures[MaxTextures];                  // the ones that the model came with
	char TextureNames[MaxTextures][MaxNameLength];
	int ColorCount;
	int TextureCount;

private:
	void LoadColors();
	void RestoreTextures();
};

// A picture.
class mcTextureResource : public datRefCount {
public:
	enum { MaxNameLength = 30 };

	mcTextureResource(const char *name);
	~mcTextureResource();

	void Load();

	char Name[MaxNameLength];
	gfxTexture *Texture;
};

// The pictures and models of the menus, all loaded at the start.
class mcUiAsyncIo : public datRefCount {
public:
	enum { VehicleCount = 32 };

	mcUiAsyncIo();
	~mcUiAsyncIo();

	mcUiVehicleModels *GetVehicle(int vehicle, int color);	// 0 if it has none
	gfxTexture *GetTexture(const char *name);
	bool IsVehicleLoaded(int vehicle);
	int GetColorCount(int vehicle);
	void AddTexture(const char *name);
	void InitTextures();                 // after the last AddTexture

	static mcUiAsyncIo *Instance;

private:
	struct TextureLess {
		bool operator()(const datRef<mcTextureResource> &a, const datRef<mcTextureResource> &b) const { return strcmp(a->Name, b->Name) < 0; }
	};
	typedef std::set<datRef<mcTextureResource>, TextureLess> TextureSet;

	datRef<mcVehicleResource> Vehicles[VehicleCount];
	TextureSet Textures;
	datRef<mcTextureResource> Key;       // to look for a texture
};

#endif
