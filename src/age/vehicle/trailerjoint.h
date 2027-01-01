#ifndef VEHICLE_TRAILERJOINT_H
#define VEHICLE_TRAILERJOINT_H

#include "ph/joint.h"

// The hitch between a truck and its trailer: a joint that also resists turning too far. The names of the class and its functions are
// those of OpenMM2, code/midtown2/dg/dgtrailerjoint.h (GPL-3.0); the class there has more members, and those are our names here.
class dgTrailerJoint : public phJoint {
public:
	enum { FLAG_BROKEN = 1, FLAG_FORCE = 2 };

	dgTrailerJoint();
	virtual ~dgTrailerJoint();
	virtual void Init(phJointedInertialCS *ics1, phJointedInertialCS *ics2, const Vector3 &offset1, const Vector3 &offset2);
	virtual bool IsBroken() const;
	virtual void ComputeInvMassMatrix(const phInertialCS *ics, Matrix34 &matrix, const Vector3 &position) const;

	void Reset();
	void Update();                                       // 0x00572840
	void SetJointForceFlag();
	void BreakJoint();
	void UnbreakJoint();
	void DoJointTorque(const Matrix34 &matrix1, const Matrix34 &transpose1, const Matrix34 &matrix2, const Matrix34 &transpose2,
		float &lean, float &leanVelocity, Vector3 &leanAxis, float &roll, float &rollVelocity);
	void DoJointLimits(float lean, const Vector3 &leanAxis, float roll, const Vector3 &rollAxis, Vector3 &force,
		const Matrix34 &massMatrix, const Matrix34 &invInertia1, const Matrix34 &invInertia2, const Matrix34 &arm1, const Matrix34 &arm2);

	int Flags;                                           // +0x6C
	Matrix34 Rotate1;                                    // +0x70
	Matrix34 Rotate2;                                    // +0xA0

private:
	static float LeanLimit;
	static float LeanElasticity;
	static float RollElasticity;
	static float LeanFriction1, LeanFriction2, LeanFriction3;
	static float RollFriction1, RollFriction2, RollFriction3;
	static float FreeLean;
	static float FreeRoll;
	static float Unknown006C521C;
};

#endif
