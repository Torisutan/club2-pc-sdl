#ifndef VEHICLE_BOUND_H
#define VEHICLE_BOUND_H

#include "ph/bound.h"

class lvlMaterial;

// The bound of a car: a mesh with one material for all of it. The class name and Load are from messages of the exe, the other names
// are ours.
class vehBound : public phBoundGeometry {
public:
	vehBound();
	vehBound(const vehBound &bound);
	vehBound &operator=(const vehBound &bound) = default;
	virtual ~vehBound();

	static vehBound *Load(const char *name);
	bool LoadFile(const char *name);

	void SetMaterial(const phMaterial &material);
	void SetFriction(float friction);
	void SetElasticity(float elasticity);

	lvlMaterial *Material;                               // +0x8C
};

#endif
