// A part of an object with joints. The class names, members and most functions have our names; the functions are in linkedics.cpp
// or in a file after it whose name the exe does not have.
#ifndef PH_LINK_H
#define PH_LINK_H

#include "vector/mathutil.h"
#include "vector/transform.h"

// Where a link is and how it moves. An object has an array with one for each link.
class phLinkState {
public:
	phLinkState();
	~phLinkState();

	void GetAxis(Vector3 &axis) const;	// the axis of an elbow in the world
	float GetAngle() const { return Relative.x; }

	const Transform *Parent;             // +0x00, that of the parent, or of the whole object
	const Transform *LastParent;         // +0x04
	Transform Local;                     // +0x08, from the parent to the link
	Transform Global;                    // +0x24
	Transform LastGlobal;                // +0x40
	Quaternion Relative;                 // +0x5C, how far the joint is turned. An elbow only uses x, as an angle.
	Vector3 AngVelocity;                 // +0x6C, relative to the parent. An elbow only uses x.
	Vector3 Push;                        // +0x78, a turn that is done at the next update
	Vector3 LocalVelocity;               // +0x84, of the joint itself
	bool IsAtLimit;                      // +0x90
};

class phLink {
public:
	phLink();
	virtual ~phLink();
	virtual void Reset(phLinkState &state) const;
	virtual void Update(phLinkState *states, float seconds, const Vector3 &velocity, const Vector3 &angVelocity,
		const Vector3 &up, float gravity) const = 0;
	virtual void ApplyImpulse(phLinkState *states, const Vector3 &impulse, const Vector3 &position, const Vector3 &angVelocity,
		const Vector3 &center, Vector3 *velocity) const = 0;
	virtual void Push(phLinkState *states, Vector3 &push, const Vector3 &position) const;
	virtual void SetAngleLimit(float limit) = 0;
	virtual bool Center(phLinkState &state, float time, float seconds) const = 0;	// turns it back to the start
	virtual void GetMatrix(Matrix34 &matrix) const;
	virtual void GetTransform(Transform &transform) const = 0;
	virtual void GetAngVelocity(const phLinkState *states, Vector3 &velocity) const = 0;
	virtual void GetInvMassMatrix(const phLinkState *states, const Vector3 &position, Matrix34 &matrix, const Vector3 &normal) const;
	virtual void GetLocalVelocity(const phLinkState *states, const Vector3 &position, const Vector3 &angVelocity, Vector3 &velocity) const;
	virtual void SetTransform(phLinkState &state, const Transform &transform) const;

	void Zero(phLinkState &state) const;
	void SetInertia(float length, float inertia);

	phLink *Parent;                      // +0x04
	Vector3 Offset;                      // +0x08, from the joint of the parent to this one
	float InvAngInertia;                 // +0x14
	float Flex;                          // +0x18
	float Damping;                       // +0x1C
	int Bound;                           // +0x20
	int Index;                           // +0x24
};

// Turns round all axes.
class phBallLink : public phLink {
public:
	phBallLink();
	virtual ~phBallLink();
	virtual void Reset(phLinkState &state) const;
	virtual void Update(phLinkState *states, float seconds, const Vector3 &velocity, const Vector3 &angVelocity,
		const Vector3 &up, float gravity) const;
	virtual void ApplyImpulse(phLinkState *states, const Vector3 &impulse, const Vector3 &position, const Vector3 &angVelocity,
		const Vector3 &center, Vector3 *velocity) const;
	virtual void Push(phLinkState *states, Vector3 &push, const Vector3 &position) const;
	virtual void SetAngleLimit(float limit);
	virtual bool Center(phLinkState &state, float time, float seconds) const;
	virtual void GetMatrix(Matrix34 &matrix) const;
	virtual void GetTransform(Transform &transform) const;
	virtual void GetAngVelocity(const phLinkState *states, Vector3 &velocity) const;
	virtual void GetInvMassMatrix(const phLinkState *states, const Vector3 &position, Matrix34 &matrix, const Vector3 &normal) const;
	virtual void GetLocalVelocity(const phLinkState *states, const Vector3 &position, const Vector3 &angVelocity, Vector3 &velocity) const;
	virtual void SetTransform(phLinkState &state, const Transform &transform) const;

	Quaternion CenterOrient;             // +0x28
	Quaternion InitOrient;               // +0x38
	float CosLimit;                      // +0x48, of half the angle
	float SinLimit;                      // +0x4C
};

// Turns round its x axis.
class phElbowLink : public phLink {
public:
	phElbowLink();
	virtual ~phElbowLink();
	virtual void Reset(phLinkState &state) const;
	virtual void Update(phLinkState *states, float seconds, const Vector3 &velocity, const Vector3 &angVelocity,
		const Vector3 &up, float gravity) const;
	virtual void ApplyImpulse(phLinkState *states, const Vector3 &impulse, const Vector3 &position, const Vector3 &angVelocity,
		const Vector3 &center, Vector3 *velocity) const;
	virtual void Push(phLinkState *states, Vector3 &push, const Vector3 &position) const;
	virtual void SetAngleLimit(float limit);
	virtual bool Center(phLinkState &state, float time, float seconds) const;
	virtual void GetMatrix(Matrix34 &matrix) const;
	virtual void GetTransform(Transform &transform) const;
	virtual void GetAngVelocity(const phLinkState *states, Vector3 &velocity) const;
	virtual void GetInvMassMatrix(const phLinkState *states, const Vector3 &position, Matrix34 &matrix, const Vector3 &normal) const;
	virtual void GetLocalVelocity(const phLinkState *states, const Vector3 &position, const Vector3 &angVelocity, Vector3 &velocity) const;
	virtual void SetTransform(phLinkState &state, const Transform &transform) const;

	void AddPush(phLinkState &state, float push) const;

	float AngleLimit;                    // +0x28
	float CenterAngle;                   // +0x2C
	float InitAngle;                     // +0x30
};

#endif
