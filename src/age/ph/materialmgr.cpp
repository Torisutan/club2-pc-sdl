#include "ph/materialmgr.h"
#include "core/new.h"
#include <new.h>
#include "core/output.h"
#include "data/hash.h"
#include "data/resource.h"


phMaterial *phMaterialMgr::Default;
int phMaterialMgr::NumInstances;
phMaterialMgr *phMaterialMgr::Instance;
HashTable phMaterialMgr::Table(101);                     // 0x006CE228

// 0x005D2880
static void PlaceMaterial(datResource &resource)
{
	Displayf("Material Base = %p", resource.Data);
	if (phMaterialMgr::Instance)
		phMaterialMgr::Instance->Place(resource);
}

static datResourceType MaterialType(MAKE_MAGIC('P', 'M', 'T', '0'), PlaceMaterial);

// 0x005D2AB0
phMaterialMgr *phMaterialMgr::CreateInstance(phMaterial *defaultMaterial, int maxMaterials)
{
#line 30
	if (!Instance) NEW phMaterialMgr(defaultMaterial, maxMaterials);
	return Instance;
}

// 0x005D28B0
phMaterialMgr::phMaterialMgr(phMaterial *defaultMaterial, int maxMaterials)
{
	Unknown08 = 0;
	NumMaterials = 0;
	if (defaultMaterial)
		Default = defaultMaterial;
	else {
#line 46
		Default = NEW phMaterial;
		Default->SetElasticity(0.1f);
		Default->SetFriction(0.5f);
		Default->SetName("default");
	}
	MaxMaterials = maxMaterials;
	if (maxMaterials > 0) {
#line 54
		Names = NEW char[MaxMaterials][32];
		Materials = NEW phMaterial *[MaxMaterials];
		Materials[0] = Default;
		NumMaterials = 1;
	} else {
		Names = 0;
		Materials = 0;
	}
	Instance = this;
	AddToTable(Default);
	NumInstances = 1;
}

// 0x005D2700
phMaterialMgr::~phMaterialMgr()
{
	NumInstances--;
	for (int i = 0; i < NumMaterials; i++) {
		if (Materials[i]) {
			Table.Delete(Materials[i]->Name);
			delete Materials[i];
		}
	}
	NumMaterials = 0;
	delete[] Materials;
	delete[] Names;
	Table.Kill();
	Instance = 0;
}

// 0x005D2790
phMaterial *phMaterialMgr::Find(const char *name) const
{
	return (phMaterial *)Table.Access(name);
}

// 0x005D27A0
void phMaterialMgr::AddToTable(phMaterial *material)
{
	Table.Insert(material->Name, material);
}

// 0x005D29C0
phMaterial *phMaterialMgr::Load(datBaseTokenizer &tokenizer)
{
	int type = phMaterial::LoadType(tokenizer);
	phMaterial base;
	phMaterial sound;
	phMaterial *material;
	if (type == phMaterial::BASE) {
		base.Load(tokenizer);
		material = Find(base.Name);
	} else {
		sound.Load(tokenizer);
		material = Find(sound.Name);
	}
	if (!material) {
		if (type == phMaterial::BASE) {
#line 167
			material = NEW phMaterial;
			material->Copy(base);
		} else {
#line 172
			material = NEW phMaterialSound;
			material->Copy(sound);
		}
		AddToTable(material);
		Materials[NumMaterials++] = material;
	}
	return material;
}

// 0x005D27C0
phMaterial *phMaterialMgr::Load(Stream *stream)
{
#line 184
	phMaterial *material = NEW phMaterialSound;
	material->LoadBinary(stream);
	AddToTable(material);
	Materials[NumMaterials++] = material;
	return material;
}

// 0x005D2810
void phMaterialMgr::Place(datResource &resource)
{
	phMaterial *material = 0;
	switch (((phMaterial *)resource.Data)->Type) {
	case phMaterial::BASE:
		material = new (resource.Data) phMaterial(resource);
		break;
	case phMaterial::SOUND:
		material = new (resource.Data) phMaterialSound(resource);
		break;
	default:
		Errorf("Material type %d\n", ((phMaterial *)resource.Data)->Type);
		break;
	}
	material->CopyFromMgr();
}
