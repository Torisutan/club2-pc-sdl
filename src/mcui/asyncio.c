#include "mcui/asyncio.h"
#include "core/new.h"
#include "core/output.h"
#include "data/timer.h"
#include "gfx/fvf.h"
#include "gfx/model.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "mcgame/mcdata.h"


mcUiAsyncIo *mcUiAsyncIo::Instance;

// 0x00455200
mcVehicleResource::mcVehicleResource(int vehicle)
{
	Vehicle = vehicle;
	ColorCount = 0;
	TextureCount = 0;
	for (int i = 0; i < MaxTextures; i++)
		TextureNames[i][0] = 0;
}

// 0x004552B0
void mcVehicleResource::LoadColors()
{
	gfxShader **shaders = Models.Body->Shaders;
	for (int i = 0; i < Models.Body->ShaderCount; i++) {
		gfxTexture *texture = shaders[i]->Texture0;
		if (!texture)
			continue;
		const char *name = texture->Name;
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
				Textures[TextureCount][color] = gfxGetTexture(file, true, true);
				if (!Textures[TextureCount][color])
					break;
				Textures[TextureCount][color]->PaintIndex = TextureCount + 1;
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
			shaders[i]->Texture0 = Textures[Textures[known][0]->PaintIndex - 1][0];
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
			if (texture && texture->PaintIndex > 0 && texture->PaintIndex <= TextureCount)
				shaders[i]->Texture0 = Textures[texture->PaintIndex - 1][color];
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
			if (texture && texture->PaintIndex > 0 && texture->PaintIndex <= TextureCount)
				shaders[i]->Texture0 = OldTextures[texture->PaintIndex - 1];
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
void mcTextureResource::Load()
{
	Texture = gfxGetTexture(Name, true, false);
}

// 0x00455900
bool mcUiAsyncIo::IsVehicleLoaded(int vehicle)
{
	return Vehicles[vehicle]->Models.Body != 0;
}

// 0x00455910
int mcUiAsyncIo::GetColorCount(int vehicle)
{
	return Vehicles[vehicle]->ColorCount ? Vehicles[vehicle]->ColorCount : 1;
}

// 0x00455940
void mcVehicleResource::LoadModel()
{
	const char *vehicle = CarNames[Vehicle];
	char name[100];
	formatf(name, sizeof(name), "%s_BODY_UI_H", vehicle);
	Models.Body = gfxGetModel(name, 0, 0x112);
	if (Models.Body) {
		LoadColors();
		formatf(name, sizeof(name), "%s_WHEELS_UI_H", vehicle);
		Models.Wheels = gfxGetModel(name, 0, 0x112);
	}
}

// 0x00456150
mcVehicleResource::~mcVehicleResource()
{
	RestoreTextures();
	if (Models.Body)
		gfxReleaseModel(Models.Body);
	if (Models.Wheels)
		gfxReleaseModel(Models.Wheels);
	for (int i = 0; i < TextureCount; i++)
		for (int j = 0; j < ColorCount; j++)
			gfxReleaseTexture(Textures[i][j]);
}

// 0x00455BC0
mcTextureResource::~mcTextureResource()
{
	gfxReleaseTexture(Texture);
}

// 0x00455F90
mcUiVehicleModels *mcUiAsyncIo::GetVehicle(int vehicle, int color)
{
	if (!Vehicles[vehicle]->Models.Body)
		return 0;
	Vehicles[vehicle]->SetColor(color);
	return &Vehicles[vehicle]->Models;
}

// 0x004563E0
gfxTexture *mcUiAsyncIo::GetTexture(const char *name)
{
	formatf(Key->Name, mcTextureResource::MaxNameLength, "%s", name);
	TextureSet::iterator found = Textures.find(Key);
	return found != Textures.end() ? (*found)->Texture : 0;
}

// 0x00456630
void mcUiAsyncIo::InitTextures()
{
	for (TextureSet::iterator i = Textures.begin(); i != Textures.end(); ++i)
		(*i)->Load();
}

// 0x00456DF0
void mcUiAsyncIo::AddTexture(const char *name)
{
	Textures.insert(NEW mcTextureResource(name));
}

// 0x00456E60
mcUiAsyncIo::~mcUiAsyncIo()
{
	Instance = 0;
}

// 0x00456F40
mcUiAsyncIo::mcUiAsyncIo()
{
	Timer timer;
	Instance = this;
	int i;
	for (i = 0; i < VehicleCount; i++)
		Vehicles[i] = NEW mcVehicleResource(i);
	for (i = 0; i < VehicleCount; i++)
		Vehicles[i]->LoadModel();
	Key = NEW mcTextureResource("");
	Displayf("%.2fms spent in mcUiAsyncIo::mcUiAsyncIo", timer.GetMilliseconds());
}
