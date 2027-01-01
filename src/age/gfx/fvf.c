// The file name is ours.
#include "gfx/fvf.h"
#include "gfx/d3d9.h"


// Indexed by the bits of D3DFVF_POSITION_MASK. Our name.
static const unsigned char PositionSizes[] = { 0, 0, 12, 0, 16, 0, 16, 0, 20, 0, 24, 0, 28, 0, 32, 0 };	// 0x0067551C

// 0x005FB350
int gfxGetVertexSize(unsigned int fvf)
{
	int size = PositionSizes[fvf & 15];
	if (fvf & D3DFVF_NORMAL)
		size += 12;
	if (fvf & D3DFVF_PSIZE)
		size += 4;
	if (fvf & D3DFVF_DIFFUSE)
		size += 4;
	if (fvf & D3DFVF_SPECULAR)
		size += 4;
	return size + ((fvf >> D3DFVF_TEXCOUNT_SHIFT & 7) << 3);
}

// 0x005FB390
int gfxGetVertexOffset(unsigned int fvf, unsigned int part)
{
	if (part == D3DFVF_XYZ)
		return 0;
	int offset = PositionSizes[fvf & 15];
	if (part == D3DFVF_NORMAL)
		return offset;
	if (fvf & D3DFVF_NORMAL)
		offset += 12;
	if (part == D3DFVF_PSIZE)
		return offset;
	if (fvf & D3DFVF_PSIZE)
		offset += 4;
	if (part == D3DFVF_DIFFUSE)
		return offset;
	if (fvf & D3DFVF_DIFFUSE)
		offset += 4;
	if (part == D3DFVF_SPECULAR)
		return offset;
	if (fvf & D3DFVF_SPECULAR)
		offset += 4;
	if (part == D3DFVF_TEX1)
		return offset;
	offset += 8;
	if (part == D3DFVF_TEX2)
		return offset;
	offset += 8;
	if (part == D3DFVF_TEX3)
		return offset;
	return offset + 8;
}
