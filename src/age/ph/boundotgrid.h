// The file name is boundotgrid.cpp; the class name is in its style, the other names are ours, except CellDim, MinX, MaxX, MinZ and MaxZ,
// which the format of the files gives.
#ifndef PH_BOUNDOTGRID_H
#define PH_BOUNDOTGRID_H

#include "ph/bound.h"
#include "ph/boundoctree.h"

// A grid of octrees: the ground of a city.
class phBoundOTGrid : public phBound {
public:
	enum { GRID = 11 };

	phBoundOTGrid();
	phBoundOTGrid(datResource &resource);
	virtual ~phBoundOTGrid();

	virtual phMaterial *GetMaterialByIndex(int index) const;
	virtual phMaterial *GetMaterial(int index, int part) const;
	virtual int GetMaterialIndex(int index, int part) const;
	virtual phMaterial *GetPartMaterial(int part) const;
	virtual bool IsPolygonal(int part) const;
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;
	virtual int FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const { return 0; }	// not inlined at 0x004CE3F0
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;                   // 0x005A5360
	virtual bool TestSegments(phSegmentGroup &group) const;	// 0x005A4FB0
	virtual bool TestImpactSphere(phImpact *impact);	// 0x005A4750
	virtual bool TestImpactHotdog(phImpact *impact);	// 0x005A4930
	virtual bool TestImpactBox(phImpact *impact) { return TestImpactGeometry(impact); }
	virtual bool TestImpactGeometry(phImpact *impact);	// 0x005A4B10
	virtual bool LoadBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);
	virtual void CalculateExtents();
	virtual void Create(float cellDim, int minX, int maxX, int minZ, int maxZ);
	virtual void Delete();

	phBound *GetBound(int x, int z) const;
	phBoundPolygonal *GetOctree(int index) const;

	// Where the octree of a cell is in the array. -1 outside of the grid.
	int GetCellIndex(int x, int z) const { return (z - MinZ) * Width - MinX + x; }
	// The same for a cell that is counted from the first one. Our name.
	int GetLocalIndex(int x, int z) const
	{
		if (x >= 0 && x < Width && z >= 0 && z < Depth)
			return z * Width + x;
		return -1;
	}
	int GetIndex(const Vector3 &position) const;
	int GetFirstIndex(const Vector3 &start, const Vector3 &direction) const;
	int GetNextIndex(int index, const Vector3 &start, const Vector3 &direction) const;	// along the segment, 0x005A4D00

	bool LoadASCIIGrid(datBaseTokenizer &tokenizer);
	bool LoadBinaryGrid(datBaseTokenizer &tokenizer);
	bool SaveASCIIGrid(datBaseTokenizer &tokenizer);
	bool SaveBinaryGrid(datBaseTokenizer &tokenizer);
	bool SaveASCIIOctree(datBaseTokenizer &tokenizer, int index);
	bool SaveBinaryOctree(datBaseTokenizer &tokenizer, int index);

	float CellDim;                       // +0x4C
	float InvCellDim;                    // +0x50
	int MinX;                            // +0x54
	int MaxX;                            // +0x58
	int Width;                           // +0x5C
	int MinZ;                            // +0x60
	int MaxZ;                            // +0x64
	int Depth;                           // +0x68
	phBoundOctree *Octrees;              // +0x6C
	int Unknown70;
};

#endif
