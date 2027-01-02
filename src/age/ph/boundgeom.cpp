// The file name is in the exe. Names: see bound.h.
#include "ph/bound.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/memory.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "memory/allocator.h"
#include "ph/materialmgr.h"
#include "ph/polygon.h"
#include <float.h>
#include <SDL3/SDL_stdinc.h>
#include <string.h>

char phBoundGeometry::Version = 1;

// 0x005AECD0
void phEdgeNormal::SetNormal(const Vector3 &normal)
{
	Bits = (Bits & 0xffff000000000000) | (((unsigned long long)FUN_0060d470(normal.z) << 16 | FUN_0060d470(normal.y)) << 16)
		| FUN_0060d470(normal.x);
}

// 0x005AED40
void phEdgeNormal::SetCosine(float cosine)
{
	Bits = (Bits & 0x0000ffffffffffff) | (unsigned long long)FUN_0060d470(cosine) << 48;
}

// 0x005AED80
void phEdgeNormal::Set(const Vector3 &normal, float cosine)
{
	Bits = ((((unsigned long long)FUN_0060d470(cosine) << 16 | FUN_0060d470(normal.z)) << 16 | FUN_0060d470(normal.y)) << 16)
		| FUN_0060d470(normal.x);
}

// 0x005AEBF0
void phEdgeNormal::Get(Vector3 &normal, float &cosine) const
{
	normal.x = ((unsigned short)Bits - 32768.0f) * (1.0f / 32768.0f);
	normal.y = ((unsigned short)(Bits >> 16) - 32768.0f) * (1.0f / 32768.0f);
	normal.z = ((unsigned short)(Bits >> 32) - 32768.0f) * (1.0f / 32768.0f);
	cosine = GetCosine();
}

// 0x005AEE00
phBoundGeometry::~phBoundGeometry()
{
	Vector3 *vertices = Vertices;
	phPolygon *polygons = Polygons;
	phPolyPair *edges = Edges;
	delete[] polygons;
	delete[] vertices;
	delete[] edges;
	delete[] Materials;
	delete[] EdgeNormals;
}

// 0x005AEE50
void phBoundGeometry::AllocateEdgeNormals()
{
	memUseHeap heap(3);
	EdgeNormals = NEW phEdgeNormal[NumEdges];
}

// Removes the polygons without a unit normal, if both flags are on. The second test of DEBUG_REMOVE_POLYGONS is always true.
// 0x005AEE90
void phBoundGeometry::RemoveBadPolygons()
{
	if (!phConfig::IsDebugFlagOn(phConfig::DEBUG_REMOVE_POLYGONS) || !phConfig::IsDebugFlagOn(phConfig::DEBUG_CHECK_POLYGONS))
		return;
	int i;
	phPolygon *newPolygons = Polygons;
	int newCount = 0;
	for (i = 0; i < NumPolygons; i++) {
		phPolygon *polygon = &newPolygons[i];
		bool isDegenerate = polygon->GetNormal().Length2() < 0.9f;
		if (!isDegenerate || !phConfig::IsDebugFlagOn(phConfig::DEBUG_REMOVE_POLYGONS)) {
			if (newCount != i)
				newPolygons[newCount] = *polygon;
			newCount++;
		} else if (isDegenerate && phConfig::IsDebugFlagOn(phConfig::DEBUG_BAD_POLYGONS)) {
			Warningf("phBoundGeom:Load_v110(ASCII token) - Polygon %d has a non-unit normal", i);
			int v[4];
			v[0] = polygon->GetVertexIndex(0);
			v[1] = polygon->GetVertexIndex(1);
			v[2] = polygon->GetVertexIndex(2);
			v[3] = polygon->GetVertexIndex(3);
			if (polygon->GetNumVertices() == 4) {
				Warningf(" verts (%d,%d,%d,%d)", v[0], v[1], v[2], v[3]);
				Warningf(" 0(%.1f,%.1f,%.1f) 1(%.1f,%.1f,%.1f) 2(%.1f,%.1f,%.1f) 3(%.1f,%.1f,%.1f)", Vertices[v[0]].x, Vertices[v[0]].y,
					Vertices[v[0]].z, Vertices[v[1]].x, Vertices[v[1]].y, Vertices[v[1]].z, Vertices[v[2]].x, Vertices[v[2]].y,
					Vertices[v[2]].z, Vertices[v[3]].x, Vertices[v[3]].y, Vertices[v[3]].z);
			} else {
				Warningf(" verts (%d,%d,%d)", v[0], v[1], v[2]);
				Warningf(" 0(%.1f,%.1f,%.1f) 1(%.1f,%.1f,%.1f) 2(%.1f,%.1f,%.1f)", Vertices[v[0]].x, Vertices[v[0]].y, Vertices[v[0]].z,
					Vertices[v[1]].x, Vertices[v[1]].y, Vertices[v[1]].z, Vertices[v[2]].x, Vertices[v[2]].y, Vertices[v[2]].z);
			}
		}
	}
	NumPolygons = newCount;
}

// 0x005AF230
bool phBoundGeometry::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.Put(NumVertices);
	if (NumVertices == 0)
		return true;
	tokenizer.Put(NumMaterials);
	tokenizer.Put(NumEdges);
	tokenizer.Put(NumPolygons);
	tokenizer.Put(1);
	int i;
	for (i = 0; i < NumVertices; i++) {
		Vector3 vertex(GetVertex(i));
		tokenizer.Put(vertex.x);
		tokenizer.Put(vertex.y);
		tokenizer.Put(vertex.z);
	}
	for (i = 0; i < NumMaterials; i++) {
		phMaterial *material = GetMaterialByIndex(i);
		material->SaveBinary(tokenizer.GetStream());
	}
	for (i = 0; i < NumEdges; i++) {
		phPolyPair edge(GetEdge(i));
		tokenizer.Put(edge.GetVertex1());
		tokenizer.Put(edge.GetVertex2());
		tokenizer.Put(phBoundPolygonal::GetEdgeNormal(i));
	}
	for (i = 0; i < NumPolygons; i++) {
		phPolygon polygon(GetPolygon(i));
		if (polygon.GetNumVertices() == 3) {
			tokenizer.Put("tri ", 0);
			tokenizer.Put(polygon.GetVertexIndex(0));
			tokenizer.Put(polygon.GetVertexIndex(1));
			tokenizer.Put(polygon.GetVertexIndex(2));
			tokenizer.Put(polygon.GetMaterial());
			tokenizer.Put(polygon.GetEdge(0));
			tokenizer.Put(polygon.GetEdge(1));
			tokenizer.Put(polygon.GetEdge(2));
		} else if (polygon.GetNumVertices() == 4) {
			tokenizer.Put("quad ", 0);
			tokenizer.Put(polygon.GetVertexIndex(0));
			tokenizer.Put(polygon.GetVertexIndex(1));
			tokenizer.Put(polygon.GetVertexIndex(2));
			tokenizer.Put(polygon.GetVertexIndex(3));
			tokenizer.Put(polygon.GetMaterial());
			tokenizer.Put(polygon.GetEdge(0));
			tokenizer.Put(polygon.GetEdge(1));
			tokenizer.Put(polygon.GetEdge(2));
			tokenizer.Put(polygon.GetEdge(3));
		}
	}
	return true;
}

