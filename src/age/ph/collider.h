#ifndef PH_COLLIDER_H
#define PH_COLLIDER_H

#include "ph/inst.h"

class phCollider;
class phImpact;
class phSleep;
struct phImpactContact;

// The class names are from the exe and the Midtown Madness 2 linker map. That map has most of the functions of phInertialCS in the
// same order (inertia.obj); not in it: Unused, IsConstrained, UpdateSample, UpdateContacts, GetImpulse, ApplyCenterForce, FixMatrix.
// The member names are ours.
class phInertialCS {
public:
	phInertialCS();
	virtual ~phInertialCS();
	virtual void Update(float seconds);
	virtual void Reset();
	virtual void Zero();
	virtual void Freeze();
	virtual void Init(float mass, float invMass, const Vector3 &angInertia, const Vector3 &invAngInertia);	// InitFromValues in the map
	virtual void Init(float mass, float x, float y, float z);	// the angular inertia of each axis
	virtual void ApplyImpulse(const Vector3 &impulse, const Vector3 &position, int part);
	virtual void Push(const Vector3 &push, const Vector3 &position, int part);
	virtual void MoveICS();	// only by the push
	virtual void GetLocalVelocity(const Vector3 &position, Vector3 &velocity, int part);
	virtual void GetLocalAcceleration(const Vector3 &position, Vector3 &acceleration);
	// GetInvMassMatrix: OpenMM2, code/midtown2/ph/phcolliderbase.h.
	virtual void GetInvMassMatrix(const Vector3 &position, Matrix34 &matrix, bool isA) const;
	virtual void GetInvMassMatrix(const phImpactContact &contact, Matrix34 &matrix, bool isA) const;
	virtual void GetInvMassMatrix(const phImpactContact &contact, const Vector3 &pushPosition, Matrix34 &matrix, bool isA) const;
	virtual bool IsConstrained() const { return false; }
	virtual void UpdateSample(float seconds);
	virtual void UpdateContacts(float seconds);

	void InitBoxMass(float mass, float x, float y, float z);
	float GetMass() const { return Mass; }
	const Matrix34 &GetMatrix() const { return Matrix; }
	void SetMatrix(const Matrix34 &matrix) { Matrix.Set(matrix); }
	void SetVelocity(const Vector3 &velocity);
	void SetAngVelocity(const Vector3 &velocity);
	void AddForce(const Vector3 &force) { Force.Add(force); }
	void AddAcceleration(const Vector3 &acceleration) { Force.AddScaled(acceleration, Mass); }
	void AddTorque(const Vector3 &torque) { Torque.Add(torque); }
	void AddImpulse(const Vector3 &impulse) { Impulse.Add(impulse); }
	void AddAngImpulse(const Vector3 &impulse) { AngImpulse.Add(impulse); }
	void AddPitchAcceleration(float acceleration) { Torque.AddScaled(Matrix.a, AngInertia.x * acceleration); }
	void AddYawAcceleration(float acceleration) { Torque.AddScaled(Matrix.b, AngInertia.y * acceleration); }
	void AddRollAcceleration(float acceleration) { Torque.AddScaled(Matrix.c, AngInertia.z * acceleration); }
	void ApplyForce(const Vector3 &force, const Vector3 &position, bool turn);
	void ApplyCenterForce(const Vector3 &force, const Vector3 &position);	// only adds the force
	void ApplyContactForce(const Vector3 &force, const Vector3 &position);	// 0x0058FE60
	// offset is from the center of the object to position, or 0.
	void ApplyContactForce(const Vector3 &force, const Vector3 &position, const Matrix34 *gradient, const Vector3 *offset);
	float GetStoppingImpulse(const Vector3 &normal, float speed, const Vector3 &position);
	void GetLocalFilteredVelocity(const Vector3 &position, Vector3 &velocity);
	void GetLocalFilteredVelocity2(const Vector3 &position, Vector3 &velocity);
	void ZeroForces();
	void GetForce(float invSeconds, Vector3 &force) const;	// with the impulses as forces for this time
	void GetTorque(float invSeconds, Vector3 &torque) const;
	void GetImpulse(float seconds, Vector3 &impulse) const;	// the forces for this time, and the impulses
	void GetFilteredVelocity(Vector3 &velocity) const;	// GetCMFilteredVelocity in the map
	void UpdateOversample(float seconds);
	void GetLocalFilteredDisp(const Vector3 &position, Vector3 &displacement, int part);
	void GetInertiaMatrix(Matrix34 &matrix) const;
	void GetInverseInertiaMatrix(Matrix34 &matrix) const;
	void Rotate(const Vector3 &turn);
	void FixMatrix();	// makes the axes unit vectors at right angles again

