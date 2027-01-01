// All names are ours, and so is the name of the file.
#include "mcai/ambientvehicle.h"


// 0x004F8B90
aiAmbientTrailer::~aiAmbientTrailer()
{
	Inst.SetArchetype(0);
	TractorArchetype.Release(false);
	Archetype.Release(false);
}

// 0x004F8BF0
void aiAmbientTrailer::SetWholeArchetype(phArchetype *archetype)
{
	if (archetype)
		archetype->AddRef();
	if (WholeArchetype)
		WholeArchetype->Release();
	WholeArchetype = archetype;
}

// 0x004F8C30
aiAmbientTrailer::aiAmbientTrailer()
{
	TractorArchetype.AddRef();
	Archetype.AddRef();
	Collider = 0;
	WholeArchetype = 0;
	MassShare = 0.0f;
}
