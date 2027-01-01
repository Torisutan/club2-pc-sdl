// The file name is forcefield.cpp. mcForceFieldManager and its GetActiveForceField are named in the exe, the other names are ours.
#ifndef MCBANGER_FORCEFIELD_H
#define MCBANGER_FORCEFIELD_H

#include "ph/boundforcefield.h"
#include "ph/inst.h"

// Pushes away what is near an explosion or a shock wave.
class mcForceField : public phInstBreakable {
public:
	enum { FORCE_FIELD = 11 };

	mcForceField();
	virtual ~mcForceField();
	virtual int GetType() const;

	bool Update();
	void Reset();
	void SetPosition(const Vector3 &position);

	phBoundForceField Field;             // +0x50
	phArchetype OwnArchetype;            // +0xE0
	bool UnknownFC;                      // +0xFC, true by default
};

class mcForceFieldManager : public datBase {
public:
	enum { MaxFields = 12 };

	mcForceFieldManager();
	virtual ~mcForceFieldManager();

	static mcForceFieldManager *Create();
	static void Destroy();
	static mcForceFieldManager *Get();

	void Update();
	void Reset();
	// Starts a force field. The defaults stand for values that are not more than 0.
	mcForceField *GetActiveForceField(const Vector3 &position, bool unknownFC, float forceCoef, float minForceRadius, float minRadius, float maxRadius);

private:
	mcForceField *GetFree();

	bool Active;                         // +0x04
	mcForceField Fields[MaxFields];      // +0x08

	static mcForceFieldManager *Instance;
};

#endif
