// What the vertices of a model have. The names are ours, the values are those of Direct3D and are in the files of the models.
#ifndef GFX_FVF_H
#define GFX_FVF_H

enum {
	gfxFvfPosition = 2,
	gfxFvfBlend1 = 6,                                    // a position, the numbers of the bones and their weights
	gfxFvfBlend2 = 8,
	gfxFvfBlend3 = 10,
	gfxFvfPositionMask = 15,
	gfxFvfBlendBytes = 0x1000,
	gfxFvfNormal = 0x10,
	gfxFvfPointSize = 0x20,
	gfxFvfColor = 0x40,
	gfxFvfSpecular = 0x80,
	gfxFvfTex1 = 0x100,                                  // how many texture coordinates, and the place of each
	gfxFvfTex2 = 0x200,
	gfxFvfTex3 = 0x300,
	gfxFvfTexCountShift = 8
};

// The size of a vertex.
int gfxGetVertexSize(unsigned int fvf);
// Where a part of the vertex starts. part is one of the above.
int gfxGetVertexOffset(unsigned int fvf, unsigned int part);

#endif
