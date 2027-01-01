// LoadColors (0x004552B0) and GetTexture (0x004563E0) are in docs/wip/mcui_asyncio.c. The functions of the set of textures have no tags, because match.py cannot
// find templates. Their bytes were compared by hand: 0x004557D0 to 0x00455850, 0x00455D00 to 0x00455E90, 0x00456190, 0x00456220, 0x00456380, 0x004565E0, 0x004566D0,
// 0x00456A30, 0x00456C10 and 0x00456CD0.
#include "mcui/asyncio.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/resource.h"
#include "data/shiplist.h"
#include "data/timer.h"
#include "gfx/fvf.h"
#include "gfx/model.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "mcgame/mcdata.h"
#include "mcgame/mcresource.h"
#include "zipfile/zipfile.h"


mcUiAsyncIo *mcUiAsyncIo::Instance;

// 0x00455130
mcUiResource::~mcUiResource()
{
	if (Names)
		Names->FUN_00614d90();
}

// 0x00455150
void mcUiResource::Clear()
{
	Requested = false;
	Loaded = false;
	Slot = -1;
}

// 0x00455160
void mcUiResource::FindFiles(const char *name, const char *folder, const coreFileMethods *methods)
{
	char file[100];
	formatf(file, sizeof(file), "%s.rsc", name);
	HasPage = datPager::FindFile(file, Page, methods);
	if (datAssetManager::GetPath()[0])
		formatf(file, sizeof(file), "%s/%s/%s.rnt", datAssetManager::GetPath(), folder, name);
	else
		formatf(file, sizeof(file), "%s/%s.rnt", folder, name);
	Names = FUN_006150e0(file, 0, 0);
}

// 0x00455200
mcVehicleResource::mcVehicleResource(int vehicle)
{
	Vehicle = vehicle;
	ColorCount = 0;
	TextureCount = 0;
	for (int i = 0; i < MaxTextures; i++)
		TextureNames[i][0] = 0;
}

// 0x00455260
void mcVehicleResource::FindFiles(const coreFileMethods *methods)
{
	char name[100];
	formatf(name, sizeof(name), "frontend_%s", CarNames[Vehicle]);
	mcUiResource::FindFiles(name, "resource/vehicle", methods);
}


// 0x004552B0
void mcVehicleResource::LoadColors(bool fromResource)
{
	gfxShader **shaders = Models.Body->Shaders;
	for (int i = 0; i < Models.Body->ShaderCount; i++) {
		gfxTexture *texture = shaders[i]->Texture0;
		if (!texture)
			continue;
		const char *name = 0;
		if (fromResource) {
			int magic;
			name = Names ? Names->FUN_00614f60(texture, &magic) : FUN_00615130(texture, &magic);
		}
		if (!name)
			name = texture->Name;
		if (!name)
			continue;
		unsigned char known;
		bool found = false;
		for (known = 0; known < TextureCount; known++) {
			if (!strcmp(TextureNames[known], name)) {
				found = true;
				break;
			}
		}
		if (!found) {
			unsigned char color;
			for (color = 0; color < MaxColors; color++) {
				char file[256];
				formatf(file, sizeof(file), "%s-%c", name, 'a' + color);
				if (Names) {
					if (Names->FUN_00614e80(file, MAKE_MAGIC('P', 'A', 'L', '0')))
						Textures[TextureCount][color] = gfxLoadPalettizedTexture(file, true, true);
					else
						Textures[TextureCount][color] = 0;
				} else {
					Textures[TextureCount][color] = gfxGetTexture(file, true, true);
				}
				if (!Textures[TextureCount][color])
					break;
				Textures[TextureCount][color]->Unknown00 = TextureCount + 1;
			}
			if (color > 0) {
				OldTextures[TextureCount] = shaders[i]->Texture0;
				formatf(TextureNames[TextureCount], MaxNameLength, "%s", name);
				ColorCount = color;
				if (shaders[i]->Texture0)
					shaders[i]->Texture0 = Textures[TextureCount][0];
				TextureCount++;
			}
		} else {
			shaders[i]->Texture0 = Textures[Textures[known][0]->Unknown00 - 1][0];
		}
	}
}

