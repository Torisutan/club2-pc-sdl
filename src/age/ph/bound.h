#ifndef PH_BOUND_H
#define PH_BOUND_H

#include "ph/config.h"
#include "ph/polygon.h"
#include "vector/matrix34.h"
#include "vector/pack.h"

class datBaseTokenizer;
class phImpact;
class phEdgeIntersection;
struct phImpactContact;
class phIntersection;
class phMaterial;
class phSegment;
class phSegmentGroup;
class Stream;
class Vector4;
struct datResource;

// Class names: the exe. phBound in OpenMM2, code/midtown2/ph/phbound.h (GPL-3.0), is an older version with another layout.
// The members have our names. The VirtualNN keep the functions we have not named in place.
class phBoundBase {
public:
	phBoundBase() {}
	virtual ~phBoundBase();
};

class phBound : public phBoundBase {
public:
	// The names that a bound file has for its type. TERRAIN to TERRAINOCTREE8 and those with a number are ours.
	enum { SPHERE = 0, HOTDOG = 1, BOX = 2, GEOMETRY = 3, UNKNOWN4 = 4, TERRAIN = 5, TERRAIN6 = 6, TERRAINOCTREE = 7,
		TERRAINOCTREE8 = 8, OCTREE = 9, QUADTREE = 10, OTGRID = 11, UNKNOWN12 = 12, SPLINEROAD = 13, FORCESPHERE = 14, UNKNOWN19 = 19,
		COMPOSITE = 16, HOLDER = 17, NONE = 255 };

	phBound();
	phBound(datResource &resource);
	virtual ~phBound();