// 0x005AF670
phMaterial *phBoundGeometry::GetMaterial(int index, int part) const
{
	return Materials[GetMaterialIndex(index, part)];
}

// 0x005AF6A0
int phBoundGeometry::GetMaterialIndex(int index, int part) const
{
	return Polygons[index].Material;
}

// 0x005AF6C0
phMaterial *phBoundGeometry::GetPartMaterial(int part) const
{
	if (Unknown84 != -1)
		return GetMaterialByIndex(Unknown84);
	if (NumMaterials == 1)
		return GetMaterialByIndex(0);
	return phMaterialMgr::Default;
}

// 0x005AF6F0
void phBoundGeometry::SetMaterial(phMaterial *material)
{
	for (int i = 0; i < NumMaterials; i++)
		Materials[i] = material;
	Unknown84 = 0;
}

// 0x005AF720
void phBoundGeometry::SetOffset(const Vector3 &offset)
{
	Vector3 move;
	move.Subtract(offset, Offset);
	if (move.IsNonZero())
		ShiftOffset(move);
}

// 0x005AF790
void phBoundGeometry::ShiftOffset(const Vector3 &offset)
{
	Vector3 *vertices = Vertices;
	for (int i = 0; i < NumVertices; i++)
		vertices[i].Add(offset);
	Vector3 sum;
	sum.Add(Offset, offset);
	phBound::SetOffset(sum);
	CalculateExtents();
}

// The number of the edge between two vertices, -1 if there is none.
// 0x005AF810
int phBoundGeometry::EdgeInList(int vertex1, int vertex2, int numEdges, const phPolyPair *edges)
{
	for (int i = 0; i < numEdges; i++) {
		int a = edges[i].Vertex1;
		int b = edges[i].Vertex2;
		if ((vertex1 == a && vertex2 == b) || (vertex1 == b && vertex2 == a))
			return i;
	}
	return -1;
}

// 0x005AF860
void phBoundGeometry::ComputeEdgeNums()
{
	phPolygon *polygons = Polygons;
	for (int i = 0; i < NumPolygons; i++) {
		int numVertices = Polygons[i].GetNumVertices();
		int last = Polygons[i].GetVertexIndex(numVertices - 1);
		unsigned short side = (unsigned short)(numVertices - 1);
		for (int j = 0; j < numVertices; j++) {
			int vertex = Polygons[i].GetVertexIndex(j);
			int edge = EdgeInList(last, vertex, NumEdges, Edges);
			if (edge < 0) {
				Warningf("BoundGeom : ComputeEdgeNums: ERROR: edge missing!\n");
				edge = 0;
			}
			polygons[i].SetEdge(side, (unsigned short)edge);
			side = (unsigned short)j;
			last = vertex;
		}
	}
}

// Each edge gets the average of the normals of its polygons.
// 0x005AF970
void phBoundGeometry::CalculateEdgeNormals()
{
	char *numPolygons;
	unsigned short *firstPolygons;
	bool isAllocated;
	if (NumEdges <= 256) {
		numPolygons = (char *)alloca(NumEdges);
		firstPolygons = (unsigned short *)alloca(NumEdges * sizeof(unsigned short));
		isAllocated = false;
	} else {
		Warningf("phBoundGeometry:CalculateEdgeNormals() - temporary dynamic memory allocation");
		numPolygons = (char *)AllocateAligned(NumEdges, 4, __FILE__, __LINE__);
		firstPolygons = (unsigned short *)AllocateAligned(NumEdges * sizeof(unsigned short), 4, __FILE__, __LINE__);
		isAllocated = true;
	}
	if (NumEdges <= 0)
		return;
	int i;
	for (i = 0; i < NumEdges; i++)
		numPolygons[i] = 0;
	for (i = 0; i < NumPolygons; i++) {
		const phPolygon &polygon = Polygons[i];
		Vector3 normal;
		normal.Set(polygon.Normal);
		int numVertices = polygon.GetNumVertices();
		for (int j = 0; j < numVertices; j++) {
			int edge = polygon.Edges[j];
			if (numPolygons[edge] == 0) {
				EdgeNormals[edge].SetNormal(normal);
				EdgeNormals[edge].SetCosine(1.0f);
				numPolygons[edge] = 1;
				firstPolygons[edge] = (unsigned short)i;
			} else if (numPolygons[edge] == 1) {
				numPolygons[edge] = 2;
				firstPolygons[edge] = 0xffff;
				Vector3 sum;
				EdgeNormals[edge].GetNormal(sum);
				sum.Add(normal);
				EdgeNormals[edge].SetNormal(sum);
				float mag2 = sum.Mag2();
				if (mag2 > 0.0f) {
					sum.Scale(1.0f / sqrtf(mag2));
					EdgeNormals[edge].SetNormal(sum);
					EdgeNormals[edge].SetCosine(sum.Dot(normal));
				} else {
					Warningf("Edge %i (poly:%i) (verts:%i,%i) has a zero normal vector", edge, i, Edges[edge].Vertex1, Edges[edge].Vertex2);
					EdgeNormals[edge].SetCosine(0.0f);
				}
			} else {
				Warningf("Edge %i (poly:%i) (verts:%i,%i) has >2 connecting polygons", edge, i, Edges[edge].Vertex1, Edges[edge].Vertex2);
			}
		}
	}
	for (i = 0; i < NumEdges; i++) {
		if (Edges[i].Vertex1 == Edges[i].Vertex2) {
			if (phConfig::IsDebugOn(6))
				Errorf("phBoundGeometry::CalculateEdgeNormals() - degenerate edge");
			else
				Warningf("phBoundGeometry::CalculateEdgeNormals() - degenerate edge");
			EdgeNormals[i].SetCosine(0.0f);
		}
	}
	if (isAllocated) {
		FreeAligned(numPolygons);
		FreeAligned(firstPolygons);
	}
}

