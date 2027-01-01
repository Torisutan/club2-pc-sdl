// The file name is archetype.cpp. The class name and the member names are ours, except those that the file format gives
// (impactThreshold, disappearsAfterBreak, Friction, Elasticity).
#ifndef MCBANGER_ARCHETYPE_H
#define MCBANGER_ARCHETYPE_H

#include "ph/archetype.h"
#include "ph/material.h"

// An object that breaks loose when something hits it hard enough. Its material is in the same file.
class mcArchetypeBreak : public phArchetypeDamp {
public:
	enum { ARCHETYPE_BREAK = 3 };

	mcArchetypeBreak();

	virtual int GetType() const { return ARCHETYPE_BREAK; }	// 0x0047BA10
	virtual const char *GetTypeName() const { return TypeName; }	// 0x0047BA20
	virtual void Load(datBaseTokenizer &tokenizer, phBound *bound);
	virtual void Save(datBaseTokenizer &tokenizer) const;

	static phArchetype *CreateOfType(datBaseTokenizer &tokenizer);
	static phArchetype *CreateAndLoad(datBaseTokenizer &tokenizer, phBound *bound);
	static phArchetype *LoadFile(const char *name, phBound *bound, const char *folder);
	static phArchetype *Get(const char *name);

	short ImpactThreshold;               // +0x90
	short DisappearsAfterBreak;          // +0x92
	lvlMaterial Material;                // +0x94

	static const char *TypeName;
	static short DefaultImpactThreshold;
};

#endif
