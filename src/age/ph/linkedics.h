// The file name linkedics.cpp is in the exe. The names are ours.
#ifndef PH_LINKEDICS_H
#define PH_LINKEDICS_H

#include "ph/collider.h"
#include "ph/link.h"

// The parts of an object with joints.
class phLinkedBody {
public:
	phLinkedBody();
	~phLinkedBody();
	void Init(int numLinks, int numBounds);
	void Kill();
	void AddBallLink(int link, int bound, float angleLimit, const Vector3 &centerOrient, const Vector3 &initOrient,
		const Vector3 &offset, float length, float inertia, float flex, float damping, int parent);
	void AddElbowLink(int link, int bound, float angleLimit, float centerAngle, float initAngle,
		const Vector3 &offset, float length, float inertia, float flex, float damping, int parent);

	phLink **Links;                      // +0x00
	float Unknown04;
	float Unknown08;
	int *BoundLinks;                     // +0x0C, the link of each bound, or -1
	int NumLinks;                        // +0x10

private:
	void InitLink(phLink *link, float angleLimit, const Vector3 &offset, float length, float inertia, float flex, float damping, int parent);
};

class phLinkedICS : public phInertialCS {
public:
	phLinkedICS();
	virtual ~phLinkedICS();
	virtual void Reset();
	virtual void Zero();
	virtual void Freeze();
	virtual void ApplyImpulse(const Vector3 &impulse, const Vector3 &position, int part);
	virtual void Push(const Vector3 &push, const Vector3 &position, int part);
	virtual void MoveICS();
	virtual void GetLocalVelocity(const Vector3 &position, Vector3 &velocity, int part);
	virtual void GetInvMassMatrix(const phImpactContact &contact, Matrix34 &matrix, bool isA) const;
	virtual void UpdateSample(float seconds);

	void Init(int maxLinks);
	void SetBody(phLinkedBody *body);
	void SetLink(int link, const Transform &transform);
	void UpdateTransforms();

	phLinkedBody *Body;                  // +0x1AC
	phLinkState *LinkStates;             // +0x1B0
	Transform Inverse;                   // +0x1B4
	Transform LastInverse;               // +0x1D0
	bool Unknown1EC;                     // +0x1EC, whether the links move
	bool Unknown1ED;
	bool Unknown1EE;
	int MaxLinks;                        // +0x1F0
};

#endif