// 0x004554E0
void mcVehicleResource::SetColor(int color)
{
	if (Models.Body && ColorCount > 0) {
		gfxShader **shaders = Models.Body->Shaders;
		for (int i = 0; i < Models.Body->ShaderCount; i++) {
			gfxTexture *texture = shaders[i]->Texture0;
			if (texture && texture->Unknown00 > 0 && texture->Unknown00 <= TextureCount)
				shaders[i]->Texture0 = Textures[texture->Unknown00 - 1][color];
		}
	}
}

// 0x00455540
void mcVehicleResource::RestoreTextures()
{
	if (Models.Body) {
		gfxShader **shaders = Models.Body->Shaders;
		for (int i = 0; i < Models.Body->ShaderCount; i++) {
			gfxTexture *texture = shaders[i]->Texture0;
			if (texture && texture->Unknown00 > 0 && texture->Unknown00 <= TextureCount)
				shaders[i]->Texture0 = OldTextures[texture->Unknown00 - 1];
		}
	}
}

// 0x00455590
mcTextureResource::mcTextureResource(const char *name)
{
	Texture = 0;
	formatf(Name, sizeof(Name), "%s", name);
}

// 0x004555E0
void mcTextureResource::Load(datResourceHeader *memory, int size)
{
	datResourceNames *names = 0;
	Requested = true;
	if (memory) {
		char name[100];
		formatf(name, sizeof(name), "%s/%s/%s", "resource_x", "fetextures", Name);
		if (GetResourceLoader()->Reload(memory, size, name, 3))
			names = FUN_006150a0(name, memory);
	}
	Texture = gfxGetTexture(Name, true, false);
	if (Texture)
		Loaded = true;
	if (names)
		names->FUN_00614d90();
}

// 0x00455680
void mcTextureResource::ASynchronousLoadingFixUp(datResourceHeader *header)
{
	Requested = true;
	Names->FUN_00614dc0(header);
	Texture = gfxGetTexture(Name, true, false);
	if (Texture)
		Loaded = true;
}

// 0x004556C0
void mcTextureResource::Unload()
{
	gfxReleaseTexture(Texture);
	Texture = 0;
	Clear();
}

// 0x004556E0
void mcTextureResource::FindFiles(const coreFileMethods *methods)
{
	mcUiResource::FindFiles(Name, "resource/fetextures", methods);
}

// 0x00455700
mcUiResourceCache::Slot::Slot()
{
	LastUse = 0;
	Type = EMPTY;
	Memory = 0;
	if (mcUiAsyncIo::Instance->UsesCache())
		Memory = (datResourceHeader *)GetResourceLoader()->FUN_00614ad0(SlotSize);
}

// 0x00455740
mcUiResourceCache::Slot::~Slot()
{
	if (Memory)
		GetResourceLoader()->FUN_00614af0(Memory);
}

// 0x00455760
int mcUiResourceCache::FindSlot()
{
	unsigned __int64 oldest = (unsigned __int64)-1;
	int slot = 0;
	for (int i = 0; i < SlotCount; i++) {
		if (Slots[i].Type == Slot::EMPTY)
			return i;
		if (Slots[i].LastUse < oldest) {
			slot = i;
			oldest = Slots[i].LastUse;
		}
	}
	return slot;
}

// 0x004557A0
void mcUiResourceCache::Use(int slot)
{
	Slots[slot].LastUse = Time++;
}

// 0x004558B0
mcUiResourceCache::mcUiResourceCache()
{
	Time = 0;
}

// 0x00455900
bool mcUiAsyncIo::IsVehicleLoaded(int vehicle)
{
	return Vehicles[vehicle]->Loaded;
}

