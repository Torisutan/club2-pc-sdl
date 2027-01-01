// The file and class names are ours, after the members that the banger types give it (translationDOF, rotationLim). Only what
// other files use is declared.
#ifndef PH_CONSTRAINEDICS_H
#define PH_CONSTRAINEDICS_H

#include "ph/collider.h"
#include "vector/quaternion.h"

// Moves an object that is held by a hinge or a rail.
class phConstrainedICS : public phInertialCS {
public:
	phConstrainedICS();                                  // 0x00596AD0

	// 0 for none, 1 only along or around the direction, 2 all but that, 3 for all.
	void SetTranslationDOF(int dof, const Vector3 &dir);	// 0x00596B50
	void SetRotationDOF(int dof, const Vector3 &dir);	// 0x00596B80
	void SetRotationLimit(float limit, const Matrix34 *start);	// 0x00596BB0, from its matrix now without a start

	virtual void MoveICS();
	virtual void GetLocalAcceleration(const Vector3 &position, Vector3 &acceleration);	// 0x00597700, not matched yet
	// 0x00597DE0, 0x005984E0, 0x00598C30 and 0x00596BF0.
	virtual void GetInvMassMatrix(const phImpactContact &contact, Matrix34 &matrix, bool isA) const;
	virtual void GetInvMassMatrix(const phImpactContact &contact, const Vector3 &pushPosition, Matrix34 &matrix, bool isA) const;
	virtual void UpdateSample(float seconds);
	virtual void UpdateContacts(float seconds);
	float GetTurnedAngle(Quaternion &orient) const;	// sets orient, returns the angle from Start
	bool CanPush(const phImpactContact &contact, bool isA, const Vector3 &push) const;	// false if it turns past the limit
	void ApplyRotationLimit();

	Vector3 TranslationDir;              // +0x1AC
	Vector3 RotationDir;                 // +0x1B8
	int TranslationDOF;                  // +0x1C4
	int RotationDOF;                     // +0x1C8
	Quaternion Start;                    // +0x1CC
	float RotationLimit;                 // +0x1DC
	float LimitElasticity;               // +0x1E0, how hard it bounces back from the limit
	int HasRotationLimit;                // +0x1E4
};

#endif
