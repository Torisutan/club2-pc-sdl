// The file name is ours.
#include "gfx/fvf.h"


// Indexed by the bits of the position. Our name.
static const unsigned char PositionSizes[] = { 0, 0, 12, 0, 16, 0, 16, 0, 20, 0, 24, 0, 28, 0, 32, 0 };	// 0x0067551C

// 0x005FB350
int gfxGetVertexSize(unsigned int fvf)
{
	int size = PositionSizes[fvf & gfxFvfPositionMask];
	if (fvf & gfxFvfNormal)
		size += 12;
	if (fvf & gfxFvfPointSize)
		size += 4;
	if (fvf & gfxFvfColor)
		size += 4;
	if (fvf & gfxFvfSpecular)
		size += 4;
	return size + ((fvf >> gfxFvfTexCountShift & 7) << 3);
}

// 0x005FB390
int gfxGetVertexOffset(unsigned int fvf, unsigned int part)
{
	if (part == gfxFvfPosition)
		return 0;
	int offset = PositionSizes[fvf & gfxFvfPositionMask];
	if (part == gfxFvfNormal)
		return offset;
	if (fvf & gfxFvfNormal)
		offset += 12;
	if (part == gfxFvfPointSize)
		return offset;
	if (fvf & gfxFvfPointSize)
		offset += 4;
	if (part == gfxFvfColor)
		return offset;
	if (fvf & gfxFvfColor)
		offset += 4;
	if (part == gfxFvfSpecular)
		return offset;
	if (fvf & gfxFvfSpecular)
		offset += 4;
	if (part == gfxFvfTex1)
		return offset;
	offset += 8;
	if (part == gfxFvfTex2)
		return offset;
	offset += 8;
	if (part == gfxFvfTex3)
		return offset;
	return offset + 8;
}
