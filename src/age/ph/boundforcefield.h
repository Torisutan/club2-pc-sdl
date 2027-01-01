// The names are ours, except the members that the file format gives (forcecoef, stopradius, radiusrate, minforceradius, fadefactor,
// direction and forcetype). Only what other files use is declared.
#ifndef PH_BOUNDFORCEFIELD_H
#define PH_BOUNDFORCEFIELD_H

#include "ph/bound.h"

// What can be switched on and off. That there is a class between phBound and the sphere is a conclusion from the constructor, which
// clears Active before it sets the vtable pointer. Which of the methods belong to it is a guess.
class phBoundForce : public phBound {
public:
	phBoundForce() : Active(false) {}

	virtual bool IsForceField() const { return true; }

	bool IsActive() const { return Active; }

	bool Active;                         // +0x4C
};

// A sphere that pushes away what is in it, and that can grow. Its type is FORCESPHERE.
class phBoundForceField : public phBoundForce {
public:
	phBoundForceField();                                 // 0x005A3540
	virtual ~phBoundForceField();                        // 0x005A2330

	virtual void Reset();
	virtual phMaterial *GetMaterialByIndex(int index) const { return 0; }
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection) const;
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;
	virtual int FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const;
	virtual bool TestImpactSphere(phImpact *impact);
	virtual bool TestImpactHotdog(phImpact *impact);
	virtual bool TestImpactBox(phImpact *impact) { return TestImpactGeometry(impact); }
	virtual bool TestImpactGeometry(phImpact *impact);
	virtual bool TestImpact(phImpact *impact);
	virtual bool LoadBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);
	virtual void CalculateExtents();                     // 0x005A22C0
	virtual void ApplyImpulse(const Vector3 &impulse, const Vector3 &position, int part) {}

	void Init();
	void Grow(float radius, float stopRadius, float radiusRate);	// 0x005A2350
	void Start(float radius);                            // 0x005A35A0
	bool Update();                                       // 0x005A2380, returns whether it ended
	void SetPosition(const Vector3 &position) { Position = position; CalculateExtents(); }

	Vector3 Position;                    // +0x50
	float ForceCoef;                     // +0x5C
	float StopRadius;                    // +0x60
	float RadiusRate;                    // +0x64
	float MinForceRadius;                // +0x68
	bool IsGrowing;                      // +0x6C
	float Duration;                      // +0x70
	float TimeLeft;                      // +0x74
	float FadeFactor;                    // +0x78
	Vector3 Direction;                   // +0x7C
	bool HasDirection;                   // +0x88
	int ForceType;                       // +0x8C
};

#endif
