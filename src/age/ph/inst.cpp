#include "ph/inst.h"


// 0x0058FD80
void phInst::SetArchetype(phArchetype *archetype)
{
	if (archetype)
		archetype->AddRef();
	if (Archetype)
		Archetype->Release();
	Archetype = archetype;
}

// 0x0058FDB0
void phInst::SetFlags(unsigned short flags, bool on)
{
	if (on)
		Flags |= flags;
	else
		Flags &= ~flags;
}

// 0x0058FDE0
bool phInst::HasOwnMatrix() const
{
	return &GetMatrix() != &Matrix;
}

// 0x0058FE00
void phInst::GetLocalVelocity(const Vector3 &position, Vector3 &velocity) const
{
	velocity.Zero();
}

// 0x0058FE20
phInst::phInst()
{
	Archetype = 0;
	LevelIndex = NoLevelIndex;
	Flags = 0;
}

// 0x0058FE40
phInst::~phInst()
{
	SetArchetype(0);
}
