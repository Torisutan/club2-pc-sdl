// The file name is matlib.c; the names are ours.
#ifndef GFX_MATLIB_H
#define GFX_MATLIB_H

class gfxMaterial;

// Models with the same material share one copy.
extern bool gfxShareMaterials;

// Returns a copy of the material, or an older copy of an equal one.
gfxMaterial *gfxCopyMaterial(const gfxMaterial &material);
// Does nothing to one that is shared.
void gfxFreeMaterial(gfxMaterial *material);

#endif