	virtual void Reset() {}	// our name
	virtual void SetOffset(const Vector3 &offset);
	virtual void ShiftOffset(const Vector3 &offset);
	virtual void SetCentroid(const Vector3 &centroid);
	virtual int GetNumMaterials() const { return NumMaterials; }	// not inlined at 0x0056C930
	virtual phMaterial *GetMaterialByIndex(int index) const = 0;	// our name
	virtual void SetMaterial(phMaterial *material) {}	// our name
	virtual phMaterial *GetMaterial(int index, int part) const { return 0; }
	virtual int GetMaterialIndex(int index, int part) const { return 0; }	// our name
	virtual phMaterial *GetPartMaterial(int part) const { return 0; }	// not inlined at 0x005A3E30
	virtual bool IsPolygonal(int part) const { return false; }	// our name
	virtual bool IsForceField() const { return false; }	// our name
	virtual float GetVolume() const { return 1.0f; }
	virtual Vector3 ComputeAngInertia(float mass) const { return Vector3(1.0f, 1.0f, 1.0f); }	// not inlined at 0x005A2250
	// The tests of a bound work in its own space. All names from here to GetExtent are ours, except TestSphere and TestHotdog.
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection) const { return false; }
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const = 0;
	// Returns how many there are: where the segment goes in, and where it goes out.
	virtual int FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const = 0;
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;
	virtual bool TestSegments(phSegmentGroup &group) const;
	// These test the bound of B in the impact, which has the type in the name. The bound itself is that of A.
	virtual bool TestImpactSphere(phImpact *impact) { return false; }
	virtual bool TestImpactHotdog(phImpact *impact) { return false; }
	virtual bool Virtual5C(phImpact *impact) { return false; }
	virtual bool TestImpactBox(phImpact *impact) { return false; }
	virtual bool TestImpactGeometry(phImpact *impact) { return false; }
	virtual bool TestImpactUnknown4(phImpact *impact) { return false; }
	virtual bool Virtual6C(phImpact *impact) { return false; }
	virtual bool TestImpact(phImpact *impact);
	virtual float GetExtent(const Vector3 &direction) const { return Unknown3C; }	// not inlined at 0x005A2270
	virtual void Copy(const phBound *bound);
	virtual phBound *Clone() const;
	virtual bool LoadBinary_v110(datBaseTokenizer &tokenizer);	// Load_v110 in messages of the exe, for both
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveBinary_v110(datBaseTokenizer &tokenizer);	// and Save_v110
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);
	virtual void CalculateExtents();

	static phBound *Create(int type);	// our name, 0x0059D7E0, in boundloader.cpp
	static phBound *LoadASCII(datBaseTokenizer &tokenizer);
	static bool SaveASCII(datBaseTokenizer &tokenizer, phBound *bound, int version);	// our name, 0x0059DDE0
	// Calls the constructor for the bound at this offset in a loaded resource. 0x0059DE80, our name.
	static void PlaceBound(datResource &resource, int offset);

	bool LoadBinaryData(datBaseTokenizer &tokenizer, int version);	// our name, as is the next
	bool LoadASCIIData(datBaseTokenizer &tokenizer, int version);
	bool SaveASCIIData(datBaseTokenizer &tokenizer, int version);
	void CalculateSpheres();	// our name: Offset and the radii from Min and Max
	void UpdateTolerance();	// our name

	void AddRef() { if (phConfig::IsRefCountingEnabled()) RefCount++; }
	int Release(bool deleteThis = true);

	int GetType() const { return Type; }
	float GetRadius() const { return Radius; }
	const Vector3 &GetCentroid() const { return Centroid; }
	float GetOverhang() const { return Unknown3C; }	// our name
	bool IsCentroidSet() const { return HasCentroid ? true : false; }	// our name, not inlined at 0x00591440
	void GetWorldOffset(const Matrix34 &matrix, Vector3 &offset) const;
	Vector3 GetWorldOffset(const Matrix34 &matrix) const;
	void GetWorldCentroid(const Matrix34 &matrix, Vector3 &centroid) const;	// our name
	void GetSize(Vector3 &size) const { size.Subtract(Max, Min); }	// not inlined at 0x00473E70

	unsigned char Type;                  // +0x04
	unsigned char NumMaterials;          // +0x05
	bool IsOffset;                       // +0x06
	bool HasCentroid;                    // +0x07
	Vector3 Min;                         // +0x08
	Vector3 Max;                         // +0x14
	Vector3 Offset;                      // +0x20
	Vector3 Centroid;                    // +0x2C
	float Radius;                        // +0x38
	float Unknown3C;                     // another radius: how far it can reach out of its room
	float Tolerance;                     // +0x40, our name: impacts of the bound begin at this distance
	float ContactTolerance;              // +0x44, our name
	unsigned short RefCount;             // +0x48
};

class phBoundHotdog : public phBound {
public:
	phBoundHotdog();                                     // 0x005CC730
	phBoundHotdog(datResource &resource);                // 0x005CA980
	virtual ~phBoundHotdog();

	virtual void SetOffset(const Vector3 &offset);
	virtual void ShiftOffset(const Vector3 &offset);
	virtual phMaterial *GetMaterialByIndex(int index) const;
	virtual void SetMaterial(phMaterial *material);
	virtual phMaterial *GetMaterial(int index, int part) const;
	virtual float GetVolume() const;
	virtual Vector3 ComputeAngInertia(float mass) const;
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection) const;
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;
	virtual int FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const;
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;
	virtual bool TestImpactSphere(phImpact *impact);
	virtual bool TestImpactHotdog(phImpact *impact);
	virtual float GetExtent(const Vector3 &direction) const;
	virtual bool LoadBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);
	virtual void CalculateExtents();

	void SetSize(float radius, float length);
	// The next three take positions relative to Offset. All names here are ours.
	bool IsInside(const Vector3 &point) const;
	// Where a segment enters and leaves: t, the place along the length (0 to 1) and the part (0 and 1 the ends, 2 the side).
	int FindHits(const Vector3 &start, const Vector3 &end, float *t1, float *t2, float *along1, float *along2, int *part1, int *part2) const;
	Vector3 ComputeNormal(const Vector3 &position, int part) const;

	float GetHotdogRadius() const { return HotdogRadius; }
	float GetLength() const { return Length; }

	mutable float HotdogRadius;          // +0x4C, TestHotdog changes it for a moment
	float Length;                        // +0x50
	phMaterial *Material;                // +0x54
};