// 0x005AFCD0
bool phBoundGeometry::TestImpactBox(phImpact *impact)
{
	return phBoundPolygonal::TestImpactBox(impact);
}

// 0x005AFCE0
void phBoundGeometry::CalculateExtents()
{
	if (NumVertices == 0) {
		Min.Zero();
		Max.Zero();
		UpdateTolerance();
		CalculateSpheres();
		return;
	}
	Max.x = Max.y = Max.z = -FLT_MAX;
	Min.x = Min.y = Min.z = FLT_MAX;
	for (int i = 0; i < NumVertices; i++) {
		if (Max.x < Vertices[i].x)
			Max.x = Vertices[i].x;
		if (Min.x > Vertices[i].x)
			Min.x = Vertices[i].x;
		if (Max.y < Vertices[i].y)
			Max.y = Vertices[i].y;
		if (Min.y > Vertices[i].y)
			Min.y = Vertices[i].y;
		if (Max.z < Vertices[i].z)
			Max.z = Vertices[i].z;
		if (Min.z > Vertices[i].z)
			Min.z = Vertices[i].z;
	}
	UpdateTolerance();
	CalculateSpheres();
}

// 0x005AFDE0
phBoundGeometry::phBoundGeometry()
{
	NumVertices = 0;
	NumMaterials = 0;
	NumEdges = 0;
	NumPolygons = 0;
	Vertices = 0;
	Polygons = 0;
	Edges = 0;
	Materials = 0;
	EdgeNormals = 0;
	Type = GEOMETRY;
	Unknown84 = -1;
}

// 0x005AFE50
void phBoundGeometry::Init(int numVertices, int numMaterials, int numEdges, int numPolygons)
{
	memUseHeap heap(3);
	NumVertices = numVertices;
	NumEdges = numEdges;
	NumPolygons = numPolygons;
	NumMaterials = (unsigned char)numMaterials;
	Vertices = NEW Vector3[AlignVertices(numVertices)];
	Edges = NEW phPolyPair[NumEdges];
	Polygons = NEW phPolygon[NumPolygons];
	Materials = NEW phMaterial *[NumMaterials];
	EdgeNormals = 0;
}

// The edges of a polygon stand before its material here, but SaveBinary_v110 writes them after it.
// 0x005B0010
bool phBoundGeometry::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	int i, j;
	char type[256];
	NumVertices = tokenizer.GetInt();
	if (NumVertices == 0) {
		if (phConfig::IsDebugFlagOn(phConfig::DEBUG_EMPTY))
			Warningf("phBoundGeom:Load_v110(token) found zero vertices in bound");
		CalculateExtents();
		return true;
	}
	int numMaterialsStored = tokenizer.GetInt();
	NumEdges = tokenizer.GetInt();
	NumPolygons = tokenizer.GetInt();
	if (NumPolygons == 0) {
		Warningf("phBoundGeom:Load() - found zero polygons in bound file");
		return false;
	}
	bool readEdgeNormals = tokenizer.GetInt() == 1 ? true : false;
	if (numMaterialsStored == 0)
		Init(NumVertices, 1, NumEdges, NumPolygons);
	else
		Init(NumVertices, numMaterialsStored, NumEdges, NumPolygons);
	Vector3 *outVertices = Vertices;
	phPolyPair *edgeList = Edges;
	phPolygon *polys = Polygons;
	if (numMaterialsStored == 0)
		Materials[0] = phMaterialMgr::GetInstance()->GetDefault();
	for (i = 0; i < NumVertices; i++) {
		outVertices[i].x = tokenizer.GetFloat();
		outVertices[i].y = tokenizer.GetFloat();
		outVertices[i].z = tokenizer.GetFloat();
	}
	for (i = NumVertices; i < AlignVertices(NumVertices); i++)
		outVertices[i].Zero();
	for (i = 0; i < numMaterialsStored; i++)
		Materials[i] = phMaterialMgr::GetInstance()->Load(tokenizer.GetStream());
	if (NumEdges == 0)
		Warningf("phBoundGeometry:Load - version 1.1, but no edges listed");
	if (readEdgeNormals)
		AllocateEdgeNormals();
	for (i = 0; i < NumEdges; i++) {
		edgeList[i].RefVertex1() = (unsigned short)tokenizer.GetInt();
		edgeList[i].RefVertex2() = (unsigned short)tokenizer.GetInt();
		if (readEdgeNormals) {
			Vector3 normal;
			tokenizer.GetVector(normal);
			EdgeNormals[i].Set(normal, -1.0f);
		}
	}
	for (i = 0; i < NumPolygons; i++) {
		int len = tokenizer.GetToken(type, sizeof(type));
		bool isQuad = strncmp(type, "quad", len) == 0;
		if (!isQuad && strncmp(type, "tri", len) != 0) {
			Quitf("phBoundGeom:Load() - Expecting 'tri' or 'quad'; found '%s'", type);
			return false;
		}
		if (!isQuad)
			tokenizer.GetByte();
		int v[4];
		v[0] = tokenizer.GetInt();
		v[1] = tokenizer.GetInt();
		v[2] = tokenizer.GetInt();
		if (isQuad)
			v[3] = tokenizer.GetInt();
		int material;
		int edgeNums[4];
		edgeNums[0] = tokenizer.GetInt();
		edgeNums[1] = tokenizer.GetInt();
		edgeNums[2] = tokenizer.GetInt();
		material = tokenizer.GetInt();
		if (isQuad) {
			edgeNums[3] = tokenizer.GetInt();
			// A last corner of 0 means a triangle, so a quad must not end with vertex 0.
			if (v[3] != 0) {
				polys[i].InitQuad((unsigned short)v[0], (unsigned short)v[1], (unsigned short)v[2], (unsigned short)v[3], Vertices);
				polys[i].SetEdge(0, (unsigned short)edgeNums[0]);
				polys[i].SetEdge(1, (unsigned short)edgeNums[1]);
				polys[i].SetEdge(2, (unsigned short)edgeNums[2]);
				polys[i].SetEdge(3, (unsigned short)edgeNums[3]);
			} else {
				polys[i].InitQuad((unsigned short)v[1], (unsigned short)v[2], (unsigned short)v[3], (unsigned short)v[0], Vertices);
				polys[i].SetEdge(0, (unsigned short)edgeNums[1]);
				polys[i].SetEdge(1, (unsigned short)edgeNums[2]);
				polys[i].SetEdge(2, (unsigned short)edgeNums[3]);
				polys[i].SetEdge(3, (unsigned short)edgeNums[0]);
			}
		} else {
			polys[i].InitTriangle((unsigned short)v[0], (unsigned short)v[1], (unsigned short)v[2], Vertices);
			polys[i].SetEdge(0, (unsigned short)edgeNums[0]);
			polys[i].SetEdge(1, (unsigned short)edgeNums[1]);
			polys[i].SetEdge(2, (unsigned short)edgeNums[2]);
		}
		if (NumMaterials > 0)
			polys[i].SetMaterial((unsigned char)material);
		if (readEdgeNormals) {
			Vector3 normal;
			float cosine;
			for (j = polys[i].GetNumVertices() - 1; j >= 0; j--) {
				EdgeNormals[edgeNums[j]].Get(normal, cosine);
				if (cosine < -0.5f)
					EdgeNormals[edgeNums[j]].SetCosine(normal.Dot(polys[i].GetNormal()));
			}
		}
	}
	RemoveBadPolygons();
	return true;
}

