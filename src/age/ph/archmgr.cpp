#include "ph/archmgr.h"
#include "core/new.h"
#include "core/output.h"
#include "data/hash.h"
#include "data/tokenizer.h"
#include "ph/mathinertia.h"
#include <string.h>


phArchetypeMgr *phArchetypeMgr::Instance;

// 0x0057FDC0
void phArchetypeMgr::RemoveUnused(bool removeDefault)
{
	for (int i = 0; i < Size; i++) {
		phArchetype *archetype = Entries[i].Archetype;
		if (archetype) {
			if ((removeDefault && archetype == &Default) || archetype->GetRefCount() == 1) {
				Table->Delete(Entries[i].Name);
				delete[] Entries[i].Name;
				Entries[i].Name = 0;
				Entries[i].Archetype = 0;
				archetype->Release();
			}
		}
	}
}

// 0x0057FE50
phArchetype *phArchetypeMgr::Find(const char *name) const
{
	Entry *entry = (Entry *)Table->Access(name);
	return entry ? entry->Archetype : 0;
}

// 0x0057FE70
void phArchetypeMgr::Prune()
{
	RemoveUnused(true);
}

// 0x0057FE80
int phArchetypeMgr::FindEmpty() const
{
	for (int i = 0; i < Size; i++)
		if (!Entries[i].Archetype)
			return i;
	return -1;
}

// 0x0057FEB0
void phArchetypeMgr::Shutdown()
{
	if (Entries) {
		int i;
		for (i = 0; i < Size; i++) {
			phArchetype *archetype = Entries[i].Archetype;
			if (archetype) {
				if (archetype->GetRefCount() > 1)
					Warningf("phArchetypeMgr:Shutdown - archetype %i ('%s','%s') has %d outstanding references; incomplete shutdown", i, Entries[i].Name,
						archetype->Filename ? archetype->Filename : "NULL", archetype->GetRefCount() - 1);
				archetype->Release();
			}
		}
		delete Table;
		for (i = 0; i < Size; i++) {
			delete[] Entries[i].Name;
			Entries[i].Name = 0;
			Entries[i].Archetype = 0;
		}
		delete[] Entries;
		Entries = 0;
	}
	if (Instance == this)
		Instance = 0;
}

// 0x0057FF90
phArchetypeMgr::Entry *phArchetypeMgr::AddEntry(const char *name)
{
	int index = FindEmpty();
	if (index < 0 || index >= Size)
		return 0;
	Entry *entry = &Entries[index];
	delete[] entry->Name;
#line 436
	entry->Name = NEW char[strlen(name) + 1];
	strcpy(entry->Name, name);
	Table->Insert(name, entry);
	return entry;
}

// 0x00580010
phArchetype *phArchetypeMgr::Add(phArchetype *archetype, const char *name)
{
	Entry *entry = AddEntry(name);
	if (entry) {
		entry->Archetype = archetype;
		archetype->AddRef();
		return archetype;
	}
	return 0;
}

// 0x00580040
phArchetypeMgr::~phArchetypeMgr()
{
	Displayf("phArchetypeMgr:~phArchetypeMgr - shutting down");
	Shutdown();
	Default.Release(false);
}

// 0x00580080
void phArchetypeMgr::Init(int size)
{
	Shutdown();
	Size = size;
	Table->Init(size);
#line 83
	Entries = NEW Entry[Size];
	for (int i = 0; i < Size; i++) {
		Entries[i].Name = 0;
		Entries[i].Archetype = 0;
	}
}

// 0x005800F0
phArchetype *phArchetypeMgr::CreateArchetype(phBound *bound, const char *name, bool computeMass, int type, float density)
{
	phArchetype *archetype = phArchetype::LoadFile(name, bound, phArchetype::DefaultFolder);
	if (!archetype) {
		if (type == phArchetype::ARCHETYPE) {
#line 285
			archetype = NEW phArchetype;
		} else if (type == phArchetype::ARCHETYPE_PHYS) {
#line 289
			archetype = NEW phArchetypePhys;
			if (computeMass)
				ComputeMass(name, archetype, bound, density, computeMass, phArchetype::ARCHETYPE_PHYS);
		} else if (type == phArchetype::ARCHETYPE_DAMP) {
#line 297
			archetype = NEW phArchetypeDamp;
			if (computeMass)
				ComputeMass(name, archetype, bound, density, computeMass, phArchetype::ARCHETYPE_DAMP);
		}
	}
	archetype->SetBound(bound);
	return Add(archetype, name);
}

