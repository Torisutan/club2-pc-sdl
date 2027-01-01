// Names: see bound.h. #line gives an allocation its original line number, which the exe holds.
#include "bound.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "ph/material.h"
#include "ph/polygon.h"
#include <new.h>
#include <string.h>


// 0x0056C8F0
vehBound::vehBound()
{
#line 10
	Material = NEW lvlMaterial;
}

// 0x0056CD70
vehBound::vehBound(datResource &resource) : phBoundGeometry(resource)
{
	resource.Place(Material);
}

// 0x0056CE30
vehBound::vehBound(const vehBound &bound)
{
	*this = bound;
	if (phConfig::IsRefCountingEnabled())
		RefCount = 0;

#line 22
	Material = NEW lvlMaterial;
	Vertices = NEW Vector3[bound.NumVertices];
	Polygons = NEW phPolygon[bound.NumPolygons];
	Edges = NEW phPolyPair[bound.NumEdges];
	EdgeNormals = NEW phEdgeNormal[bound.NumEdges];
	Materials = NEW phMaterial *[bound.NumMaterials];

	int i;
	for (i = 0; i < NumVertices; i++)
		Vertices[i].Set(bound.Vertices[i]);
	for (i = 0; i < NumEdges; i++) {
		Edges[i].Set(bound.Edges[i]);
		EdgeNormals[i] = bound.EdgeNormals[i];
	}
	for (i = 0; i < NumPolygons; i++)
		Polygons[i].Copy(bound.Polygons[i]);
	SetMaterial(*Material);
}

// 0x0056CA10
vehBound::~vehBound()
{
	delete Material;
}

// 0x0056CA40
void vehBound::SetMaterial(const phMaterial &material)
{
	Material->Copy(material);
	for (int i = 0; i < NumMaterials; i++)
		Materials[i] = Material;
	Unknown84 = 0;
}

// 0x0056CA90
void vehBound::SetFriction(float friction)
{
	Material->SetFriction(friction);
}

// 0x0056CAA0
void vehBound::SetElasticity(float elasticity)
{
	Material->SetElasticity(elasticity);
}

// 0x0056CB70
bool vehBound::LoadFile(const char *name)
{
	bool loaded = true;
	Stream *stream = ASSETP->Open("bound", name, "bbnd", true, true);
	if (stream) {
		datBinTokenizer tokenizer;
		tokenizer.Init(name, stream);
		int version = tokenizer.GetInt();
		if (version == 110)
			LoadBinaryData(tokenizer, version);
		else {
			Warningf("phBound:Load - invalid boundgeometry '%s'", name);
			loaded = false;
		}
		stream->Close();
	} else {
		stream = ASSETP->Open("bound", name, "bnd", true, true);
		if (stream) {
			datAsciiTokenizer tokenizer;
			tokenizer.Init(name, stream);
			char token[30];
			tokenizer.MatchToken("version:");
			tokenizer.GetToken(token, sizeof(token));
			// For version 1.01 this function calls itself with the same file, which would never end.
			bool isOld;
			if (stricmp(token, "1.01") == 0)
				isOld = true;
			else if (stricmp(token, "1.1") == 0 || stricmp(token, "1.10") == 0)
				isOld = false;
			else {
				Warningf("phBound:Load - unknown version");
				return false;
			}
			if (isOld) {
				stream->Close();
				if (!LoadFile(name))
					return false;
			} else {
				tokenizer.MatchToken("type:");
				tokenizer.GetToken(token, sizeof(token));
				if (!LoadASCIIData(tokenizer, 110))
					loaded = false;
				stream->Close();
			}
		} else {
			Warningf("phBound:Load - couldn't open filename '%s'", name);
			loaded = false;
		}
	}
	if (loaded == true) {
		for (int i = 0; i < NumMaterials; i++)
			Materials[i] = Material;
		Unknown84 = 0;
	}
	return loaded;
}

// 0x0056CE10
static void PlaceBound(datResource &resource)
{
	phPolygon::IsLoading = true;
	new (resource.Data) vehBound(resource);
	phPolygon::IsLoading = false;
}

static datResourceType BoundType(MAKE_MAGIC('V', 'B', 'N', '0'), PlaceBound);

// 0x0056D050
vehBound *vehBound::Load(const char *name)
{
	vehBound *resource = (vehBound *)FUN_00614ef0(name, MAKE_MAGIC('V', 'B', 'N', '0'));
	if (resource) {
#line 87
		return NEW vehBound(*resource);
	}

#line 92
	vehBound *bound = NEW vehBound;
	if (bound->LoadFile(name))
		return bound;
	Errorf("static vehBound::Load(): File %s not found", name);
	delete bound;
	return 0;
}
