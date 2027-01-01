// The names are ours. The formats are those of Direct3D (D3DFVF).
#ifndef GFX_FVF_H
#define GFX_FVF_H

// The size of a vertex.
int gfxGetVertexSize(unsigned int fvf);
// Where a part of the vertex starts. part is D3DFVF_XYZ for the position, D3DFVF_NORMAL, ..., or D3DFVF_TEX1 and up.
int gfxGetVertexOffset(unsigned int fvf, unsigned int part);

#endif