// 0x00455910
int mcUiAsyncIo::GetColorCount(int vehicle)
{
	if (Vehicles[vehicle])
		return Vehicles[vehicle]->ColorCount ? Vehicles[vehicle]->ColorCount : 1;
	return 0;
}

// 0x00455940
void mcVehicleResource::LoadModel(datResourceHeader *memory, int size)
{
	datResourceNames *names = 0;
	Requested = true;
	const char *vehicle = CarNames[Vehicle];
	char name[100];
	if (memory) {
		formatf(name, sizeof(name), "%s/%s/%s_%s", "resource_x", "vehicle", "frontend", vehicle);
		if (GetResourceLoader()->Reload(memory, size, name, 3))
			names = FUN_006150a0(name, memory);
	}
	formatf(name, sizeof(name), "%s_BODY_UI_H", vehicle);
	Models.Body = gfxGetModel(name, 0, 0x112);
	if (Models.Body) {
		LoadColors(memory != 0);
		formatf(name, sizeof(name), "%s_WHEELS_UI_H", vehicle);
		Models.Wheels = gfxGetModel(name, 0, 0x112);
	}
	if (names)
		names->FUN_00614d90();
	if (Models.Body)
		Loaded = true;
}

// 0x00455A40
void mcVehicleResource::ASynchronousLoadingFixUp(datResourceHeader *header)
{
	Displayf("ASynchronousLoadingFixUp: vehicle asked for: %d: %s, paging destination: %x", Vehicle, CarNames[Vehicle], header);
	Requested = true;
	Names->FUN_00614dc0(header);
	const char *vehicle = CarNames[Vehicle];
	char name[100];
	formatf(name, sizeof(name), "%s_BODY_UI_H", vehicle);
	Models.Body = gfxGetModel(name, 0, 0x112);
	if (Models.Body) {
		LoadColors(true);
		formatf(name, sizeof(name), "%s_WHEELS_UI_H", vehicle);
		Models.Wheels = gfxGetModel(name, 0, 0x112);
	}
	if (Models.Body)
		Loaded = true;
}

// 0x00455AF0
void mcVehicleResource::Unload()
{
	RestoreTextures();
	if (Models.Body) {
		gfxReleaseModel(Models.Body);
		Models.Body = 0;
	}
	if (Models.Wheels) {
		gfxReleaseModel(Models.Wheels);
		Models.Wheels = 0;
	}
	int i;
	for (i = 0; i < MaxTextures; i++) {
		TextureNames[i][0] = 0;
		OldTextures[i] = 0;
	}
	for (i = 0; i < TextureCount; i++) {
		for (int j = 0; j < ColorCount; j++) {
			gfxReleaseTexture(Textures[i][j]);
			Textures[i][j] = 0;
		}
	}
	ColorCount = 0;
	TextureCount = 0;
	Clear();
}

// 0x00455BC0
mcTextureResource::~mcTextureResource()
{
	Unload();
}

// 0x00455BE0
void mcUiResourceCache::Slot::Clear()
{
	switch (Type) {
	case VEHICLE:
		Vehicle->Unload();
		Vehicle = 0;
		break;
	case TEXTURE:
		Texture->Unload();
		Texture = 0;
		break;
	}
	LastUse = 0;
	Type = EMPTY;
}

// 0x00455C20
mcUiResourceCache::~mcUiResourceCache()
{
	for (int i = 0; i < SlotCount; i++)
		Slots[i].Clear();
}

// 0x00455C60
void mcUiResourceCache::SetVehicle(int slot, mcVehicleResource *vehicle)
{
	Slots[slot].Clear();
	Slots[slot].Vehicle = vehicle;
	vehicle->Slot = slot;
	Slots[slot].Type = Slot::VEHICLE;
	Use(slot);
}

