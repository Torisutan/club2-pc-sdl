#ifndef VECTOR_TRANSFORM_H
#define VECTOR_TRANSFORM_H

#include "vector/quaternion.h"

// A rotation and a position. All names in this class are ours.
class Transform {
public:
	Quaternion Rotation;
	Vector3 Position;

	void ToMatrix34(Matrix34 &m) const;
	void Dot(const Vector3 &v, Vector3 &out) const;
	void Identity();
	void Zero();
	void Set(const Transform &t);
	void FromMatrix34(const Matrix34 &m);
	void Inverse(const Transform &t);
	void Dot(const Transform &s, const Transform &t);
	void Dot(const Transform &t);
};

#endif
