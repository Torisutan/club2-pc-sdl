// The names are ours.
#ifndef SWPTX_GROUP_H
#define SWPTX_GROUP_H

#include "vector/vector3.h"

// A particle in one of the two lists of its group. The links are indices, and the lists start with an entry that isn't a
// particle.
struct swPtxParticle {
	enum { None = 0xFFFF };

	swPtxParticle() { Next = None; Previous = None; }

	swPtxParticle *GetNext(swPtxParticle *particles) const { return Next != None ? &particles[Next] : 0; }
	swPtxParticle *GetPrevious(swPtxParticle *particles) const { return Previous != None ? &particles[Previous] : 0; }

	// Puts a particle behind this one.
	void Insert(swPtxParticle *particle, swPtxParticle *particles);

	void Remove(swPtxParticle *particles)
	{
		if (Next != None)
			particles[Next].Previous = Previous;
		if (Previous != None)
			particles[Previous].Next = Next;
		Next = None;
		Previous = None;
	}

	unsigned short Next;                                 // +0x00
	unsigned short Previous;                             // +0x02
	Vector3 Position;                                    // +0x04
	Vector3 Velocity;                                    // +0x10
	float AgeRate;                                       // +0x1C, 1 / its life in seconds
	float Age;                                           // +0x20, 0 to 1
	float RotateSpeed;                                   // +0x24
	unsigned char Tile;                                  // +0x28
};

// The memory for the particles of a system.
class swPtxGroup {
public:
	swPtxGroup();
	~swPtxGroup();

	void Init(int count);

	swPtxParticle *Particles;                            // +0x00
	swPtxParticle *Free;                                 // +0x04, the start of this list
	swPtxParticle *Active;                               // +0x08, the start of this list
};

#endif