// 0x005B07E0
bool phBoundGeometry::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("verts: ");
	tokenizer.Put(NumVertices);
	tokenizer.PutDelimiter("\n");
	if (NumVertices == 0)
		return true;
	if (IsCentroidSet()) {
		tokenizer.PutDelimiter("cg: ");
		tokenizer.Put(Centroid);
		tokenizer.PutDelimiter("\n");
	}
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("materials: ");
	tokenizer.Put(NumMaterials);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("edges: ");
	tokenizer.Put(NumEdges);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("polys: ");
	tokenizer.Put(NumPolygons);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("readedgenormals: ");
	tokenizer.Put(1);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	int i;
	for (i = 0; i < NumVertices; i++) {
		Vector3 vertex(GetVertex(i));
		tokenizer.PutDelimiter("v ");
		tokenizer.Put(vertex.x);
		tokenizer.Put(vertex.y);
		tokenizer.Put(vertex.z);
		tokenizer.PutDelimiter("\n");
	}
	tokenizer.PutDelimiter("\n");
	for (i = 0; i < NumMaterials; i++) {
		phMaterial *material = GetMaterialByIndex(i);
		material->Save(tokenizer);
		tokenizer.PutDelimiter("\n");
	}
	if (Unknown84 != -1) {
		tokenizer.PutDelimiter("vertedgematerial: ");
		tokenizer.Put(Unknown84);
		tokenizer.PutDelimiter("\n\n");
	}
	for (i = 0; i < NumEdges; i++) {
		phPolyPair edge(GetEdge(i));
		tokenizer.PutDelimiter("edge ");
		tokenizer.Put(edge.GetVertex1());
		tokenizer.Put(edge.GetVertex2());
		tokenizer.Put(phBoundPolygonal::GetEdgeNormal(i));
		tokenizer.PutDelimiter("\n");
	}
	tokenizer.PutDelimiter("\n");
	for (i = 0; i < NumPolygons; i++) {
		phPolygon polygon(GetPolygon(i));
		if (polygon.GetNumVertices() == 3) {
			tokenizer.PutDelimiter("tri ");
			tokenizer.Put(polygon.GetVertexIndex(0));
			tokenizer.Put(polygon.GetVertexIndex(1));
			tokenizer.Put(polygon.GetVertexIndex(2));
			tokenizer.Put(polygon.GetMaterial());
			tokenizer.Put(polygon.GetEdge(0));
			tokenizer.Put(polygon.GetEdge(1));
			tokenizer.Put(polygon.GetEdge(2));
			tokenizer.PutDelimiter("\n");
		} else if (polygon.GetNumVertices() == 4) {
			tokenizer.PutDelimiter("quad ");
			tokenizer.Put(polygon.GetVertexIndex(0));
			tokenizer.Put(polygon.GetVertexIndex(1));
			tokenizer.Put(polygon.GetVertexIndex(2));
			tokenizer.Put(polygon.GetVertexIndex(3));
			tokenizer.Put(polygon.GetMaterial());
			tokenizer.Put(polygon.GetEdge(0));
			tokenizer.Put(polygon.GetEdge(1));
			tokenizer.Put(polygon.GetEdge(2));
			tokenizer.Put(polygon.GetEdge(3));
			tokenizer.PutDelimiter("\n");
		}
	}
	tokenizer.PutDelimiter("\n");
	return true;
}

// Returns 1, or a negative number for an error.
// 0x005B0E60
int phBoundGeometry::LoadBinary(Stream *stream, const Vector3 *scale)
{
	memUseHeap heap(3);
	stream->ReadByte(&Version, 1);
	stream->ReadInt(&NumVertices, 1);
	int numMaterials;
	stream->ReadInt(&numMaterials, 1);
	NumMaterials = (unsigned char)numMaterials;
	stream->ReadInt(&NumPolygons, 1);
	Init(NumVertices, NumMaterials, NumEdges, NumPolygons);
	Vector3 *vertices = Vertices;
	stream->ReadFloat(vertices, NumVertices * 3);
	int i;
	for (i = NumVertices; i < AlignVertices(NumVertices); i++)
		vertices[i].Zero();
	if (scale) {
		for (i = 0; i < NumVertices; i++)
			vertices[i].Multiply(*scale);
	}
	for (i = 0; i < NumMaterials; i++)
		Materials[i] = phMaterialMgr::GetInstance()->Load(stream);
	phPolygon *polygons = Polygons;
	for (i = 0; i < NumPolygons; i++) {
		unsigned short v[4];
		stream->ReadShort(v, 4);
		polygons[i].SetVertex(0, v[0]);
		polygons[i].SetVertex(1, v[1]);
		polygons[i].SetVertex(2, v[2]);
		polygons[i].SetVertex(3, v[3]);
		polygons[i].CalculateNormal(Vertices);
		unsigned short material;
		stream->ReadShort(&material, 1);
		if (material > 255) {
			Errorf("phBoundGeometry::LoadBinary - material>255 for poly %d", i);
			return -1;
		}
		if (material >= NumMaterials) {
			// The first number is a vertex, not the material.
			Errorf("phBoundGeometry::LoadBinary - material>=NumMaterials (%d,%d) on poly %d", v[0], NumMaterials, i);
			return -2;
		}
		polygons[i].Material = (unsigned char)material;
		if (polygons[i].Normal.Length2() < 0.9f) {
			Warningf("phBoundGeometry::LoadBinary - Polygon %i has a non-unit normal vector", i);
			if (Polygons[i].IsQuad()) {
				Warningf(" verts (%d,%d,%d,%d)", v[0], v[1], v[2], v[3]);
				Warningf(" 0(%.1f,%.1f,%.1f) 1(%.1f,%.1f,%.1f) 2(%.1f,%.1f,%.1f) 3(%.1f,%.1f,%.1f)", Vertices[v[0]].x, Vertices[v[0]].y,
					Vertices[v[0]].z, Vertices[v[1]].x, Vertices[v[1]].y, Vertices[v[1]].z, Vertices[v[2]].x, Vertices[v[2]].y,
					Vertices[v[2]].z, Vertices[v[3]].x, Vertices[v[3]].y, Vertices[v[3]].z);
			} else {
				Warningf(" verts (%d,%d,%d)", v[0], v[1], v[2]);
				Warningf(" 0(%.1f,%.1f,%.1f) 1(%.1f,%.1f,%.1f) 2(%.1f,%.1f,%.1f)", Vertices[v[0]].x, Vertices[v[0]].y, Vertices[v[0]].z,
					Vertices[v[1]].x, Vertices[v[1]].y, Vertices[v[1]].z, Vertices[v[2]].x, Vertices[v[2]].y, Vertices[v[2]].z);
			}
			i--;
			NumPolygons--;
		}
	}
	stream->Close();
	PostLoadCompute();
	if (IsOffset)
		SetCentroid(Offset);
	return 1;
}

