// The file name is in the exe. The names are ours.
#include "gfx/shader.h"
#include "gfx/matlib.h"
#include "gfx/texmovie.h"
#include "gfx/texture.h"
#include "core/new.h"
#include "data/string.h"
#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

// 0x005FC480
gfxShader::gfxShader(const char *)
{
	Texture0 = 0;
	Texture1 = 0;
	Material = 0;
}

// 0x005FC490
gfxShader::~gfxShader()
{
	if (Texture0) {
		gfxReleaseTexture(Texture0);
		gfxTextureMovie::FreeIfClient(&Texture0);
	}
	if (Texture1) {
		gfxReleaseTexture(Texture1);
		gfxTextureMovie::FreeIfClient(&Texture1);
	}
	gfxFreeMaterial(Material);
}

// 0x005FC4E0
gfxShader *gfxShaderLoader::Create(const char *name)
{
#line 50
	return NEW gfxShader(name);
}

// 0x005FC510
void gfxShaderLoader::SetMaterial(gfxShader *shader, gfxMaterial *material)
{
	shader->Material = material;
}

// 0x005FC520
void gfxShaderLoader::SetAttribute(gfxShader *shader, const char *name, const char *value)
{
	if (!strcmp(name, "$tex0")) {
		if (shader->Name0)
			FUN_00614ab0(shader->Name0);
#line 61
		shader->Name0 = FUN_00614a90(value, __FILE__, __LINE__);
	}
	if (!strcmp(name, "$tex1")) {
		if (shader->Name1)
			FUN_00614ab0(shader->Name1);
#line 67
		shader->Name1 = FUN_00614a90(value, __FILE__, __LINE__);
	}
}

// 0x00563260
void gfxShaderLoader::SetVariable(const char *name, const char *value)
{
}

// 0x004069C0
void gfxShaderLoader::ClearVariable(const char *name)
{
}

// 0x005A3E30
int gfxShaderLoader::GetDrawOrder(gfxShader *shader)
{
	return 0;
}

// 0x005FC5B0
void gfxShaderLoader::LoadTextures(gfxShader *shader)
{
	const char *name = shader->Name0;
	if (name) {
		gfxGetTextureMovie(&shader->Texture0, name, true, false, false);
		FUN_00614ab0(name);
	}
	name = shader->Name1;
	if (name) {
		gfxGetTextureMovie(&shader->Texture1, name, true, false, false);
		FUN_00614ab0(name);
	}
}
