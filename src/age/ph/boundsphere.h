// The class name is from OpenMM2 (code/midtown2/phys/phboundsphere.h) and the format of the bound files.
#ifndef PH_BOUNDSPHERE_H
#define PH_BOUNDSPHERE_H

#include "ph/bound.h"

class phBoundSphere : public phBound {
public:
	phBoundSphere(float radius);
	phBoundSphere(datResource &resource);
	virtual ~phBoundSphere();

	virtual void SetOffset(const Vector3 &offset) { phBound::SetOffset(offset); CalculateExtents(); }	// not inlined at 0x005CAAB0
	virtual void ShiftOffset(const Vector3 &offset);
	virtual phMaterial *GetMaterialByIndex(int index) const;
	virtual void SetMaterial(phMaterial *material);
	virtual phMaterial *GetMaterial(int index, int part) const;
	virtual float GetVolume() const;
	virtual Vector3 ComputeAngInertia(float mass) const;
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection) const;
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;
	virtual int FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const;
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;
	virtual bool TestImpactSphere(phImpact *impact);
	virtual float GetExtent(const Vector3 &direction) const;
	virtual bool LoadBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);
	virtual void CalculateExtents();

	void SetRadius(float radius);

	phMaterial *Material;                // +0x4C
};

#endif