// An edge that two polygons share. phPolyPair in OpenMM2, code/midtown2/ph/phpolypair.h (GPL-3.0), is an older version.
struct phPolyPair {
	phPolyPair(int vertex1 = 0, int vertex2 = 0) { Vertex1 = vertex1; Vertex2 = vertex2; }
	phPolyPair(const phPolyPair &pair) { Vertex1 = pair.Vertex1; Vertex2 = pair.Vertex2; }	// not inlined at 0x005AEBA0

	void Set(const phPolyPair &pair) { Vertex1 = pair.Vertex1; Vertex2 = pair.Vertex2; }	// our name, as is the next
	void Set(int vertex1, int vertex2) { Vertex1 = vertex1; Vertex2 = vertex2; }
	unsigned short GetVertex1() const { return Vertex1; }	// our names, not inlined at 0x005A7FF0 and 0x005A8000
	unsigned short GetVertex2() const { return Vertex2; }
	unsigned short &RefVertex1() { return Vertex1; }	// our names, not inlined at 0x004016E0 and 0x005AEBC0
	unsigned short &RefVertex2() { return Vertex2; }

	unsigned short Vertex1;
	unsigned short Vertex2;
};

// Four numbers from -1 to 1 in 16 bits each: the normal of an edge and the cosine of the angle between its polygons. Our names.
struct phEdgeNormal {
	void GetNormal(Vector3 &normal) const	// not inlined at 0x0056C9A0
	{
		normal.x = ((unsigned short)Bits - 32768.0f) * (1.0f / 32768.0f);
		normal.y = ((unsigned short)(Bits >> 16) - 32768.0f) * (1.0f / 32768.0f);
		normal.z = ((unsigned short)(Bits >> 32) - 32768.0f) * (1.0f / 32768.0f);
	}
	float GetCosine() const { return (Cosine - 32768.0f) * (1.0f / 32768.0f); }
	void Get(Vector3 &normal, float &cosine) const;
	void Set(const Vector3 &normal, float cosine);
	void SetNormal(const Vector3 &normal);
	void SetCosine(float cosine);

	union {
		unsigned __int64 Bits;
		struct {
			unsigned short X, Y, Z, Cosine;
		};
	};
};

// The octree and the quadtree start with the same members. phBoundPolygonal and phBoundGeometry are split as in OpenMM2,
// code/midtown2/ph/phboundpolygonal.h and phboundgeometry.h (GPL-3.0). Many names of their methods are from there and from the
// Midtown Madness 2 linker map. A message of the exe calls the first one phBoundPolyhedron.
class phBoundPolygonal : public phBound {
public:
	phBoundPolygonal();                                  // 0x005B3D10
	phBoundPolygonal(datResource &resource);             // 0x005B75C0

