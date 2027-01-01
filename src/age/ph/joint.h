#ifndef PH_JOINT_H
#define PH_JOINT_H

#include "ph/collider.h"

class phJoint;

// An inertial system that hangs on another one. The name is ours.
class phJointedInertialCS : public phInertialCS {
public:
	phJointedInertialCS();

	void GetJointedInvMassMatrix(const Vector3 &position, Matrix34 &matrix) const; // our name

	phJoint *Joint;                      // +0x1AC
};

// Keeps a point of one inertial system on a point of another. The names of the class, its functions and its members are those of
// OpenMM2, code/midtown2/ph/phjoint.h (GPL-3.0).
class phJoint {
public:
	phJoint();
	virtual ~phJoint() {}
	virtual void Init(phJointedInertialCS *ics1, phJointedInertialCS *ics2, const Vector3 &offset1, const Vector3 &offset2);
	virtual bool IsBroken() const { return false; }
	virtual void ComputeInvMassMatrix();
	virtual void ComputeInvMassMatrix(const phInertialCS *ics, Matrix34 &matrix, const Vector3 &position) const;
	virtual void ComputeJointForce();
	virtual void ComputeJointPush();
	virtual Matrix34 &GetInvMassMatrix() { return InvMassMatrix; }

	void Reset();

	phJointedInertialCS *ICS1;           // +0x04
	phJointedInertialCS *ICS2;           // +0x08
	Vector3 Offset1;                     // +0x0C
	Vector3 Offset2;                     // +0x18
	Vector3 PremultipliedOffset;         // +0x24, where the joint is now
	Vector3 PremultipliedOffset1;        // +0x30, where it was at the start
	Matrix34 InvMassMatrix;              // +0x3C, turned into its inverse by ComputeInvMassMatrix
};

#endif