// 0x005B1290
void phBoundGeometry::ComputeEdges()
{
	phPolyPair *oldEdges = Edges;
	int numNew = 0;
	int maxNew = NumPolygons * 3;
	for (int i = NumPolygons - 1; i >= 0; i--)
		maxNew += Polygons[i].GetNumVertices() >> 2;
	phPolyPair *newEdges = NEW phPolyPair[maxNew];
	for (int i = 0; i < NumPolygons; i++) {
		int numVertices = Polygons[i].GetNumVertices();
		int last = Polygons[i].GetVertexIndex(numVertices - 1);
		for (int j = 0; j < numVertices; j++) {
			int vertex = Polygons[i].GetVertexIndex(j);
			if (EdgeInList(last, vertex, numNew, newEdges) < 0 && EdgeInList(last, vertex, NumEdges, Edges) < 0) {
				newEdges[numNew++].Set(last, vertex);
			}
			last = vertex;
		}
	}
	if (numNew > 0) {
		phPolyPair *edges = NEW phPolyPair[NumEdges + numNew];
		int i;
		for (i = 0; i < NumEdges; i++)
			edges[i] = Edges[i];
		for (int j = 0; j < numNew; i++, j++)
			edges[i] = newEdges[j];
		delete[] oldEdges;
		Edges = edges;
	}
	delete[] newEdges;
	NumEdges += numNew;
}

// 0x005B14D0
void phBoundGeometry::ComputeEdgeNormals()
{
	if (NumEdges == 0)
		return;
	if (EdgeNormals) {
		Warningf("phBoundGeom:ComputeEdgeNormals called twice!\n");
		return;
	}
	AllocateEdgeNormals();
	CalculateEdgeNormals();
}

// 0x005B1510
void phBoundGeometry::PostLoadCompute()
{
	ComputeEdges();
	ComputeEdgeNums();
	if (!EdgeNormals)
		ComputeEdgeNormals();
	CalculateExtents();
}