	virtual bool IsPolygonal(int part) const { return true; }
	virtual float GetVolume() const;
	virtual Vector3 ComputeAngInertia(float mass) const;
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection) const;
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;
	virtual int FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const;
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;
	virtual bool TestImpactSphere(phImpact *impact);
	virtual bool TestImpactHotdog(phImpact *impact);
	virtual bool TestImpactBox(phImpact *impact);	// 0x005C5520
	virtual bool TestImpactGeometry(phImpact *impact);
	virtual float GetExtent(const Vector3 &direction) const;
	virtual void Copy(const phBound *bound);
	virtual float GetEdgeCosine(int edge) const = 0;
	virtual const Vector3 &GetEdgeNormal(int edge, Vector3 &normal) const = 0;
	// The edges of this bound against the polygons of the other. The matrices are those of this bound and of the other, each in this
	// frame and in the last one, count gets the number of intersections. Corners with a smaller product with axis than minDot are
	// left out. The names of the arguments are guesses.
	virtual void TestBoundPolyPolyUseDot(const phBoundPolygonal *other, const Matrix34 *matrix, const Matrix34 *lastMatrix,
		const Matrix34 *otherMatrix, const Matrix34 *lastOtherMatrix, float margin, phEdgeIntersection *intersections, int *count,
		float minDot, const Vector3 *axis, bool useLast) const;
	virtual void TestBoundPolyPolyUseDotSmall(const phBoundPolygonal *other, const Matrix34 *matrix, const Matrix34 *lastMatrix,
		const Matrix34 *otherMatrix, const Matrix34 *lastOtherMatrix, float margin, phEdgeIntersection *intersections, int *count,
		float minDot, const Vector3 *axis, bool useLast) const;

	Vector3 GetEdgeNormal(int edge) const { Vector3 normal; return GetEdgeNormal(edge, normal); }	// not inlined at 0x005AEC90
	bool DetectSegment(const phSegment *segment, float maxDistance) const;	// our name
	// The corner that is farthest in a direction of the world, which is also returned in the space of the bound.
	float MaxDot(const Vector3 &direction, const Matrix34 &matrix, Vector3 &local) const;
	float MinDot(const Vector3 &direction, const Matrix34 &matrix, Vector3 &local) const;
	void RewindSegments(bool useLast, const Matrix34 *matrix, const Matrix34 *lastMatrix, const Matrix34 *otherMatrix,
		const Matrix34 *lastOtherMatrix, Matrix34 *start, Matrix34 *end, int &vertex, int &edge) const;
	void RewindSegments(bool useLast, const Matrix34 *matrix, const Matrix34 *lastMatrix, Matrix34 *start, Matrix34 *end, int &vertex,
		int &edge) const;
	// The way of the next corner or, after the last one, the next edge. Returns -1 for a corner, 1 for an edge and 0 at the end.
	int GetNextSegment(phSegment &segment, int *index, const Matrix34 *start, const Matrix34 *end, float margin, float minDot,
		const Vector3 *axis, unsigned char *states, Vector3 *vertices, int &vertex, int &edge) const;

	// Our names.
	struct DispSegment {
		unsigned short Vertex;           // +0x00
		unsigned short Polygon;          // +0x02, 0xffff if there is none
		float Distance;                  // +0x04
		float Depth;                     // +0x08
		Vector3 Start;                   // +0x0C
	};
	struct Segment {
		int Edge;                        // +0x00
		unsigned short InPolygon;        // +0x04
		unsigned short OutPolygon;       // +0x06
		float InDistance;                // +0x08
		float OutDistance;               // +0x0C
		float InDepth;                   // +0x10
		float OutDepth;                  // +0x14
	};
	void GetAllSegments(float radius2, DispSegment *dispSegment, Segment *segment, const Matrix34 &matrix, float minDot,
		const Vector3 &axis, unsigned char *states, const Vector4 *points, int &numDispSegments, int &numSegments) const;

