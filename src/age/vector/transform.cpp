#include "transform.h"
#include "matrix34.h"


// 0x0060CB00
void Transform::ToMatrix34(Matrix34 &m) const
{
	m.FromQuaternion(Rotation);
	m.d.Set(Position);
}

// 0x0060CB30
void Transform::Dot(const Vector3 &v, Vector3 &out) const
{
	Rotation.Transform(v, out);
	out.Add(Position);
}

// 0x0060CB70
void Transform::Identity()
{
	Rotation.Identity();
	Position.Zero();
}

// 0x0060CB90
void Transform::Zero()
{
	Rotation.Zero();
	Position.Zero();
}

// 0x0060CBB0
void Transform::Set(const Transform &t)
{
	Rotation.Set(t.Rotation);
	Position.Set(t.Position);
}

// 0x0060CBE0
void Transform::FromMatrix34(const Matrix34 &m)
{
	Rotation.FromMatrix34(m);
	Position.Set(m.d);
}

// 0x0060CC10
void Transform::Inverse(const Transform &t)
{
	Rotation.Conjugate(t.Rotation);
	Rotation.Transform(t.Position, Position);
	Position.Negate();
}

// 0x0060CC60
void Transform::Dot(const Transform &s, const Transform &t)
{
	s.Dot(t.Position, Position);
	Rotation.Multiply(s.Rotation, t.Rotation);
}

// 0x0060CC90
void Transform::Dot(const Transform &t)
{
	Vector3 position;
	Dot(t.Position, position);
	Position.Set(position);
	Rotation.Multiply(t.Rotation);
}