// 0x005B1550
bool phBoundGeometry::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	memUseHeap loadHeap(3);
	int i, j;
	char type[256];
	tokenizer.MatchIToken("verts:");
	NumVertices = tokenizer.GetInt();
	if (NumVertices == 0) {
		if (phConfig::IsDebugFlagOn(phConfig::DEBUG_EMPTY))
			Warningf("phBoundGeom:Load(token,version) found zero vertices in bound");
		CalculateExtents();
		return true;
	}
	if (tokenizer.CheckToken("centroid:")) {
		Vector3 centroid;
		tokenizer.GetVector(centroid);
		Warningf("phBoundGeometry::Load_v110(%s) -- 'centroid:' not supported", tokenizer.GetName());
	}
	bool gotCG = false;
	if (tokenizer.CheckToken("cg:")) {
		Vector3 cg;
		tokenizer.GetVector(cg);
		SetCentroid(cg);
		gotCG = true;
	}
	tokenizer.MatchIToken("materials:");
	int numMaterialsStored = tokenizer.GetInt();
	tokenizer.MatchIToken("edges:");
	NumEdges = tokenizer.GetInt();
	tokenizer.MatchIToken("polys:");
	NumPolygons = tokenizer.GetInt();
	if (NumPolygons == 0) {
		Warningf("phBoundGeom:Load() - found zero polygons in bound file");
		return false;
	}
	bool readEdgeNormals;
	if (tokenizer.CheckIToken("readedgenormals:"))
		readEdgeNormals = tokenizer.GetInt() == 1 ? true : false;
	else
		readEdgeNormals = false;
	if (numMaterialsStored == 0)
		Init(NumVertices, 1, NumEdges, NumPolygons);
	else
		Init(NumVertices, numMaterialsStored, NumEdges, NumPolygons);
	Vector3 *outVertices = Vertices;
	phPolyPair *edgeList = Edges;
	phPolygon *polys = Polygons;
	if (numMaterialsStored == 0)
		Materials[0] = phMaterialMgr::GetInstance()->GetDefault();
	for (i = 0; i < NumVertices; i++) {
		tokenizer.MatchIToken("v");
		outVertices[i].x = tokenizer.GetFloat();
		outVertices[i].y = tokenizer.GetFloat();
		outVertices[i].z = tokenizer.GetFloat();
	}
	for (i = NumVertices; i < AlignVertices(NumVertices); i++)
		outVertices[i].Zero();
	for (i = 0; i < numMaterialsStored; i++)
		Materials[i] = phMaterialMgr::GetInstance()->Load(tokenizer);
	if (tokenizer.CheckToken("vertedgematerial:"))
		Unknown84 = tokenizer.GetInt();
	if (NumEdges == 0)
		Warningf("phBoundGeometry:Load - version 1.1, but no edges listed");
	if (readEdgeNormals)
		AllocateEdgeNormals();
	for (i = 0; i < NumEdges; i++) {
		tokenizer.MatchIToken("edge");
		edgeList[i].RefVertex1() = (unsigned short)tokenizer.GetInt();
		edgeList[i].RefVertex2() = (unsigned short)tokenizer.GetInt();
		if (readEdgeNormals) {
			Vector3 normal;
			tokenizer.GetVector(normal);
			EdgeNormals[i].Set(normal, -1.0f);
		}
	}
	for (i = 0; i < NumPolygons; i++) {
		tokenizer.GetToken(type, sizeof(type));
		bool isQuad = strcmp(type, "quad") == 0;
		if (!isQuad && strcmp(type, "tri") != 0) {
			Quitf("phBoundGeom:Load() - Expecting 'tri' or 'quad'; found '%s'", type);
			return false;
		}
		int v[4];
		v[0] = tokenizer.GetInt();
		v[1] = tokenizer.GetInt();
		v[2] = tokenizer.GetInt();
		if (isQuad)
			v[3] = tokenizer.GetInt();
		int material;
		int edgeNums[4];
		material = tokenizer.GetInt();
		edgeNums[0] = tokenizer.GetInt();
		edgeNums[1] = tokenizer.GetInt();
		edgeNums[2] = tokenizer.GetInt();
		if (isQuad) {
			edgeNums[3] = tokenizer.GetInt();
			// A last corner of 0 means a triangle, so a quad must not end with vertex 0.
			if (v[3] != 0) {
				polys[i].InitQuad((unsigned short)v[0], (unsigned short)v[1], (unsigned short)v[2], (unsigned short)v[3], Vertices);
				polys[i].SetEdge(0, (unsigned short)edgeNums[0]);
				polys[i].SetEdge(1, (unsigned short)edgeNums[1]);
				polys[i].SetEdge(2, (unsigned short)edgeNums[2]);
				polys[i].SetEdge(3, (unsigned short)edgeNums[3]);
			} else {
				polys[i].InitQuad((unsigned short)v[1], (unsigned short)v[2], (unsigned short)v[3], (unsigned short)v[0], Vertices);
				polys[i].SetEdge(0, (unsigned short)edgeNums[1]);
				polys[i].SetEdge(1, (unsigned short)edgeNums[2]);
				polys[i].SetEdge(2, (unsigned short)edgeNums[3]);
				polys[i].SetEdge(3, (unsigned short)edgeNums[0]);
			}
		} else {
			polys[i].InitTriangle((unsigned short)v[0], (unsigned short)v[1], (unsigned short)v[2], Vertices);
			polys[i].SetEdge(0, (unsigned short)edgeNums[0]);
			polys[i].SetEdge(1, (unsigned short)edgeNums[1]);
			polys[i].SetEdge(2, (unsigned short)edgeNums[2]);
		}
		if (NumMaterials > 0)
			polys[i].SetMaterial((unsigned char)material);
		if (readEdgeNormals) {
			Vector3 normal;
			float cosine;
			for (j = polys[i].GetNumVertices() - 1; j >= 0; j--) {
				EdgeNormals[edgeNums[j]].Get(normal, cosine);
				if (cosine < -0.5f)
					EdgeNormals[edgeNums[j]].SetCosine(normal.Dot(polys[i].GetNormal()));
			}
		}
	}
	RemoveBadPolygons();
	if (!readEdgeNormals)
		ComputeEdgeNormals();
	CalculateExtents();
	if (!gotCG && IsOffset)
		SetCentroid(Offset);
	return true;
}

