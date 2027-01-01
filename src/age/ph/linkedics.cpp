// The file name is in the exe, the other names are ours.
#include "core/new.h"
#include "ph/impact.h"
#include "ph/linkedics.h"


// 0x00599B80
phLinkedBody::phLinkedBody()
{
	Links = 0;
	Unknown04 = 0.0f;
	Unknown08 = 0.0f;
	BoundLinks = 0;
	NumLinks = 0;
}

// 0x00599BA0
void phLinkedBody::Init(int numLinks, int numBounds)
{
	NumLinks = numLinks;
#line 62
	Links = NEW phLink *[numLinks];
	for (int i = 0; i < NumLinks; i++)
		Links[i] = 0;
	Unknown04 = 1.0f;
	Unknown08 = 1.0f;
#line 70
	BoundLinks = NEW int[numBounds];
	for (int j = 0; j < numBounds; j++)
		BoundLinks[j] = -1;
}

// 0x00599C30
void phLinkedBody::Kill()
{
	if (Links) {
		for (int i = 0; i < NumLinks; i++)
			delete Links[i];
		delete[] Links;
		Links = 0;
	}
	delete[] BoundLinks;
	BoundLinks = 0;
}

// 0x0059A330
phLinkedBody::~phLinkedBody()
{
	Kill();
}

// 0x00599C80
void phLinkedBody::InitLink(phLink *link, float angleLimit, const Vector3 &offset, float length, float inertia, float flex,
	float damping, int parent)
{
	link->SetAngleLimit(angleLimit);
	link->SetInertia(length, inertia);
	link->Offset.Set(offset);
	link->Flex = flex;
	link->Damping = damping;
	if (parent >= 0)
		link->Parent = Links[parent];
}

// 0x0059A340
void phLinkedBody::AddBallLink(int link, int bound, float angleLimit, const Vector3 &centerOrient, const Vector3 &initOrient,
	const Vector3 &offset, float length, float inertia, float flex, float damping, int parent)
{
#line 99
	phBallLink *ball = NEW phBallLink;
	Links[link] = ball;
	BoundLinks[bound] = link;
	ball->Index = link;
	ball->Bound = bound;
	Quaternion orient;
	orient.FromRotation(centerOrient);
	ball->CenterOrient.Set(orient);
	orient.FromRotation(initOrient);
	ball->InitOrient.Set(orient);
	InitLink(ball, angleLimit, offset, length, inertia, flex, damping, parent);
}

// 0x0059A410
void phLinkedBody::AddElbowLink(int link, int bound, float angleLimit, float centerAngle, float initAngle, const Vector3 &offset,
	float length, float inertia, float flex, float damping, int parent)
{
#line 118
	phElbowLink *elbow = NEW phElbowLink;
	Links[link] = elbow;
	BoundLinks[bound] = link;
	elbow->Index = link;
	elbow->Bound = bound;
	elbow->CenterAngle = centerAngle;
	elbow->InitAngle = initAngle;
	InitLink(elbow, angleLimit, offset, length, inertia, flex, damping, parent);
}

// 0x00599CE0
phLinkedICS::phLinkedICS()
{
	Body = 0;
	LinkStates = 0;
	MaxLinks = 0;
	Unknown1EC = true;
}

// 0x0059A550
phLinkedICS::~phLinkedICS()
{
	delete[] LinkStates;
}

// 0x0059A490
void phLinkedICS::Init(int maxLinks)
{
	MaxLinks = maxLinks;
	Unknown1ED = false;
	Unknown1EE = false;
	LastInverse.Identity();
	Inverse.Identity();
#line 176
	LinkStates = NEW phLinkState[MaxLinks];
}

// 0x00599E50
void phLinkedICS::SetBody(phLinkedBody *body)
{
	Body = body;
	Unknown1EC = true;
	for (int i = body->NumLinks - 1; i >= 0; i--) {
		phLink *link = Body->Links[i];
		phLinkState &state = LinkStates[i];
		if (link->Parent) {
			phLinkState &parent = LinkStates[link->Parent->Index];
			state.Parent = &parent.Global;
			state.LastParent = &parent.LastGlobal;
		} else {
			state.Parent = &Inverse;
			state.LastParent = &LastInverse;
		}
		Transform transform;
		link->GetTransform(transform);
		state.Local.Set(transform);
		state.LastGlobal.Set(state.Global);
		state.Global.Dot(*state.Parent, state.Local);
	}
}

