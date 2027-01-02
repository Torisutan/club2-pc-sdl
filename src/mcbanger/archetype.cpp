#include "mcbanger/archetype.h"
#include "core/new.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "ph/archmgr.h"
#include "ph/bound.h"


const char *mcArchetypeBreak::TypeName = "BREAK";
short mcArchetypeBreak::DefaultImpactThreshold = 30;

// 0x0047B940
mcArchetypeBreak::mcArchetypeBreak()
{
	ImpactThreshold = DefaultImpactThreshold;
	DisappearsAfterBreak = 0;
	Material.SetFriction(0.5f);
	Material.SetElasticity(0.1f);
}

// 0x0047B7E0
void mcArchetypeBreak::Load(datBaseTokenizer &tokenizer, phBound *bound)
{
	phArchetypeDamp::Load(tokenizer, bound);

	if (tokenizer.CheckToken("impactThreshold:"))
		ImpactThreshold = (short)tokenizer.GetInt();
	if (tokenizer.CheckToken("disappearsAfterBreak:"))
		DisappearsAfterBreak = (short)tokenizer.GetInt();
	if (tokenizer.CheckToken("Friction:"))
		Material.SetFriction(tokenizer.GetFloat());
	if (tokenizer.CheckToken("Elasticity:"))
		Material.SetElasticity(tokenizer.GetFloat());
}

// 0x0047B890
void mcArchetypeBreak::Save(datBaseTokenizer &tokenizer) const
{
	phArchetypeDamp::Save(tokenizer);

	if (ImpactThreshold < DefaultImpactThreshold || ImpactThreshold > DefaultImpactThreshold) {
		tokenizer.PutDelimiter("\nimpactThreshold: ");
		tokenizer.Put(ImpactThreshold);
	}
	tokenizer.PutDelimiter("\ndisappearsAfterBreak: ");
	tokenizer.Put(DisappearsAfterBreak);
	tokenizer.PutDelimiter("\nFriction: ");
	tokenizer.Put(Material.GetFriction());
	tokenizer.PutDelimiter("\nElasticity: ");
	tokenizer.Put(Material.GetElasticity());
}

// 0x0047BA60
phArchetype *mcArchetypeBreak::CreateOfType(datBaseTokenizer &tokenizer)
{
	phArchetype *archetype = phArchetype::CreateOfType(tokenizer);
	if (!archetype && tokenizer.CheckIToken(TypeName)) {
		return NEW mcArchetypeBreak;
	}
	return archetype;
}

// 0x0047BAC0
phArchetype *mcArchetypeBreak::CreateAndLoad(datBaseTokenizer &tokenizer, phBound *bound)
{
	phArchetype *archetype = CreateOfType(tokenizer);
	archetype->Load(tokenizer, bound);
	return archetype;
}

// 0x0047BAF0
phArchetype *mcArchetypeBreak::LoadFile(const char *name, phBound *bound, const char *folder)
{
	if (ASSETP->Exists(folder, name, "phys")) {
		Stream *stream = ASSETP->Open(folder, name, "phys", false, true);
		if (stream) {
			datAsciiTokenizer tokenizer;
			tokenizer.Init(name, stream);
			phArchetype *archetype = CreateAndLoad(tokenizer, bound);
			stream->Close();
			return archetype;
		}
	}
	return 0;
}

// 0x0047BB90
phArchetype *mcArchetypeBreak::Get(const char *name)
{
	phArchetype *archetype = phArchetypeMgr::GetInstance()->Find(name);
	if (!archetype) {
		phArchetype *loaded = LoadFile(name, 0, phArchetype::DefaultFolder);
		if (loaded) {
			if (loaded->GetType() == ARCHETYPE_BREAK && loaded->Bound)
				loaded->Bound->SetMaterial(&((mcArchetypeBreak *)loaded)->Material);
			phArchetypeMgr::GetInstance()->AddUnique(loaded, name);
			return loaded;
		}
		archetype = phArchetypeMgr::GetInstance()->GetArchetype(name, true, 0, phArchetype::ARCHETYPE_PHYS);
	}
	return archetype;
}
