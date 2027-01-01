#ifndef VEHICLE_DAMAGE_H
#define VEHICLE_DAMAGE_H

#include "data/fileio.h"

class phImpact;
class phInst;

// What collisions do to a vehicle. The class name is from the exe, the member is our name.
class vehDamage : public parFileIO {
public:
	vehDamage();
	~vehDamage();

	void Init(const char *name);                         // 0x00569AB0, LINK merged it with vehChassis::Init. Our name.

	virtual const char *GetDirName() { return "tune/vehicle"; }
	virtual const char *GetClassName() { return "vehDamage"; }
	virtual void Reset();
	virtual void Update() {}
	virtual void Virtual28(phImpact *, phInst *) {}	// a collision

	bool Enabled;                                        // +0x0C
};

#endif
