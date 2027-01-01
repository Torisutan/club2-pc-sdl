#include "ph/surface.h"
#include "core/new.h"
#include <new.h>
#include "data/resource.h"
#include "data/tokenizer.h"
#include <string.h>


lvlMaterial *lvlMaterialMgr::Default;

// 0x005CDAA0
lvlMaterial::lvlMaterial()
{
	Type = SURFACE;
	SetFriction(1.0f);
	SetElasticity(0.5f);
	Drag = 0.0f;
	Width = 1.0f;
	Height = 0.0f;
	Depth = 0.0f;
	PtxIndex[0] = -1;
	PtxIndex[1] = -1;
	PtxThreshold[0] = 0.25f;
	PtxThreshold[1] = 0.5f;
	SndFx = 0;
	Unknown52 = 0;
}

// 0x005CE020
lvlMaterial::lvlMaterial(datResource &resource) : phMaterialSound(resource)
{
}

// 0x005CDB10
lvlMaterial::~lvlMaterial()
{
}

// 0x005CDDB0
void lvlMaterial::Copy(const phMaterial &material)
{
	phMaterialSound::Copy(material);
	if (material.Type >= SURFACE) {
		const lvlMaterial &surface = (const lvlMaterial &)material;
		Drag = surface.Drag;
		Width = surface.Width;
		Height = surface.Height;
		Depth = surface.Depth;
		PtxIndex[0] = surface.PtxIndex[0];
		PtxIndex[1] = surface.PtxIndex[1];
		PtxThreshold[0] = surface.PtxThreshold[0];
		PtxThreshold[1] = surface.PtxThreshold[1];
		SndFx = surface.SndFx;
	}
}

// 0x005CDB20
void lvlMaterial::LoadData(datBaseTokenizer &tokenizer)
{
	phMaterialSound::LoadData(tokenizer);
	if (tokenizer.CheckToken("}", false))
		return;
	tokenizer.MatchToken("drag:");
	Drag = tokenizer.GetFloat();
	tokenizer.MatchToken("width:");
	Width = tokenizer.GetFloat();
	tokenizer.MatchToken("height:");
	Height = tokenizer.GetFloat();
	tokenizer.MatchToken("depth:");
	Depth = tokenizer.GetFloat();
	if (tokenizer.CheckToken("}", false))
		return;
	tokenizer.MatchToken("ptxindex:");
	PtxIndex[0] = tokenizer.GetInt();
	PtxIndex[1] = tokenizer.GetInt();
	tokenizer.MatchToken("ptxthreshold:");
	PtxThreshold[0] = tokenizer.GetFloat();
	PtxThreshold[1] = tokenizer.GetFloat();
	if (tokenizer.CheckToken("}", false))
		return;
	tokenizer.MatchToken("SndFx:");
	SndFx = tokenizer.GetInt();
}

// 0x005CDC20
void lvlMaterial::SaveData(datBaseTokenizer &tokenizer)
{
	phMaterialSound::SaveData(tokenizer);
	tokenizer.PutDelimiter("\tdrag: ");
	tokenizer.Put(Drag);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\twidth: ");
	tokenizer.Put(Width);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\theight: ");
	tokenizer.Put(Height);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\tdepth: ");
	tokenizer.Put(Depth);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\tptxindex: ");
	tokenizer.Put(PtxIndex[0]);
	tokenizer.Put(" ", 0);
	tokenizer.Put(PtxIndex[1]);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\tptxthreshold: ");
	tokenizer.Put(PtxThreshold[0]);
	tokenizer.Put(" ", 0);
	tokenizer.Put(PtxThreshold[1]);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\tSndFx: ");
	tokenizer.Put(SndFx);
	tokenizer.PutDelimiter("\n");
}

// 0x005CE0A0
phMaterialMgr *lvlMaterialMgr::CreateInstance(int maxMaterials)
{
#line 225
	if (!Instance) NEW lvlMaterialMgr(maxMaterials);
	return Instance;
}

// 0x005CDE70
void lvlMaterialMgr::DeleteInstance()
{
	if (Instance) {
		delete Instance;
		Instance = 0;
	}
}

#line 230
// 0x005CDE10
lvlMaterialMgr::lvlMaterialMgr(int maxMaterials) : phMaterialMgr(NEW lvlMaterial, maxMaterials)
{
	Default = (lvlMaterial *)phMaterialMgr::Default;
}

// 0x005CDE60
lvlMaterialMgr::~lvlMaterialMgr()
{
}

// 0x005CDE90
lvlMaterial *lvlMaterialMgr::Find(const char *name) const
{
	return (lvlMaterial *)phMaterialMgr::Find(name);
}

// 0x005CDEA0
phMaterial *lvlMaterialMgr::Load(datBaseTokenizer &tokenizer)
{
	lvlMaterial loaded;
	loaded.Load(tokenizer);
	lvlMaterial *material = Find(loaded.Name);
	if (material) {
		if (strcmp(loaded.Name, "_default") == 0) {
			material->Copy(loaded);
			material->SetName("default");
		}
		return material;
	}
#line 277
	lvlMaterial *added = NEW lvlMaterial;
	added->SetName(loaded.Name);
	added->Copy(loaded);
	AddToTable(added);
	Materials[NumMaterials] = added;
	NumMaterials++;
	return added;
}

// 0x005CDF80
phMaterial *lvlMaterialMgr::Load(Stream *stream)
{
	lvlMaterial loaded;
	loaded.LoadBinary(stream);
	lvlMaterial *material = Find(loaded.Name);
	if (!material) {
#line 299
		material = NEW lvlMaterial;
		material->SetName(loaded.Name);
		material->Copy(loaded);
		AddToTable(material);
		Materials[NumMaterials++] = material;
	}
	return material;
}

// 0x005CE040
void lvlMaterialMgr::Place(datResource &resource)
{
	switch (((phMaterial *)resource.Data)->Type) {
	case phMaterial::SURFACE:
		(new (resource.Data) lvlMaterial(resource))->CopyFromMgr();
		break;
	default:
		phMaterialMgr::Place(resource);
		break;
	}
}