// The older copy of LoadASCII_v110: only LoadAscii uses it.
// 0x005B1FE0
bool phBoundGeometry::Load(datBaseTokenizer &tokenizer, int version)
{
	memUseHeap loadHeap(3);
	bool readEdgeNormals;
	phPolyPair *edgeList;
	phPolygon *polys;
	Vector3 *outVertices;
	if (version == 110) {
		int i, j;
		char type[256];
		tokenizer.MatchIToken("verts:");
		NumVertices = tokenizer.GetInt();
		if (NumVertices == 0) {
			if (phConfig::IsDebugFlagOn(phConfig::DEBUG_EMPTY))
				Warningf("phBoundGeom:Load(token,version) found zero vertices in bound");
			return false;
		}
		if (tokenizer.CheckToken("centroid:")) {
			Vector3 centroid;
			tokenizer.GetVector(centroid);
			Warningf("phBoundGeometry::Load_v110(%s) -- 'centroid:' not supported", tokenizer.GetName());
		}
		if (tokenizer.CheckToken("cg:")) {
			Vector3 cg;
			tokenizer.GetVector(cg);
			SetCentroid(cg);
		} else if (IsOffset)
			SetCentroid(Offset);
		tokenizer.MatchIToken("materials:");
		int numMaterialsStored = tokenizer.GetInt();
		tokenizer.MatchIToken("edges:");
		NumEdges = tokenizer.GetInt();
		tokenizer.MatchIToken("polys:");
		NumPolygons = tokenizer.GetInt();
		if (NumPolygons == 0) {
			Warningf("phBoundGeom:Load() - found zero polygons in bound file");
			return false;
		}
		if (tokenizer.CheckIToken("readedgenormals:"))
			readEdgeNormals = tokenizer.GetInt() == 1 ? true : false;
		else
			readEdgeNormals = false;
		if (numMaterialsStored == 0)
			Init(NumVertices, 1, NumEdges, NumPolygons);
		else
			Init(NumVertices, numMaterialsStored, NumEdges, NumPolygons);
		outVertices = Vertices;
		edgeList = Edges;
		polys = Polygons;
		if (numMaterialsStored == 0) {
			Materials[0] = phMaterialMgr::GetInstance()->GetDefault();
			NumMaterials = 1;
		}
		for (i = 0; i < NumVertices; i++) {
			tokenizer.MatchIToken("v");
			outVertices[i].x = tokenizer.GetFloat();
			outVertices[i].y = tokenizer.GetFloat();
			outVertices[i].z = tokenizer.GetFloat();
		}
		for (i = NumVertices; i < AlignVertices(NumVertices); i++)
			outVertices[i].Zero();
		for (i = 0; i < numMaterialsStored; i++)
			Materials[i] = phMaterialMgr::GetInstance()->Load(tokenizer);
		if (NumEdges == 0)
			Warningf("phBoundGeometry:Load - version 1.1, but no edges listed");
		if (readEdgeNormals)
			AllocateEdgeNormals();
		for (i = 0; i < NumEdges; i++) {
			tokenizer.MatchIToken("edge");
			edgeList[i].RefVertex1() = (unsigned short)tokenizer.GetInt();
			edgeList[i].RefVertex2() = (unsigned short)tokenizer.GetInt();
			if (readEdgeNormals) {
				Vector3 normal;
				tokenizer.GetVector(normal);
				EdgeNormals[i].Set(normal, -1.0f);
			}
		}
		for (i = 0; i < NumPolygons; i++) {
			tokenizer.GetToken(type, sizeof(type));
			bool isQuad = strcmp(type, "quad") == 0;
			if (!isQuad && strcmp(type, "tri") != 0) {
				Quitf("phBoundGeom:Load() - Expecting 'tri' or 'quad'; found '%s'", type);
				return false;
			}
			int v[4];
			v[0] = tokenizer.GetInt();
			v[1] = tokenizer.GetInt();
			v[2] = tokenizer.GetInt();
			if (isQuad)
				v[3] = tokenizer.GetInt();
			int material;
			int edgeNums[4];
			material = tokenizer.GetInt();
			edgeNums[0] = tokenizer.GetInt();
			edgeNums[1] = tokenizer.GetInt();
			edgeNums[2] = tokenizer.GetInt();
			if (isQuad) {
				edgeNums[3] = tokenizer.GetInt();
				// A last corner of 0 means a triangle, so a quad must not end with vertex 0.
				if (v[3] != 0) {
					polys[i].InitQuad((unsigned short)v[0], (unsigned short)v[1], (unsigned short)v[2], (unsigned short)v[3], Vertices);
					polys[i].SetEdge(0, (unsigned short)edgeNums[0]);
					polys[i].SetEdge(1, (unsigned short)edgeNums[1]);
					polys[i].SetEdge(2, (unsigned short)edgeNums[2]);
					polys[i].SetEdge(3, (unsigned short)edgeNums[3]);
				} else {
					polys[i].InitQuad((unsigned short)v[1], (unsigned short)v[2], (unsigned short)v[3], (unsigned short)v[0], Vertices);
					polys[i].SetEdge(0, (unsigned short)edgeNums[1]);
					polys[i].SetEdge(1, (unsigned short)edgeNums[2]);
					polys[i].SetEdge(2, (unsigned short)edgeNums[3]);
					polys[i].SetEdge(3, (unsigned short)edgeNums[0]);
				}
			} else {
				polys[i].InitTriangle((unsigned short)v[0], (unsigned short)v[1], (unsigned short)v[2], Vertices);
				polys[i].SetEdge(0, (unsigned short)edgeNums[0]);
				polys[i].SetEdge(1, (unsigned short)edgeNums[1]);
				polys[i].SetEdge(2, (unsigned short)edgeNums[2]);
			}
			if (NumMaterials > 0)
				polys[i].SetMaterial((unsigned char)material);
			if (readEdgeNormals) {
				for (j = polys[i].GetNumVertices() - 1; j >= 0; j--) {
					Vector3 normal;
					float cosine;
					EdgeNormals[edgeNums[j]].Get(normal, cosine);
					if (cosine < -0.5f)
						EdgeNormals[edgeNums[j]].SetCosine(normal.Dot(polys[i].GetNormal()));
				}
			}
			if (polys[i].GetNormal().Length2() < 0.9f) {
				Warningf("phBoundGeom:Load(ASCII token) - Polygon %i has a non-unit normal", i);
				if (Polygons[i].GetNumVertices() == 4) {
					Warningf(" verts (%d,%d,%d,%d)", v[0], v[1], v[2], v[3]);
					Warningf(" 0(%.1f,%.1f,%.1f) 1(%.1f,%.1f,%.1f) 2(%.1f,%.1f,%.1f) 3(%.1f,%.1f,%.1f)", Vertices[v[0]].x, Vertices[v[0]].y,
						Vertices[v[0]].z, Vertices[v[1]].x, Vertices[v[1]].y, Vertices[v[1]].z, Vertices[v[2]].x, Vertices[v[2]].y,
						Vertices[v[2]].z, Vertices[v[3]].x, Vertices[v[3]].y, Vertices[v[3]].z);
				} else {
					Warningf(" verts (%d,%d,%d)", v[0], v[1], v[2]);
					Warningf(" 0(%.1f,%.1f,%.1f) 1(%.1f,%.1f,%.1f) 2(%.1f,%.1f,%.1f)", Vertices[v[0]].x, Vertices[v[0]].y, Vertices[v[0]].z,
						Vertices[v[1]].x, Vertices[v[1]].y, Vertices[v[1]].z, Vertices[v[2]].x, Vertices[v[2]].y, Vertices[v[2]].z);
				}
				i--;
				NumPolygons--;
			}
		}
		if (!readEdgeNormals)
			ComputeEdgeNormals();
		CalculateExtents();
		if (IsOffset)
			SetCentroid(Offset);
		return true;
	}
	return false;
}

// 0x005B2D60
bool phBoundGeometry::LoadOldBinary(const char *name, const Vector3 *scale)
{
	Stream *stream = ASSETP->Open("bound", name, "bbnd", false, true);
	if (stream) {
		int error = LoadBinary(stream, scale);
		if (error > 0)
			return true;
		Errorf("phBoundGeometry:LoadBinary - error %d loading binary file", error);
		Errorf("                              while loading file '%s'", name);
		stream->Close();
	}
	return false;
}

