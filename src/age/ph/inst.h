#ifndef PH_INST_H
#define PH_INST_H

#include "data/base.h"
#include "ph/archetype.h"
#include "vector/matrix34.h"

class phCollider;
class phImpact;
class phLevel;

// An object in the level. The class name is from the exe, the member names are ours.
class phInst : public datBase {
public:
	enum { NoLevelIndex = 0xffff };

	phInst();
	enum { NOT_PERMANENT = 1 };           // in Flags: phLevel::Reset deletes it. Our name.

	virtual ~phInst();
	virtual int GetType() const { return 0; }
	virtual const Matrix34 &GetMatrix() const { return Matrix; }
	virtual void GetLocalVelocity(const Vector3 &position, Vector3 &velocity) const;
	virtual bool IsBreakable() const { return false; }
	virtual bool Virtual14(phImpact *impact, phInst *other) { return false; }	// before the impulses are computed, a guess
	virtual bool Virtual18(phImpact *impact, phInst *other) { return false; }	// after that
	virtual void Activated(phLevel *) {}	// called once it is an active object

	phArchetype *GetArchetype() const { return Archetype; }	// our name
	unsigned short GetLevelIndex() const { return LevelIndex; }	// our name
	const Vector3 &GetPosition() const { return Matrix.d; }
	void SetMatrix(const Matrix34 &matrix) { Matrix.Set(matrix); }	// our name, not inlined at 0x0040AE50
	void SetArchetype(phArchetype *archetype);
	void SetFlags(unsigned short flags, bool on);
	bool HasOwnMatrix() const;

	phArchetype *Archetype;              // +0x04
	unsigned short LevelIndex;           // +0x08
	unsigned short Flags;                // +0x0A
	unsigned short Unknown0C;            // +0x0C, free for the class of the instance
	unsigned char Unknown0E;             // +0x0E
	unsigned char Unknown0F;             // +0x0F
	Matrix34 Matrix;                     // +0x10
};

// What an instance breaks into. Our name, as are those of the members.
struct phBreakResult {
	enum { ANIMATED = 0, SELF = 1, LOCAL_PARTS = 2, PARTS = 3, COLLIDER = 4, GONE = 6 };

	int Type;                            // +0x00
	int Count;                           // +0x04, of the parts
};

// An instance that stands still until something breaks it loose. Our name.
class phInstBreakable : public phInst {
public:
	phInstBreakable();
	virtual int GetType() const { return 1; }
	virtual bool IsBreakable() const { return true; }
	virtual float Virtual20() const { return 1.0f; }	// the impulse that breaks it, a guess
	virtual bool Break(phImpact *impact, phLevel *level, phBreakResult &result);
	virtual void PutBack(phLevel *level);

	unsigned short StartLevelIndex;      // +0x40
	unsigned short Unknown42;            // +0x42
	float Unknown44;                     // +0x44
	float Unknown48;                     // +0x48
	unsigned int Unknown4C;              // +0x4C
};

#endif
