// Class names: the exe has phArchetype and the type names BASE, PHYS and DAMP; phArchetypeBase, phArchetypePhys and phArchetypeDamp are
// the names of later versions of the engine as far as we know them. The members that the file format does not name are ours.
#ifndef PH_ARCHETYPE_H
#define PH_ARCHETYPE_H

#include "ph/bound.h"
#include "ph/config.h"
#include "vector/vector3.h"

#include <string.h>

class datBaseTokenizer;

class phArchetypeBase {
public:
	virtual ~phArchetypeBase() {}
};

// What the instances of an object have in common: its shape and what it collides with. A file with the extension "phys".
class phArchetype : public phArchetypeBase {
public:
	enum { ARCHETYPE, ARCHETYPE_PHYS, ARCHETYPE_DAMP };

	phArchetype();
	virtual ~phArchetype();

	virtual int GetType() const { return ARCHETYPE; }
	virtual const char *GetTypeName() const;
	virtual void Load(datBaseTokenizer &tokenizer, phBound *bound);
	virtual void Save(datBaseTokenizer &tokenizer) const;
	virtual void Copy(const phArchetype *archetype);
	virtual phArchetype *Clone() const;

	virtual float GetMass() const { return 1.0f; }
	virtual float GetInvMass() const { return 1.0f; }
	virtual const Vector3 &GetAngInertia() const;
	virtual const Vector3 &GetInvAngInertia() const;
	virtual float GetGravityScale() const { return 1.0f; }
	virtual void SetMass(float mass) {}
	virtual void SetAngInertia(const Vector3 &angInertia) {}
	virtual void SetGravityScale(float gravityFactor) {}
	virtual bool IsDamped() const { return false; }

	static phArchetype *Create(int type);
	static phArchetype *CreateOfType(datBaseTokenizer &tokenizer);
	static phArchetype *CreateAndLoad(datBaseTokenizer &tokenizer, phBound *bound);
	static phArchetype *LoadFile(const char *name, phBound *bound, const char *folder);

	void Reset();
	void SetBound(phBound *bound);
	void SetTypeFlags(int flags, bool on);
	void SetIncludeFlags(int flags, bool on);

	void AddRef() { if (phConfig::IsRefCountingEnabled()) RefCount++; }
	int Release(bool deleteThis = true);
	int GetRefCount() const { return phConfig::IsRefCountingEnabled() ? RefCount : 1; }
	phBound *GetBound() const { return Bound; }	// our name, as is the next
	int GetIncludeFlags() const { return IncludeFlags; }

	static void SetDefaultFolder(const char *folder) { strcpy(DefaultFolder, folder); }	// our name

	static const char *TypeNames[3];
	static char DefaultFolder[64];
	static int DefaultTypeFlags;
	static int DefaultIncludeFlags;
	static float DefaultDensity;
	static float DefaultGravityFactor;

	int Type;                            // +0x04
	phBound *Bound;                      // +0x08
	int TypeFlags;                       // +0x0C, what this is
	int IncludeFlags;                    // +0x10, what it collides with
	unsigned short RefCount;             // +0x14
	char *Filename;                      // +0x18
};

// An object that can move.
class phArchetypePhys : public phArchetype {
public:
	phArchetypePhys();

	virtual int GetType() const { return ARCHETYPE_PHYS; }
	virtual const char *GetTypeName() const;
	virtual void Load(datBaseTokenizer &tokenizer, phBound *bound);
	virtual void Save(datBaseTokenizer &tokenizer) const;
	virtual void Copy(const phArchetype *archetype);

	virtual float GetMass() const { return Mass; }
	virtual float GetInvMass() const { return InvMass; }
	virtual const Vector3 &GetAngInertia() const { return AngInertia; }
	virtual const Vector3 &GetInvAngInertia() const { return InvAngInertia; }
	virtual float GetGravityScale() const { return GravityFactor; }
	virtual void SetMass(float mass) { Mass = mass; if (mass != 0.0f) InvMass = 1.0f / mass; }
	virtual void SetAngInertia(const Vector3 &angInertia);
	virtual void SetGravityScale(float gravityFactor) { GravityFactor = gravityFactor; }

	void CalcAngInertia() { SetAngInertia(Bound->ComputeAngInertia(Mass)); }	// our name, not inlined at 0x004D7FC0

	float Mass;                          // +0x1C
	float InvMass;                       // +0x20
	Vector3 AngInertia;                  // +0x24
	Vector3 InvAngInertia;               // +0x30
	float GravityFactor;                 // +0x3C
};

// An object that slows down by itself.
class phArchetypeDamp : public phArchetypePhys {
public:
	enum { LINEAR_C, LINEAR_V, LINEAR_V2, ANGULAR_C, ANGULAR_V, ANGULAR_V2, NUM_DAMPING };

	phArchetypeDamp();

	virtual int GetType() const { return ARCHETYPE_DAMP; }
	virtual const char *GetTypeName() const;
	virtual void Load(datBaseTokenizer &tokenizer, phBound *bound);
	virtual void Save(datBaseTokenizer &tokenizer) const;
	virtual void Copy(const phArchetype *archetype);
	virtual bool IsDamped() const { return true; }

	bool IsDampingOn(int type) const { return DampingOn[type] != 0; }
	void ActivateDamping(int type, const Vector3 &damping) { Damping[type].Set(damping); DampingOn[type] = true; }

	Vector3 Damping[NUM_DAMPING];        // +0x40
	char DampingOn[NUM_DAMPING];         // +0x88
};

#endif