// 0x00455CA0
void mcUiResourceCache::SetTexture(int slot, mcTextureResource *texture)
{
	Slots[slot].Clear();
	Slots[slot].Texture = texture;
	texture->Slot = slot;
	Slots[slot].Type = Slot::TEXTURE;
	Use(slot);
}

// 0x00455EF0
void mcUiAsyncIo::Update()
{
	if (Async) {
		datPager::Update();
		if (Reading && ReadMemory && ReadMemory->IsLoaded()) {
			Reading = false;
			switch (ReadType) {
			case READ_VEHICLE:
				Vehicles[ReadVehicle]->ASynchronousLoadingFixUp(ReadMemory);
				ReadVehicle = VehicleCount;
				break;
			case READ_TEXTURE:
				ReadTexture->ASynchronousLoadingFixUp(ReadMemory);
				ReadTexture.Release();
				break;
			default:
				Quitf("mcUiAsyncIo::Update(): unsupported data type: %d", ReadType);
				break;
			}
			ReadMemory = 0;
			ReadType = READ_NONE;
		}
	}
}

// 0x00455F90
mcUiVehicleModels *mcUiAsyncIo::GetVehicle(int vehicle, int color)
{
	if (Vehicles[vehicle]) {
		if (Vehicles[vehicle]->Loaded) {
			Vehicles[vehicle]->SetColor(color);
			if (Cache)
				Cache->Use(Vehicles[vehicle]->Slot);
			return &Vehicles[vehicle]->Models;
		}
		if (!Vehicles[vehicle]->Requested) {
			int slot = Cache->FindSlot();
			if (Async && Reading)
				return 0;
			Displayf("GetVehicle: vehicle asked for: %d: %s, cache slot: %d", vehicle, CarNames[vehicle], slot);
			if (UseCache) {
				mcUiResourceCache::Slot &entry = Cache->Slots[slot];
				if (Async) {
					if (Vehicles[vehicle]->HasPage && Vehicles[vehicle]->Names) {
						Cache->SetVehicle(slot, Vehicles[vehicle]);
						ReadMemory = entry.Memory;
						Displayf("GetVehicle: vehicle asked for: %d: %s, paging destination: %x", vehicle, CarNames[vehicle], ReadMemory);
						ReadMemory = GetResourceLoader()->FUN_00615040(&Vehicles[vehicle]->Page, 3, ReadMemory);
						ReadType = READ_VEHICLE;
						Reading = true;
						ReadVehicle = vehicle;
						Vehicles[vehicle]->Requested = true;
					}
				} else {
					Cache->SetVehicle(slot, Vehicles[vehicle]);
					Vehicles[vehicle]->LoadModel(entry.Memory, mcUiResourceCache::SlotSize);
				}
			} else {
				Cache->SetVehicle(slot, Vehicles[vehicle]);
				Vehicles[vehicle]->LoadModel(0, 0);
			}
		}
	}
	return 0;
}

// 0x00456120
void mcUiAsyncIo::LoadVehicles()
{
	for (int i = 0; i < VehicleCount; i++)
		Vehicles[i]->LoadModel(0, 0);
}

// 0x00456150
mcVehicleResource::~mcVehicleResource()
{
	Unload();
}

// 0x004562C0
void mcUiAsyncIo::InitVehicles()
{
	if (!datArgParser::Get("logresources")) {
		for (int i = 0; i < VehicleCount; i++) {
#line 387
			Vehicles[i] = NEW mcVehicleResource(i);
			if (Async)
				Vehicles[i]->FindFiles(zipFile::GetMethods());
		}
		if (LoadAll)
			LoadVehicles();
	}
}