protected:
	static void CheckSaveEdgeEdge(phEdgeIntersection *intersection, int index, bool isFirst, bool isSaved, const Vector3 &unknown74,
		const Vector3 &position, const Vector3 &point, const Vector3 &unknown80, float unknown8c, float distance2, bool unknown90_2,
		float unknown68, float maxUnknown68);
	int AddInteriorEdges(phEdgeIntersection *intersections, int count, const phEdgeIntersection *hits, int numHits) const;
	static void GetNextEdgeIsect(int &index, phEdgeIntersection *&intersection, bool isPair);
	static void AddVertexContact(const phEdgeIntersection *intersection, phImpactContact *&contact, int &room, bool isA);	// our name
	static void ResetVertNeedsH(phEdgeIntersection *a, phEdgeIntersection *b, bool isPairA, bool isPairB);
	static void ResetVertNeedsH(phEdgeIntersection *a, phEdgeIntersection *b, bool isPairA, bool isPairB, float depth);
	int RemoveVertexContacts(phImpact *impact, int count, int edgeA, int edgeB) const;	// our name
	float ComputeDistance(const Vector3 &point, int polygon, Vector3 &normal) const;	// our name, 0x005B7230
	bool FindEdgeIntersections(phImpact *impact, const Vector3 &offset, int &countA, int &countB) const;	// our name
	// The names of these two are from the Midtown Madness 2 linker map. The second one is at 0x005B8800.
	bool FindImpactsPolyToPoly(phImpact *impact, const Vector3 &offset, int &countA, int &countB) const;
	bool FindImpacts(const phBoundPolygonal *boundB, const Vector3 &offset, const Matrix34 *matrixA, const Matrix34 *lastMatrixA,
		const Matrix34 *matrixB, const Matrix34 *lastMatrixB, int countA, int countB, phImpact *impact) const;

public:
	int GetNumPolygons() const { return NumPolygons; }
	// Our names, not inlined at 0x0053B350, 0x005AEBD0, 0x0050C8D0, 0x004B5020 and 0x005AEBE0.
	int GetNumVertices() const { return NumVertices; }
	int GetNumEdges() const { return NumEdges; }
	const Vector3 &GetVertex(int index) const { return Vertices[index]; }
	const phPolygon &GetPolygon(int index) const { return Polygons[index]; }
	const phPolyPair &GetEdge(int index) const { return Edges[index]; }
	const Vector3 *GetVertices() const { return Vertices; }
	const phPolygon *GetPolygons() const { return Polygons; }

	int NumVertices;                     // +0x4C
	int NumPolygons;                     // +0x50
	int NumEdges;                        // +0x54
	unsigned short Unknown58;            // whether only the polygons in a list are used
	mutable int NumListPolygons;         // +0x5C, our name, -1 without a list
	mutable unsigned short *ListPolygons;	// +0x60, our name, as are the next four
	mutable int NumListEdges;            // +0x64
	mutable unsigned short *ListEdges;   // +0x68
	mutable int NumListVertices;         // +0x6C
	mutable unsigned short *ListVertices;	// +0x70
	Vector3 *Vertices;                   // +0x74
	phPolygon *Polygons;                 // +0x78
	phPolyPair *Edges;                   // +0x7C
};

class phBoundGeometry : public phBoundPolygonal {
public:
	phBoundGeometry();
	phBoundGeometry(datResource &resource);
	virtual ~phBoundGeometry();

	virtual void SetOffset(const Vector3 &offset);
	virtual void ShiftOffset(const Vector3 &offset);
	virtual phMaterial *GetMaterialByIndex(int index) const { return Materials[index]; }
	virtual void SetMaterial(phMaterial *material);
	virtual phMaterial *GetMaterial(int index, int part) const;
	virtual int GetMaterialIndex(int index, int part) const;
	virtual phMaterial *GetPartMaterial(int part) const;
	virtual bool TestImpactBox(phImpact *impact);
	virtual void Copy(const phBound *bound);
	virtual bool LoadBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);
	virtual void CalculateExtents();
	virtual float GetEdgeCosine(int edge) const { return EdgeNormals[edge].GetCosine(); }
	virtual const Vector3 &GetEdgeNormal(int edge, Vector3 &normal) const { EdgeNormals[edge].GetNormal(normal); return normal; }
	virtual void PostLoadCompute();	// everything that follows from the polygons

	// Files from before version 1.10. Our names.
	bool LoadOldBinary(const char *name, const Vector3 *scale);	// 0x005B2D60
	bool LoadOldASCII(const char *name, const Vector3 *scale);	// 0x005B3B40, prefers the binary file if there is one
	bool LoadAscii(const char *name, const Vector3 *scale);	// 0x005B2DD0
	bool Load(datBaseTokenizer &tokenizer, int version);	// 0x005B1FE0

	void ComputeEdges();	// adds the edges that the file did not have
	void ComputeEdgeNums();	// the numbers of the edges in the polygons
	void ComputeEdgeNormals();	// CalculateEdgeNormals, unless there are some already