// 0x005801F0
phArchetype *phArchetypeMgr::AddUnique(phArchetype *archetype, const char *name)
{
	char unique[256];
	unique[255] = 0;
	strncpy(unique, name, 255);
	int i = 1;
	while (Find(unique))
		formatf(unique, 255, "%s_%i", name, i++);
	return Add(archetype, unique);
}

// 0x00580280
void phArchetypeMgr::ComputeMass(const char *name, phArchetype *archetype, phBound *bound, float density, bool computeMass, int type)
{
	Vector3 angInertia(1.0f, 1.0f, 1.0f);
	float mass = 1.0f;

	if (bound && computeMass) {
		switch (bound->GetType()) {
		case phBound::SPHERE:
			ComputeSphere(density, bound->GetRadius(), mass, angInertia);
			break;
		case phBound::GEOMETRY:
		case phBound::OCTREE:
		case phBound::QUADTREE: {
			phBoundGeometry *geometry = (phBoundGeometry *)bound;
			ComputePolyhedron(density, geometry->GetVertices(), geometry->GetPolygons(), geometry->GetNumPolygons(),
				geometry->GetCentroid(), mass, angInertia, 0, 0);
			break;
		}
		case phBound::BOX: {
			Vector3 size;
			bound->GetSize(size);
			ComputeBox(density, size.x, size.y, size.z, mass, angInertia);
			break;
		}
		case phBound::HOTDOG: {
			phBoundHotdog *hotdog = (phBoundHotdog *)bound;
			ComputeHotdog(density, hotdog->GetHotdogRadius(), hotdog->GetLength(), mass, angInertia);
			break;
		}
		case phBound::COMPOSITE: {
			phBoundComposite *composite = (phBoundComposite *)bound;
			for (int i = composite->GetNumBounds() - 1; i >= 0; i--) {
				char partName[64];
				formatf(partName, sizeof(partName), "%s%i", name, i);
				CreateArchetype(composite->GetBound(i), partName, computeMass, type, density);
			}
			mass = bound->GetVolume() * density * 1000.0f;
			angInertia.Set(bound->ComputeAngInertia(mass));
			break;
		}
		case phBound::FORCESPHERE:
			return;
		}
	}
	archetype->SetMass(mass);
	archetype->SetAngInertia(angInertia);
}

// 0x005804A0
phArchetypeMgr::phArchetypeMgr(int size)
{
	Entries = 0;
	Size = size;
	Table = HashTable::FUN_006128e0(101, false, 32, true);
	Default.AddRef();
	Init(size);
}

// 0x00580520
phArchetype *phArchetypeMgr::GetArchetype(const char *name, bool computeMass, datBaseTokenizer *tokenizer, int type)
{
	phArchetype *archetype = Find(name);
	if (!archetype) {
		phBound *bound = tokenizer ? phBound::LoadASCII(*tokenizer) : LoadBound(name);
		if (bound)
			return CreateArchetype(bound, name, computeMass, type, phArchetype::DefaultDensity);
		if (phConfig::IsDebugOn(5)) {
			if (tokenizer)
				Warningf("phArchetypeMgr:GetArchetype - unable to load bound from stream '%s'(tokenizer)", tokenizer->Name);
			else
				Warningf("phArchetypeMgr:GetArchetype - unable to load bound file '%s'", name);
		}
		Add(&Default, name);
		return 0;
	}
	if (archetype == &Default)
		archetype = 0;
	return archetype;
}

// 0x005805C0
phArchetypeMgr *phArchetypeMgr::CreateInstance(int size)
{
#line 39
	Instance = NEW phArchetypeMgr(size);
	return Instance;
}