// 0x004563E0
gfxTexture *mcUiAsyncIo::GetTexture(const char *name)
{
	formatf(Key->Name, mcTextureResource::MaxNameLength, "%s", name);
	TextureSet::iterator found;
	found = Textures.find(Key);
	if (found != Textures.end()) {
		datRef<mcTextureResource> texture = *found;
		if (texture->Loaded) {
			if (Cache)
				Cache->Use(texture->Slot);
			return texture->Texture;
		}
		if (!texture->Requested) {
			int slot = Cache->FindSlot();
			if (Async && Reading)
				return 0;
			if (UseCache) {
				mcUiResourceCache::Slot &entry = Cache->Slots[slot];
				if (Async) {
					if (texture->HasPage && texture->Names) {
						Cache->SetTexture(slot, texture);
						ReadMemory = entry.Memory;
						ReadMemory = GetResourceLoader()->FUN_00615040(&texture->Page, 3, ReadMemory);
						ReadType = READ_TEXTURE;
						Reading = true;
						ReadTexture = texture;
						texture->Requested = true;
					}
				} else {
					Cache->SetTexture(slot, texture);
					texture->Load(entry.Memory, mcUiResourceCache::SlotSize);
				}
			} else {
				texture->Load(0, 0);
				Cache->SetTexture(slot, texture);
			}
			return 0;
		}
	}
	return 0;
}

// 0x004565A0
void mcUiAsyncIo::LoadTextures()
{
	for (TextureSet::iterator i = Textures.begin(); i != Textures.end(); ++i)
		(*i)->Load(0, 0);
}

// 0x00456630
void mcUiAsyncIo::InitTextures()
{
	if (!datArgParser::Get("logresources")) {
		if (Async) {
			for (TextureSet::iterator i = Textures.begin(); i != Textures.end(); ++i)
				(*i)->FindFiles(zipFile::GetMethods());
		}
		if (LoadAll)
			LoadTextures();
	}
}

// 0x00456DF0
void mcUiAsyncIo::AddTexture(const char *name)
{
#line 455
	Textures.insert(NEW mcTextureResource(name));
}

// 0x00456E60
mcUiAsyncIo::~mcUiAsyncIo()
{
	if (Async) {
		datPager::Reset();
		datPager::Shutdown();
	}
	delete Cache;
	delete Archive;
	Instance = 0;
}

// 0x00456F40
mcUiAsyncIo::mcUiAsyncIo() : Cache(0), UseCache(false), Async(false), LoadAll(false), Archive(0), Reading(false), ReadMemory(0),
	ReadType(READ_NONE), ReadVehicle(VehicleCount)
{
	Timer timer;
	Instance = this;
	UseCache = CurrentRace.UseResources && !datArgParser::Get("noferesources");
	if (UseCache) {
		datShiplist::Disabled++;
#line 63
		Archive = NEW zipFile;
		char file[256];
		const char *path;
		if (datArgParser::Get("path", 0, &path)) {
			char last = path[strlen(path)];
			if (last == '/' || last == '\\')
				formatf(file, sizeof(file), "%s%s", path, "ui_asyncx.dat");
			else
				formatf(file, sizeof(file), "%s/%s", path, "ui_asyncx.dat");
		} else {
			formatf(file, sizeof(file), "%s%s", datAssetManager::GetPath(), "ui_asyncx.dat");
		}
		if (!datArgParser::Get("rfs") && Archive->InitStandard(file)) {
			Async = true;
			Displayf("mcUiAsyncIo: Using asynchronous mode");
		} else {
			Displayf("mcUiAsyncIo: Unable to open archive (%s), using synchronous mode", file);
			delete Archive;
			Archive = 0;
		}
		datShiplist::Disabled--;
	} else {
		LoadAll = true;
		Displayf("mcUiAsyncIo: loading all data upfront");
	}
	if (Async)
		datPager::Init();
	Displayf("%.2fms spent in mcUiAsyncIo::mcUiAsyncIo mounting archive", timer.GetMilliseconds());
	if (!LoadAll)
#line 130
		Cache = NEW mcUiResourceCache;
	InitVehicles();
#line 134
	Key = NEW mcTextureResource("");
	Displayf("%.2fms spent in mcUiAsyncIo::mcUiAsyncIo", timer.GetMilliseconds());
}