// 0x0059A300
void phLinkedICS::SetLink(int link, const Transform &transform)
{
	Body->Links[link]->SetTransform(LinkStates[link], transform);
}

// 0x00599D10
void phLinkedICS::UpdateTransforms()
{
	LastInverse.Set(Inverse);
	Inverse.FromMatrix34(Matrix);
}

// 0x00599D40
void phLinkedICS::Reset()
{
	phInertialCS::Reset();
	if (Unknown1ED) {
		for (int i = 0; i < Body->NumLinks; i++)
			Body->Links[i]->Zero(LinkStates[i]);
		Unknown1ED = false;
		Unknown1EE = false;
	}
}

// 0x00599DB0
void phLinkedICS::Zero()
{
	phInertialCS::Zero();
	for (int i = 0; i < Body->NumLinks; i++)
		Body->Links[i]->Reset(LinkStates[i]);
}

// 0x00599E00
void phLinkedICS::Freeze()
{
	phInertialCS::Freeze();
	if (!Unknown1ED) {
		for (int i = 0; i < Body->NumLinks; i++)
			Body->Links[i]->Zero(LinkStates[i]);
	}
}

// 0x00599F30
void phLinkedICS::GetInvMassMatrix(const phImpactContact &contact, Matrix34 &matrix, bool isA) const
{
	if (isA)
		phInertialCS::GetInvMassMatrix(contact.PositionA, matrix, isA);
	else
		phInertialCS::GetInvMassMatrix(contact.PositionB, matrix, isA);
	if (Unknown1EC) {
		Vector3 normal;
		int part = contact.GetPart(isA, normal);
		int link = Body->BoundLinks[part];
		if (link >= 0) {
			if (isA)
				Body->Links[link]->GetInvMassMatrix(LinkStates, contact.PositionA, matrix, normal);
			else
				Body->Links[link]->GetInvMassMatrix(LinkStates, contact.PositionB, matrix, normal);
		}
	}
}

// 0x00599FC0
void phLinkedICS::GetLocalVelocity(const Vector3 &position, Vector3 &velocity, int part)
{
	phInertialCS::GetLocalVelocity(position, velocity, 0);
	if (Unknown1EC) {
		int link = Body->BoundLinks[part];
		if (link >= 0)
			Body->Links[link]->GetLocalVelocity(LinkStates, position, AngVelocity, velocity);
	}
}

// 0x0059A020
void phLinkedICS::ApplyImpulse(const Vector3 &impulse, const Vector3 &position, int part)
{
	Impulse.Add(impulse);
	Vector3 turn;
	turn.Set(position);
	turn.Subtract(Matrix.d);
	turn.Cross(impulse);
	AngImpulse.Add(turn);
	if (Unknown1EC) {
		int link = Body->BoundLinks[part];
		if (link >= 0) {
			Vector3 angVelocity;
			float x = turn.Dot(Matrix.a) * InvAngInertia.x;
			float y = turn.Dot(Matrix.b) * InvAngInertia.y;
			float z = turn.Dot(Matrix.c) * InvAngInertia.z;
			angVelocity.Set(Matrix.a);
			angVelocity.Scale(x);
			angVelocity.AddScaled(Matrix.b, y);
			angVelocity.AddScaled(Matrix.c, z);
			Body->Links[link]->ApplyImpulse(LinkStates, impulse, position, angVelocity, Matrix.d, 0);
		}
	}
	if (Unknown1ED)
		Unknown1EE = true;
}

// 0x0059A210
void phLinkedICS::Push(const Vector3 &push, const Vector3 &position, int part)
{
	if (Unknown1EC) {
		int link = Body->BoundLinks[part];
		if (link >= 0) {
			Vector3 rest = push;
			Body->Links[link]->Push(LinkStates, rest, position);
			phInertialCS::Push(rest, Vector3(0.0f, 0.0f, 0.0f), -1);
			return;
		}
	}
	phInertialCS::Push(push, Vector3(0.0f, 0.0f, 0.0f), -1);
}

// 0x0059A2D0
void phLinkedICS::MoveICS()
{
	phInertialCS::MoveICS();
	Inverse.Position.Set(Matrix.d);
}

// 0x0059A530
void phLinkedICS::UpdateSample(float seconds)
{
	phInertialCS::UpdateSample(seconds);
	UpdateTransforms();
}
