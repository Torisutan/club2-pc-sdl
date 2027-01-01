// The file name is in the exe, next to its allocation.
#include "swptx/group.h"
#include "core/new.h"


// 0x0055B780
swPtxGroup::swPtxGroup()
{
	Particles = 0;
	Active = 0;
	Free = 0;
}

// 0x0055B790
swPtxGroup::~swPtxGroup()
{
	delete[] Particles;
}

// 0x0055B7A0
void swPtxGroup::Init(int count)
{
#line 32
	Particles = NEW swPtxParticle[count + 2];
	Free = &Particles[0];
	Active = &Particles[1];
	for (int i = count; i > 0; i--)
		Free->Insert(&Particles[i + 1], Particles);
}