protected:
	static int AlignVertices(int count) { return (count + 3) & ~3; }	// our name, not inlined at 0x005AEB80
	void AllocateEdgeNormals();	// our name
	void Init(int numVertices, int numMaterials, int numEdges, int numPolygons);
	static int EdgeInList(int vertex1, int vertex2, int numEdges, const phPolyPair *edges);
	void CalculateEdgeNormals();
	void RemoveBadPolygons();	// our name, those without a unit normal
	int LoadBinary(Stream *stream, const Vector3 *scale);

	static char Version;                 // read from a binary file, but not used

public:
	phMaterial **Materials;              // +0x80
	int Unknown84;                       // the number of the material of vertices and edges, -1 if there is none
	phEdgeNormal *EdgeNormals;           // +0x88
};

// Several bounds that move together. The first 12 virtual functions that have a part give it to that bound.
class phBoundComposite : public phBound {
public:
	phBoundComposite(int count);
	phBoundComposite(datResource &resource);
	virtual ~phBoundComposite();

	virtual int GetNumMaterials() const;
	virtual phMaterial *GetMaterialByIndex(int index) const;
	virtual void SetMaterial(phMaterial *material);
	virtual phMaterial *GetMaterial(int index, int part) const;
	virtual int GetMaterialIndex(int index, int part) const;
	virtual phMaterial *GetPartMaterial(int part) const;
	virtual bool IsPolygonal(int part) const;
	virtual float GetVolume() const;
	virtual Vector3 ComputeAngInertia(float mass) const;
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection) const;
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;
	virtual int FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const;	// 0x005A77F0
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;	// 0x005A6930
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;                   // 0x005A6BA0
	virtual bool TestImpactSphere(phImpact *impact) { return TestImpact(impact); }	// not inlined at 0x005A7440
	virtual bool TestImpactHotdog(phImpact *impact) { return TestImpact(impact); }
	virtual bool TestImpactBox(phImpact *impact) { return TestImpact(impact); }
	virtual bool TestImpactGeometry(phImpact *impact) { return TestImpact(impact); }
	virtual bool TestImpactUnknown4(phImpact *impact) { return TestImpact(impact); }
	virtual bool TestImpact(phImpact *impact);           // 0x005A6F80
	virtual void Copy(const phBound *bound);
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);
	virtual void CalculateExtents();
	virtual phMaterial *GetMaterialByIndex(int index, int part) const;

	void Create(int count);
	int GetNumBounds() const { return NumBounds; }
	phBound *GetBound(int index) const { return Bounds[index]; }
	void SetBound(int index, phBound *bound);
	void CalculateOffset();	// the average of the offsets of the parts
	void FUN_005a5e40();
	float ComputeRadius(const Matrix34 *matrices) const;
	void Update();

	int MaxBounds;                       // +0x4C
	int NumBounds;                       // +0x50
	phBound **Bounds;                    // +0x54
	phBound *WholeBound;                 // +0x58, our name: used for impacts in place of the parts if it is set
	Matrix34 *FirstMatrices;             // +0x5C, our name, as are the next two: at first all three are the same array
	Matrix34 *Matrices;                  // +0x60
	Matrix34 *LastMatrices;              // +0x64
	mutable int ActiveBound;             // +0x68, our name: the one that GetMaterialByIndex and GetNumMaterials ask
};

// 0x0059E560, in boundloader.cpp. The name is ours.
phBound *LoadBound(const char *name);

#endif
