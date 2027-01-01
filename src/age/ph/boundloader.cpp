// The class and message names are from the exe, the other names are ours. #line gives an allocation its original line number, which
// the exe holds.
#include "ph/bound.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/hash.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/tokenizer.h"
#include "memory/allocator.h"
#include "ph/boundbox.h"
#include "ph/boundforcefield.h"
#include "ph/boundoctree.h"
#include "ph/boundotgrid.h"
#include "ph/boundsphere.h"
#include "ph/boundterrain.h"
#include "ph/polygon.h"
#include <new.h>
#include <string.h>


// 0x0059D7E0
phBound *phBound::Create(int type)
{
	switch (type) {
	case SPHERE:
#line 31
		return NEW phBoundSphere(1.0f);
	case HOTDOG:
#line 35
		return NEW phBoundHotdog;
	case BOX:
#line 47
		return NEW phBoundBox;
	case GEOMETRY:
#line 51
		return NEW phBoundGeometry;
	case TERRAIN:
#line 55
		return NEW phBoundTerrain;
	case TERRAIN6:
#line 59
		return NEW phBoundTerrain6;
	case TERRAINOCTREE:
#line 63
		return NEW phBoundTerrainOctree;
	case TERRAINOCTREE8:
#line 67
		return NEW phBoundTerrainOctree8;
	case OCTREE:
#line 71
		return NEW phBoundOctree;
	case QUADTREE:
#line 75
		return NEW phBoundQuadtree;
	case OTGRID:
#line 79
		return NEW phBoundOTGrid;
	case FORCESPHERE:
#line 83
		return NEW phBoundForceField;
	case COMPOSITE:
#line 87
		return NEW phBoundComposite(0);
	}
	return 0;
}

// 0x0059D9F0
phBound *phBound::LoadASCII(datBaseTokenizer &tokenizer)
{
	char type[30];
	tokenizer.MatchToken("version:");
	tokenizer.GetToken(type, sizeof(type));
	if (stricmp(type, "1.01") != 0) {
		if (stricmp(type, "1.1") != 0 && stricmp(type, "1.10") != 0) {
			Warningf("phBound:Load - unknown version");
			return 0;
		}
		tokenizer.MatchToken("type:");
		tokenizer.GetToken(type, sizeof(type));
		memUseHeap heap(3);
		phBound *bound;
		if (stricmp(type, "BOX") == 0)
#line 356
			bound = NEW phBoundBox;
		else if (stricmp(type, "SPHERE") == 0)
#line 360
			bound = NEW phBoundSphere(1.0f);
		else if (stricmp(type, "GEOMETRY") == 0)
#line 364
			bound = NEW phBoundGeometry;
		else if (stricmp(type, "HOTDOG") == 0)
#line 368
			bound = NEW phBoundHotdog;
		else if (stricmp(type, "OCTREE") == 0)
#line 372
			bound = NEW phBoundOctree;
		else if (stricmp(type, "QUADTREE") == 0)
#line 376
			bound = NEW phBoundQuadtree;
		else if (stricmp(type, "OTGRID") == 0)
#line 380
			bound = NEW phBoundOTGrid;
		else {
			Warningf("phBound:Load - unknown type '%s'", type);
			return 0;
		}
		if (bound && !bound->LoadASCIIData(tokenizer, 110)) {
			delete bound;
			bound = 0;
		}
		return bound;
	}
	Warningf("phBound:Load - unknown file version");
	return 0;
}

// 0x0059DCB0
void WriteHeader_110(datBaseTokenizer &tokenizer, const phBound *bound)
{
	tokenizer.PutDelimiter("version: 1.10\n");
	switch (bound->GetType()) {
	case phBound::SPHERE:
		tokenizer.Put("type: sphere\n", 0);
		break;
	case phBound::HOTDOG:
		tokenizer.Put("type: hotdog\n", 0);
		break;
	case phBound::BOX:
		tokenizer.Put("type: box\n", 0);
		break;
	case phBound::OCTREE:
		tokenizer.Put("type: octree\n", 0);
		break;
	case phBound::QUADTREE:
		tokenizer.Put("type: quadtree\n", 0);
		break;
	case phBound::GEOMETRY:
		tokenizer.Put("type: geometry\n", 0);
		break;
	case phBound::OTGRID:
	case phBound::UNKNOWN19:
		tokenizer.Put("type: otgrid\n", 0);
		break;
	case phBound::SPLINEROAD:
		tokenizer.Put("type: splineroad\n", 0);
		break;
	case phBound::COMPOSITE:
		tokenizer.Put("type: composite\n", 0);
		break;
	default:
		Quitf("WriteHeader_110: unknown bound type");
	}
}

// 0x0059DDE0
bool phBound::SaveASCII(datBaseTokenizer &tokenizer, phBound *bound, int version)
{
	if (version != 110) {
		Warningf("phBound:Save ASCII - unknown version");
		return false;
	}
	WriteHeader_110(tokenizer, bound);
	return bound->SaveASCIIData(tokenizer, 110);
}

// The bounds that are loaded, by name. They are only kept if there is a table, and nothing makes one.
static HashTable *Bounds;

// 0x0059DE20
bool FindBound(const char *name, phBound **bound)
{
	if (Bounds->Access(name, (const void **)bound))
		return true;
	Bounds->Insert(name, 0);
	return false;
}

// 0x0059DE50
void AddBound(const char *name, phBound *bound)
{
	Bounds->Delete(name);
	Bounds->Insert(name, bound);
}

