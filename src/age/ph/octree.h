// The trees that sort the polygons of a bound, and the memory that all of them share while they are searched. The file names
// octreecell.cpp and quadtreecell.cpp are in the exe, the names are ours.
#ifndef PH_OCTREE_H
#define PH_OCTREE_H

#include "vector/matrix34.h"

class datBaseTokenizer;
class phBoundGeometry;
template <class Cell> class phPolytree;	// ph/polytree.h

// Both files of cells have a global one of these that nothing uses. The names are ours, the type of the elements is not known.
template <class T> class phPolytreeArray {
public:
	phPolytreeArray();
	~phPolytreeArray();

	void Clear();

private:
	int Size;                            // +0x00
	int Count;                           // +0x04
	T *Data;                             // +0x08
	int Unknown0C;
	int Unknown10;
};

// 0x0059C840
template <class T> void phPolytreeArray<T>::Clear()
{
	if (Size > 0)
		delete[] Data;
	Count = 0;
	Size = 0;
	Unknown0C = 0;
	Unknown10 = 0;
}

// 0x0059D3A0
template <class T> phPolytreeArray<T>::phPolytreeArray()
{
	Size = 0;
	Clear();
}

// 0x0059F4E0
template <class T> phPolytreeArray<T>::~phPolytreeArray()
{
	Clear();
}

// One bit for each polygon, edge or vertex that a search has already found.
void ClearBits(unsigned char *bits, int numBits);
inline bool TestAndSetBit(unsigned char *bits, int index)
{
	unsigned char bit = (unsigned char)(1 << (index & 7));
	bool wasSet = (bits[index >> 3] & bit) != 0;
	bits[index >> 3] |= bit;
	return wasSet;
}

// 1 if the value is negative. Reads the bits of the float.
inline int GetSignBit(const float &value) { return *(unsigned int *)&value >> 31; }

// 0x0059C7D0
inline bool IsPointInBox(const Vector3 &point, const Vector3 &min, const Vector3 &max)
{
	return point.x <= max.x && point.x >= min.x && point.y <= max.y && point.y >= min.y && point.z <= max.z && point.z >= min.z;
}

// A cell of an octree. It is one word: a pointer to its eight children, or, with the highest bit set, the number of its polygons and
// where they start in the table of polygon numbers. Cells inside others are freed with them.
class phOctreeCell {
public:
	phOctreeCell();
	~phOctreeCell();

	bool IsParent() const { return !IsLeaf; }
	int GetNumPolys() const { return NumPolys & ~LeafBit; }
	int GetFirstPoly() const { return FirstPoly & ~LeafBit; }
	void SetNumPolys(int numPolys) { NumPolys = (unsigned short)numPolys; IsLeaf = 1; }
	void SetFirstPoly(int firstPoly) { FirstPoly = (unsigned short)firstPoly; IsLeaf = 1; }

	void GetChildBox(int child, Vector3 &childMin, Vector3 &childMax, const Vector3 &min, const Vector3 &max, const Vector3 &center) const;
	Vector3 GetCenter(const Vector3 &min, const Vector3 &max) const;
	void GetChildren(phOctreeCell **children) const;
	void GetChildren(phOctreeCell **children);
	void Split();
	void SaveASCII(datBaseTokenizer &tokenizer) const;
	int LoadASCII(datBaseTokenizer &tokenizer, int numCells);
	int CountCells() const;
	phOctreeCell *FindCell(const Vector3 &point);
	// The next cell on the way of a ray. It starts at the end of the last cell, moved by half of cellSize into the next one.
	phOctreeCell *FindNextCell(const Vector3 &start, const Vector3 &direction, const Vector3 &inverse, float cellSize, const Vector3 &min,
		const Vector3 &max);
	void CollectPolys(bool useBox) const;	// in the sphere, and in the oriented box if that is used too
	void CollectEdges(int numEdges) const;
	void CollectEdgesAndVerts(int numEdges, int numVerts) const;

	static void CreateBuffers(int maxPolys, int maxEdges, int maxVerts);
	static void FreeBuffers();
	static bool HasBuffers() { return Allocated; }

	static int DefaultMaxHeight;         // 8, 0x00674110
	static int DefaultMaxPerCell;        // 15
	static float DefaultMaxDuplication;  // 3

	friend class phPolytree<phOctreeCell>;

private:
	enum { LeafBit = 0x8000, MaxLevels = 20 };

	phOctreeCell *GetFirstChild() const { return (phOctreeCell *)(HalfChildren << 1); }
	void SetFirstChild(phOctreeCell *child) { HalfChildren = (unsigned int)child >> 1; }

	union {
		unsigned int HalfChildren;       // half of the address, which leaves the highest bit free wherever the heap is
		struct {
			unsigned short NumPolys;
			unsigned short FirstPoly;
		};
		struct {
			unsigned int : 31;
			unsigned int IsLeaf : 1;
		};
	};

