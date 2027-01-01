// The file name is in the exe. The names are ours.
#include "gfx/matlib.h"
#include "gfx/material.h"
#include "core/new.h"
#include "data/callback.h"


extern datCallbackArray ResetCallbacks;

// #line gives an allocation its original line number, which the exe holds.

struct gfxMaterialBlock {
	enum { Size = 64 };

	gfxMaterialBlock(gfxMaterialBlock *next);

	gfxMaterial Materials[Size];
	gfxMaterialBlock *Next;                              // +0x1100
};

gfxMaterialBlock *FirstBlock;
// Of the first block. The others are full.
int UsedMaterials = gfxMaterialBlock::Size;
bool gfxShareMaterials = true;

// 0x005F1670
static void FreeMaterials()
{
	while (FirstBlock) {
		gfxMaterialBlock *next = FirstBlock->Next;
		delete FirstBlock;
		FirstBlock = next;
	}
	UsedMaterials = gfxMaterialBlock::Size;
}

// 0x005F16B0
void gfxFreeMaterial(gfxMaterial *material)
{
	int used = UsedMaterials;
	for (gfxMaterialBlock *block = FirstBlock; block; block = block->Next) {
		if (material >= block->Materials && material < block->Materials + used)
			return;
		used = gfxMaterialBlock::Size;
	}
	delete material;
}

// 0x005F16F0
inline gfxMaterialBlock::gfxMaterialBlock(gfxMaterialBlock *next)
{
	Next = next;
}

// 0x005F1720
gfxMaterial *gfxCopyMaterial(const gfxMaterial &material)
{
	if (!gfxShareMaterials) {
#line 12
		gfxMaterial *copy = NEW gfxMaterial;
		*copy = material;
		return copy;
	}

	int used = UsedMaterials;
	for (gfxMaterialBlock *block = FirstBlock; block; block = block->Next) {
		for (int i = 0; i < used; i++) {
			const gfxMaterial &other = block->Materials[i];
			if (material.Diffuse.IsEqual(other.Diffuse) && material.Emissive.IsEqual(other.Emissive) &&
				material.Ambient.IsEqual(other.Ambient) && material.Specular.IsEqual(other.Specular) && material.Power == other.Power)
				return &block->Materials[i];
		}
		used = gfxMaterialBlock::Size;
	}

	if (!FirstBlock)
		ResetCallbacks.Add(datCallback(FreeMaterials));
	if (UsedMaterials == gfxMaterialBlock::Size) {
#line 40
		FirstBlock = NEW gfxMaterialBlock(FirstBlock);
		UsedMaterials = 0;
	}
	gfxMaterial *copy = &FirstBlock->Materials[UsedMaterials];
	*copy = material;
	UsedMaterials++;
	return copy;
}