	float Mass;
	float InvMass;
	Vector3 AngInertia;
	Vector3 InvAngInertia;
	float MaxSpeed;
	Vector3 MaxAngSpeed;
	Vector3 Momentum;                    // +0x34
	Vector3 AngMomentum;                 // +0x40
	Matrix34 Matrix;                     // +0x4C
	Vector3 Velocity;                    // +0x7C
	Vector3 AngVelocity;                 // +0x88
	Vector3 Force;                       // +0x94
	Vector3 Torque;                      // +0xA0
	Vector3 ContactForce;                // +0xAC, a force and a torque that are only for the current sample
	Vector3 ContactTorque;               // +0xB8
	bool HasContacts;                    // +0xC4
	Vector3 Impulse;                     // +0xC8
	Vector3 AngImpulse;                  // +0xD4
	Vector3 LastPush;                    // +0xE0, how far the collisions moved the object
	Vector3 LastTurn;                    // +0xEC
	Vector3 FramePush;                   // +0xF8, all pushes of this frame
	Vector3 LastFramePush;               // +0x104, and of the frame before
	int UsesGradients;                   // +0x110, whether the three matrices after it are set
	Matrix34 ForceGradient;              // +0x114, how the contact forces change with the velocity
	Matrix34 TorqueGradient;             // +0x144, the torques with the velocity
	Matrix34 AngTorqueGradient;          // +0x174, the torques with the angular velocity
	float OversampleTime;                // +0x1A4, the part of this frame that is done
	int NumUpdates;                      // +0x1A8, since FixMatrix
};

// Moves an instance through its phInertialCS and knows where it was before.
class phCollider {
public:
	phCollider();
	virtual ~phCollider();
	virtual void Virtual04(); // moves the object, once per frame
	virtual void Virtual08(); // only the pushes
	virtual void Reset();
	virtual void ResetLast();
	virtual void ApplyGravity();
	virtual void ApplyImpulse(const Vector3 &impulse, const Vector3 &position, int part);
	virtual void Impact(const phImpact *impact, int contact, const Vector3 &impulse, const Vector3 &position, int part, const Vector3 *push,
		const phCollider *other);

	const Matrix34 &GetMatrix() const { return *Matrix; }
	void AddForce(const Vector3 &force) { if (InertialCS) InertialCS->AddForce(force); }
	void AddTorque(const Vector3 &torque) { if (InertialCS) InertialCS->AddTorque(torque); }
	void AddImpulse(const Vector3 &impulse) { if (InertialCS) InertialCS->AddImpulse(impulse); }
	void AddAngImpulse(const Vector3 &impulse) { if (InertialCS) InertialCS->AddAngImpulse(impulse); }
	void AddRollAcceleration(float acceleration) { if (InertialCS) InertialCS->AddRollAcceleration(acceleration); }	// not inlined at 0x004DBFF0
	void Init(phInst *inst, phInertialCS *inertialCS, phSleep *sleep);
	void SetInst(phInst *inst);
	void InitInertia();
	void UpdateInst();
	void SaveLast();
	void SetLastMatrix(const Matrix34 &matrix) { LastMatrix.Set(matrix); }	// our name
	void FUN_00591890(float seconds);
	void FUN_00591cc0();
	void GetLastMatrix(Matrix34 &matrix, const phCollider *other) const;
	bool ComputeMaxMove();
	void GetSphere(Vector3 &center, float &radius) const;
	void TakeInstVelocity();
	void FUN_00591b20(const Vector3 &position, Vector3 &displacement, int part) const;
	void GetInvMassMatrix(const phImpactContact &contact, Matrix34 &matrix, bool isA) const;
	void GetInvMassMatrix(const phImpactContact &contact, const Vector3 &pushPosition, Matrix34 &matrix, bool isA) const;
	void SetMaxPush(const Vector3 &push, const phCollider *other);
	void ApplyForce(const Vector3 &force, const Vector3 &position, bool turn);
	void ApplyContactForce(const Vector3 &force, const Vector3 &position, const Matrix34 *gradient, int part, const Vector3 *push,
		const phCollider *other);

	phInst *Inst;                        // +0x04
	unsigned short LevelIndex;           // +0x08
	phBound *Bound;                      // +0x0C
	phInertialCS *InertialCS;            // +0x10
	Matrix34 *Matrix;                    // +0x14, that of InertialCS, or of Inst if they differ
	Matrix34 LastMatrix;                 // +0x18
	Vector3 LastVelocity;                // +0x48
	Vector3 LastAngVelocity;             // +0x54
	float MaxMove;                       // +0x60, how far any point of the object can move in one frame
	phSleep *Sleep;                      // +0x64
	float MaxPush2;                      // +0x68
	const phInst *PushInst;              // +0x6C, the instance that gave the longest push
	const phInst *LastPushInst;          // +0x70
	bool IsReset;                        // +0x74
	bool IsSlow;                         // +0x75
	bool Unknown76;                      // +0x76
};

#endif