// 0x0059DE80
void phBound::PlaceBound(datResource &resource, int offset)
{
	switch (((phBound *)(resource.Data + offset))->GetType()) {
	case SPHERE:
		new (resource.Data + offset) phBoundSphere(resource);
		break;
	case HOTDOG:
		new (resource.Data + offset) phBoundHotdog(resource);
		break;
	case BOX:
		new (resource.Data + offset) phBoundBox(resource);
		break;
	case GEOMETRY:
		new (resource.Data + offset) phBoundGeometry(resource);
		break;
	case OCTREE:
		new (resource.Data + offset) phBoundOctree(resource);
		break;
	case QUADTREE:
		new (resource.Data + offset) phBoundQuadtree(resource);
		break;
	case OTGRID:
		new (resource.Data + offset) phBoundOTGrid(resource);
		break;
	case TERRAINOCTREE:
		new (resource.Data + offset) phBoundTerrainOctree(resource);
		break;
	case TERRAINOCTREE8:
		new (resource.Data + offset) phBoundTerrainOctree8(resource);
		break;
	case COMPOSITE:
		new (resource.Data + offset) phBoundComposite(resource);
		break;
	}
}

// 0x0059DF50
phBound *LoadBoundFile(const char *name)
{
	phBound *bound;
	Stream *stream = ASSETP->Open("bound", name, "bbnd", true, true);
	if (stream) {
		datBinTokenizer tokenizer;
		tokenizer.Init(name, stream);
		if (tokenizer.GetInt() != 110) {
			stream->Close();
#line 156
			phBoundGeometry *geometry = NEW phBoundGeometry;
			if (!geometry->LoadOldBinary(name, 0)) {
				delete geometry;
				geometry = 0;
				Warningf("phBound:Load - invalid binary boundgeometry '%s'", name);
			}
			bound = geometry;
		} else {
			switch (tokenizer.GetInt()) {
			case phBound::SPHERE:
#line 177
				bound = NEW phBoundSphere(1.0f);
				break;
			case phBound::HOTDOG:
#line 180
				bound = NEW phBoundHotdog;
				break;
			case phBound::BOX:
#line 183
				bound = NEW phBoundBox;
				break;
			case phBound::GEOMETRY:
#line 186
				bound = NEW phBoundGeometry;
				break;
			case phBound::OCTREE:
#line 189
				bound = NEW phBoundOctree;
				break;
			default:
				Warningf("phBound:Load - unknown type");
				stream->Close();
				return 0;
			}
			if (!bound->LoadBinaryData(tokenizer, 110)) {
				delete bound;
				bound = 0;
			}
			stream->Close();
		}
	} else {
		stream = ASSETP->Open("bound", name, "bnd", true, true);
		if (stream) {
			datAsciiTokenizer tokenizer;
			tokenizer.Init(name, stream);
			char type[30];
			tokenizer.MatchToken("version:");
			tokenizer.GetToken(type, sizeof(type));
			bool isOld;
			if (stricmp(type, "1.01") == 0)
				isOld = true;
			else if (stricmp(type, "1.1") == 0 || stricmp(type, "1.10") == 0)
				isOld = false;
			else {
				Warningf("phBound:Load - unknown version");
				return 0;
			}
			if (isOld) {
				stream->Close();
#line 238
				phBoundGeometry *geometry = NEW phBoundGeometry;
				if (!geometry->LoadOldASCII(name, 0)) {
					delete geometry;
					return 0;
				}
				bound = geometry;
			} else {
				tokenizer.MatchToken("type:");
				tokenizer.GetToken(type, sizeof(type));
				if (stricmp(type, "SPHERE") == 0)
#line 253
					bound = NEW phBoundSphere(1.0f);
				else if (stricmp(type, "HOTDOG") == 0)
#line 257
					bound = NEW phBoundHotdog;
				else if (stricmp(type, "BOX") == 0)
#line 261
					bound = NEW phBoundBox;
				else if (stricmp(type, "GEOMETRY") == 0)
#line 265
					bound = NEW phBoundGeometry;
				else if (stricmp(type, "OCTREE") == 0)
#line 269
					bound = NEW phBoundOctree;
				else if (stricmp(type, "QUADTREE") == 0)
#line 273
					bound = NEW phBoundQuadtree;
				else if (stricmp(type, "OTGRID") == 0)
#line 277
					bound = NEW phBoundOTGrid;
				else if (stricmp(type, "FORCESPHERE") == 0)
#line 281
					bound = NEW phBoundForceField;
				else if (stricmp(type, "COMPOSITE") == 0)
#line 285
					bound = NEW phBoundComposite(0);
				else {
					Warningf("phBound:Load - unknown type '%s'", type);
					return 0;
				}
				if (bound && !bound->LoadASCIIData(tokenizer, 110)) {
					delete bound;
					bound = 0;
				}
				stream->Close();
				return bound;
			}
		} else {
			if (phConfig::IsDebugOn(5))
				Warningf("phBound:Load - couldn't open filename '%s'", name);
			bound = 0;
		}
	}
	return bound;
}

// 0x0059E540
void PlaceBoundResource(datResource &resource)
{
	phPolygon::IsLoading = true;
	phBound::PlaceBound(resource, 0);
	phPolygon::IsLoading = false;
}

static datResourceType BoundType(MAKE_MAGIC('B', 'N', 'D', '0'), PlaceBoundResource);

// 0x0059E560
phBound *LoadBound(const char *name)
{
	memUseHeap heap(3);
	phBound *found;
	if (Bounds && FindBound(name, &found))
		return found;
	phBound *bound = (phBound *)FUN_00614ef0(name, MAKE_MAGIC('B', 'N', 'D', '0'));
	if (bound)
		return bound;
	bound = LoadBoundFile(name);
	if (Bounds && bound)
		AddBound(name, bound);
	return bound;
}