	static phOctreeCell *CurrentCell;
	static bool Allocated;
	static const phBoundGeometry *CurrentBound;
	static int CurrentBox;               // which of the two boxes is that of the current cell
	static unsigned short *Polys;        // what the last search found
	static unsigned char *PolyBits;
	static unsigned short *Edges;
	static unsigned char *EdgeBits;
	static unsigned short *Verts;
	static unsigned char *VertBits;
	static unsigned short *PolyIndices;  // the table of the tree that is in use
	static int MaxPolys;
	static int NumPolysFound;
	static int NumEdges;
	static int MaxEdges;
	static int NumVerts;
	static int MaxVerts;
	static int NextIndex;                // in the table while a tree is loaded
	static int NumPolyIndices;           // of the table
	static float CurrentTime;            // where the ray is, from 0 to 1
	static Vector3 BoxMin[2];
	static Vector3 BoxMax[2];
	static Vector3 SegmentStart;         // of phPolytree::TestSegment, never read
	static Vector3 SegmentEnd;

	static int Level;                    // of the cell that is searched, -1 before the search
	static Vector3 LevelMax[MaxLevels];
	static Vector3 LevelMin[MaxLevels];
	static float SphereRadius2;
	static Vector3 SphereCenter;
	static Matrix34 Box;                 // d is half of its size
};

// A cell of an quadtree. It is one word: a pointer to its four children, or, with the highest bit set, the number of its polygons and
// where they start in the table of polygon numbers. Cells inside others are freed with them.
class phQuadtreeCell {
public:
	phQuadtreeCell();
	~phQuadtreeCell();

	bool IsParent() const { return !IsLeaf; }
	int GetNumPolys() const { return NumPolys & ~LeafBit; }
	int GetFirstPoly() const { return FirstPoly & ~LeafBit; }
	void SetNumPolys(int numPolys) { NumPolys = (unsigned short)numPolys; IsLeaf = 1; }
	void SetFirstPoly(int firstPoly) { FirstPoly = (unsigned short)firstPoly; IsLeaf = 1; }

	void GetChildBox(int child, Vector3 &childMin, Vector3 &childMax, const Vector3 &min, const Vector3 &max, const Vector3 &center) const;
	void GetChildren(phQuadtreeCell **children) const;
	void GetChildren(phQuadtreeCell **children);
	void Split();
	void SaveASCII(datBaseTokenizer &tokenizer) const;
	int LoadASCII(datBaseTokenizer &tokenizer, int numCells);
	int CountCells() const;
	phQuadtreeCell *FindCell(const Vector3 &point);
	// The next cell on the way of a ray. It starts at the end of the last cell, moved by half of cellSize into the next one.
	phQuadtreeCell *FindNextCell(const Vector3 &start, const Vector3 &direction, const Vector3 &inverse, float cellSize, const Vector3 &min,
		const Vector3 &max);
	void CollectPolys(bool useBox) const;	// in the sphere, and in the oriented box if that is used too
	void CollectEdges(int numEdges) const;
	void CollectEdgesAndVerts(int numEdges, int numVerts) const;

	static void CreateBuffers(int maxPolys, int maxEdges, int maxVerts);
	static void FreeBuffers();
	static bool HasBuffers() { return Allocated; }

	friend class phPolytree<phQuadtreeCell>;

	static int DefaultMaxHeight;         // 8, 0x006740A0
	static int DefaultMaxPerCell;        // 15
	static float DefaultMaxDuplication;  // 3

private:
	enum { LeafBit = 0x8000, MaxLevels = 20 };

	phQuadtreeCell *GetFirstChild() const { return (phQuadtreeCell *)(HalfChildren << 1); }
	void SetFirstChild(phQuadtreeCell *child) { HalfChildren = (unsigned int)child >> 1; }

	union {
		unsigned int HalfChildren;       // half of the address, which leaves the highest bit free wherever the heap is
		struct {
			unsigned short NumPolys;
			unsigned short FirstPoly;
		};
		struct {
			unsigned int : 31;
			unsigned int IsLeaf : 1;
		};
	};

	static phQuadtreeCell *CurrentCell;
	static bool Allocated;
	static const phBoundGeometry *CurrentBound;
	static int CurrentBox;               // which of the two boxes is that of the current cell
	static unsigned short *Polys;        // what the last search found
	static unsigned char *PolyBits;
	static unsigned short *Edges;
	static unsigned char *EdgeBits;
	static unsigned short *Verts;
	static unsigned char *VertBits;
	static unsigned short *PolyIndices;  // the table of the tree that is in use
	static int MaxPolys;
	static int NumPolysFound;
	static int NumEdges;
	static int MaxEdges;
	static int NumVerts;
	static int MaxVerts;
	static int NextIndex;                // in the table while a tree is loaded
	static int NumPolyIndices;           // of the table
	static float CurrentTime;            // where the ray is, from 0 to 1
	static Vector3 BoxMin[2];
	static Vector3 BoxMax[2];
	static Vector3 SegmentStart;         // of phPolytree::TestSegment, never read
	static Vector3 SegmentEnd;

	static int Level;                    // of the cell that is searched, -1 before the search
	static Vector3 LevelMax[MaxLevels];
	static Vector3 LevelMin[MaxLevels];
	static float SphereRadius2;
	static Vector3 SphereCenter;
	static Matrix34 Box;                 // d is half of its size
};

#endif