// 0x005B2DD0
bool phBoundGeometry::LoadAscii(const char *name, const Vector3 *scale)
{
	Stream *stream;
	datAsciiTokenizer token;
	memUseHeap loadHeap(3);
	int i;
	char type[256];
	stream = ASSETP->Open("bound", name, "bnd", false, true);
	if (!stream)
		return false;
	token.Init(name, stream);
	const int stringLength = 30;
	char version[stringLength];
	token.MatchToken("version:");
	token.GetToken(version, stringLength);
	if (strcmp(version, "1.10") == 0 || strcmp(version, "1.1") == 0) {
		const int size = 30;
		char typeBuf[size];
		token.MatchToken("type:");
		token.GetToken(typeBuf, size);
		bool isLoaded;
		if (stricmp(typeBuf, "GEOMETRY") == 0)
			isLoaded = Load(token, 110);
		else
			isLoaded = false;
		stream->Close();
		return isLoaded;
	}
	if (strcmp(version, "1.01") != 0) {
		Errorf("phBoundGeometry:LoadAscii - Bad file version number: %s", version);
		stream->Close();
		return false;
	}
	token.MatchToken("verts:");
	NumVertices = token.GetInt();
	if (NumVertices == 0) {
		if (phConfig::IsDebugFlagOn(phConfig::DEBUG_EMPTY))
			Warningf("phBoundGeometry:LoadAscii - found zero vertices in %s.bnd.", name);
		stream->Close();
		return false;
	}
	token.MatchToken("materials:");
	int numMaterials = token.GetInt();
	NumMaterials = (unsigned char)numMaterials;
	token.MatchToken("edges:");
	NumEdges = token.GetInt();
	token.MatchToken("polys:");
	NumPolygons = token.GetInt();
	if (NumPolygons == 0) {
		Warningf("phBoundGeometry:LoadAscii - found zero polygons in %s.bnd.", name);
		stream->Close();
		return false;
	}
	Init(NumVertices, NumMaterials, NumEdges, NumPolygons);
	Vector3 *outVertices = Vertices;
	phPolyPair *edgeList = Edges;
	phPolygon *polys = Polygons;
	for (i = 0; i < NumVertices; i++) {
		token.MatchToken("v");
		outVertices[i].x = token.GetFloat();
		outVertices[i].y = token.GetFloat();
		outVertices[i].z = token.GetFloat();
		if (scale) {
			outVertices[i].x *= scale->x;
			outVertices[i].y *= scale->y;
			outVertices[i].z *= scale->z;
		}
	}
	for (i = NumVertices; i < AlignVertices(NumVertices); i++)
		outVertices[i].Zero();
	for (i = 0; i < NumMaterials; i++)
		Materials[i] = phMaterialMgr::GetInstance()->Load(token);
	for (i = 0; i < NumEdges; i++) {
		token.MatchToken("edge");
		edgeList[i].RefVertex1() = (unsigned short)token.GetInt();
		edgeList[i].RefVertex2() = (unsigned short)token.GetInt();
	}
	for (i = 0; i < NumPolygons; i++) {
		int v[4];
		int material;
		token.GetToken(type, sizeof(type));
		if (strcmp(type, "tri") == 0) {
			v[0] = token.GetInt();
			v[1] = token.GetInt();
			v[2] = token.GetInt();
			material = token.GetInt();
			polys[i].InitTriangle((unsigned short)v[0], (unsigned short)v[1], (unsigned short)v[2], Vertices);
			polys[i].SetMaterial((unsigned char)material);
		} else if (strcmp(type, "quad") == 0) {
			v[0] = token.GetInt();
			v[1] = token.GetInt();
			v[2] = token.GetInt();
			v[3] = token.GetInt();
			material = token.GetInt();
			if (v[3] != 0)
				polys[i].InitQuad((unsigned short)v[0], (unsigned short)v[1], (unsigned short)v[2], (unsigned short)v[3], Vertices);
			else
				polys[i].InitQuad((unsigned short)v[1], (unsigned short)v[2], (unsigned short)v[3], (unsigned short)v[0], Vertices);
			polys[i].SetMaterial((unsigned char)material);
		} else {
			stream->Close();
			Errorf("phBoundGeom:Load()- Expecting 'tri' or 'quad'; found '%s'", type);
			return false;
		}
		if (polys[i].GetNormal().Length2() < 0.9f) {
			Warningf("phBoundGeom:LoadAscii - Polygon %i has a non-unit normal", i);
			if (Polygons[i].GetNumVertices() == 4) {
				Warningf(" verts (%d,%d,%d,%d)", v[0], v[1], v[2], v[3]);
				Warningf(" 0(%.1f,%.1f,%.1f) 1(%.1f,%.1f,%.1f) 2(%.1f,%.1f,%.1f) 3(%.1f,%.1f,%.1f)", Vertices[v[0]].x, Vertices[v[0]].y,
					Vertices[v[0]].z, Vertices[v[1]].x, Vertices[v[1]].y, Vertices[v[1]].z, Vertices[v[2]].x, Vertices[v[2]].y,
					Vertices[v[2]].z, Vertices[v[3]].x, Vertices[v[3]].y, Vertices[v[3]].z);
			} else {
				Warningf(" verts (%d,%d,%d)", v[0], v[1], v[2]);
				Warningf(" 0(%.1f,%.1f,%.1f) 1(%.1f,%.1f,%.1f) 2(%.1f,%.1f,%.1f)", Vertices[v[0]].x, Vertices[v[0]].y, Vertices[v[0]].z,
					Vertices[v[1]].x, Vertices[v[1]].y, Vertices[v[1]].z, Vertices[v[2]].x, Vertices[v[2]].y, Vertices[v[2]].z);
			}
			i--;
			NumPolygons--;
		}
	}
	stream->Close();
	PostLoadCompute();
	if (IsOffset)
		SetCentroid(Offset);
	return true;
}

// 0x005B3B40
bool phBoundGeometry::LoadOldASCII(const char *name, const Vector3 *scale)
{
	if (ASSETP->Exists("bound", name, "bbnd"))
		return LoadOldBinary(name, scale);
	else
		return LoadAscii(name, scale);
}

// 0x005B3B90
void phBoundGeometry::Copy(const phBound *bound)
{
	const phBoundGeometry *other = (const phBoundGeometry *)bound;
	Vector3 *vertices = Vertices;
	phPolyPair *edges = Edges;
	phPolygon *polygons = Polygons;
	phMaterial **materials = Materials;
	phEdgeNormal *edgeNormals = EdgeNormals;
	*this = *other;
	if (phConfig::IsRefCountingEnabled())
		RefCount = 0;
	Vertices = vertices;
	Polygons = polygons;
	Edges = edges;
	Materials = materials;
	EdgeNormals = edgeNormals;
	int i;
	for (i = 0; i < NumVertices; i++)
		Vertices[i].Set(other->Vertices[i]);
	for (i = 0; i < NumEdges; i++) {
		Edges[i].Set(other->Edges[i]);
		EdgeNormals[i] = other->EdgeNormals[i];
	}
	for (i = 0; i < NumPolygons; i++)
		Polygons[i].Copy(other->Polygons[i]);
	for (i = 0; i < NumMaterials; i++)
		Materials[i] = other->Materials[i];
}
