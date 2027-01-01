// The file name is in the style of the others. Names: see boundsphere.h and bound.h.
#include "ph/boundsphere.h"
#include "data/resource.h"
#include "data/tokenizer.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/mathinertia.h"
#include "ph/surface.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"


// Our name.
inline float Square(float x)
{
	return x * x;
}

// 0x005A0F00
phBoundSphere::~phBoundSphere()
{
}

// 0x005A0F10
float phBoundSphere::GetVolume() const
{
	return Radius * Radius * Radius * (4.0f / 3.0f * 3.14159265f);
}

// 0x005A0F30
phMaterial *phBoundSphere::GetMaterialByIndex(int index) const
{
	return Material;
}

// 0x005A0F40
void phBoundSphere::SetMaterial(phMaterial *material)
{
	Material = material;
}

// 0x005A0F50
phMaterial *phBoundSphere::GetMaterial(int index, int part) const
{
	return Material;
}

// 0x005A0F60
phBoundSphere::phBoundSphere(datResource &resource) : phBound(resource)
{
	Material = (phMaterial *)resource.Translate((int)Material, MAKE_MAGIC('P', 'M', 'T', '0'));
}

// 0x005A0FD0
void phBoundSphere::SetRadius(float radius)
{
	Radius = radius;
	CalculateExtents();
}

// 0x005A0FF0
void phBoundSphere::ShiftOffset(const Vector3 &offset)
{
	Vector3 sum;
	sum.Add(Offset, offset);
	phBound::SetOffset(sum);
	CalculateExtents();
}

// 0x005A1040
void phBoundSphere::CalculateExtents()
{
	Max.Set(Radius);
	Min.Set(-Radius);
	Unknown3C = Radius;
	if (IsOffset) {
		Max.Add(Offset);
		Min.Add(Offset);
		Unknown3C += Offset.Mag();
	}
	UpdateTolerance();
}

// 0x005A10D0
Vector3 phBoundSphere::ComputeAngInertia(float mass) const
{
	Vector3 angInertia;
	ComputeSphereAngInertia(mass, Radius, angInertia);
	return angInertia;
}

// 0x005A1110
bool phBoundSphere::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchToken("radius:");
	float radius = tokenizer.GetFloat();
	SetRadius(radius);
	Vector3 v;
	if (tokenizer.CheckToken("centroid:")) {
		tokenizer.GetVector(v);
		SetOffset(v);
	}
	if (tokenizer.CheckToken("cg:")) {
		tokenizer.GetVector(v);
		SetCentroid(v);
	} else if (IsOffset) {
		SetCentroid(Offset);
	}
	if (tokenizer.CheckToken("materials:")) {
		if (tokenizer.GetInt() > 0)
			Material = lvlMaterialMgr::GetInstance()->Load(tokenizer);
	}
	return true;
}

// 0x005A11E0
bool phBoundSphere::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchToken("radius:");
	float radius = tokenizer.GetFloat();
	SetRadius(radius);
	Vector3 v;
	tokenizer.GetVector(v);
	SetOffset(v);
	tokenizer.GetVector(v);
	SetCentroid(v);
	if (tokenizer.GetInt() == 1)
		Material = phMaterialMgr::GetInstance()->Load(tokenizer.GetStream());
	return true;
}

// 0x005A1280
bool phBoundSphere::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("radius: ");
	tokenizer.Put(Radius);
	tokenizer.PutDelimiter("\n");
	if (IsOffset) {
		tokenizer.PutDelimiter("centroid: ");
		tokenizer.Put(Offset);
		tokenizer.PutDelimiter("\n");
	}
	if (HasCentroid) {
		tokenizer.PutDelimiter("cg: ");
		tokenizer.Put(Centroid);
		tokenizer.PutDelimiter("\n");
	}
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("materials: ");
	tokenizer.Put(NumMaterials);
	tokenizer.PutDelimiter("\n");
	Material->Save(tokenizer);
	tokenizer.PutDelimiter("\n");
	return true;
}

// 0x005A1390
bool phBoundSphere::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.Put(Radius);
	tokenizer.Put(Offset);
	tokenizer.Put(Centroid);
	tokenizer.Put(NumMaterials);
	if (NumMaterials)
		Material->SaveBinary(tokenizer.GetStream());
	tokenizer.PutDelimiter("\n");
	return true;
}

// 0x005A1400
float phBoundSphere::GetExtent(const Vector3 &direction) const
{
	Vector3 v(direction);
	v.Normalize();
	return Offset.DotProduct(v) + Radius;
}


// 0x005A1450
bool phBoundSphere::TestImpactSphere(phImpact *impact)
{
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	Vector3 center(matrixB.d);
	center.Subtract(matrixA.d);
	Vector3 movement;
	FUN_0060f2b0(matrixA, impact->LastMatrixA, impact->LastMatrixB, center, movement);
	const phBound *boundB = impact->BoundB;
	if (boundB->IsOffset)
		center.Add(boundB->Offset);
	Vector3 end;
	matrixA.UnTransform3x3(center, end);
	Vector3 position(ORIGIN), normal(ORIGIN);
	Vector3 start;
	start.Subtract(end, movement);
	float radius = boundB->GetRadius();
	float depth = 0.0f;
	float length2 = movement.Mag2();
	Vector3 positionB;
	bool isHit;
	if (length2 > 1e-6f && TestHotdog(start, movement, radius, sqrtf(length2), position, normal, depth, true)) {
		isHit = true;
		movement.Normalize();
		positionB.AddScaled(position, movement, depth);
		depth = -(normal.DotProduct(movement) * depth);
	} else if (TestSphere(end, radius, position, normal, depth)) {
		isHit = true;
		positionB.SubtractScaled(position, normal, depth);
	} else {
		isHit = false;
	}
	if (!isHit)
		return false;
	center.Set(position);
	if (IsOffset)
		center.Subtract(Offset);
	normal.Negate();
	matrixA.Transform(position);
	matrixA.Transform(positionB);
	matrixA.Transform3x3(normal);
	impact->AddContact(position, positionB, normal, depth, 0, 0, 0);
	return true;
}

// 0x005A17E0
int phBoundSphere::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	float radius2 = Radius * Radius;
	Vector3 start(segment->StartPos);
	Vector3 end(segment->EndPos);
	if (IsOffset) {
		start.Subtract(Offset);
		end.Subtract(Offset);
	}
	if (start.Mag2() < radius2 && end.Mag2() < radius2)
		return 0;
	Vector3 direction;
	direction.Subtract(segment->EndPos, segment->StartPos);
	float t1, t2;
	int count = SegmentToSphereIntersections(start, direction, radius2, &t1, &t2);
	if (!count)
		return 0;
	if (!in || segment->Flag == 3)
		return 1;
	direction.Scale(t1);
	Vector3 position(segment->StartPos);
	position.Add(direction);
	Vector3 normal;
	normal.Add(direction, start);
	normal.Normalize();
	in->Set(position, normal, t1, 0.0f, 0, true, 0);
	if (count == 1 || !out)
		return 1;
	position.Subtract(segment->EndPos, segment->StartPos);
	position.Scale(t2);
	normal.Add(position, start);
	normal.Normalize();
	position.Add(segment->StartPos);
	out->Set(position, normal, t2, 0.0f, 0, false, 0);
	return 2;
}

// 0x005A1A80
bool phBoundSphere::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	float radius2 = Radius * Radius;
	Vector3 start(segment->StartPos);
	if (IsOffset)
		start.Subtract(Offset);
	if (start.Mag2() < radius2)
		return false;
	Vector3 direction(segment->EndPos);
	direction.Subtract(segment->StartPos);
	float t1, t2;
	if (!SegmentToSphereIntersections(start, direction, radius2, &t1, &t2) || t1 > maxDistance)
		return false;
	if (!intersection)
		return true;
	if (segment->Flag == 2)
		return true;
	direction.Scale(t1);
	Vector3 position(segment->StartPos);
	position.Add(direction);
	Vector3 normal;
	normal.Add(direction, start);
	normal.Normalize();
	intersection->Set(position, normal, t1, 0.0f, 0, true, 0);
	return true;
}

// 0x005A1C30
bool phBoundSphere::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	Vector3 v(center);
	if (IsOffset)
		v.Subtract(Offset);
	float distance2 = v.Length2();
	float totalRadius = Radius + radius;
	if (totalRadius * totalRadius > distance2) {
		float distance;
		if (distance2 > 1e-12f) {
			distance = sqrtf(distance2);
			normal.Scale(v, 1.0f / distance);
		} else {
			distance = 0.0f;
			normal.Set(0.0f, 1.0f, 0.0f);
		}
		depth = Radius + radius - distance;
		position.SubtractScaled(center, normal, radius - depth);
		return true;
	}
	return false;
}

// 0x005A1D50
bool phBoundSphere::TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
	float &depth, bool isSweep) const
{
	Vector3 start(center);
	if (IsOffset)
		start.Subtract(Offset);
	float t = FindTValueSegToOrigin(start, axis);
	position.AddScaled(start, axis, t);
	float distance2 = position.Mag2();
	depth = distance2;
	float reach = radius + Radius;
	float reach2 = reach * reach;
	if (distance2 > reach2)
		return false;
	if (distance2 > 0.0f) {
		if (!isSweep) {
			depth = sqrtf(distance2);
			normal.Scale(position, 1.0f / depth);
			depth = radius + Radius - depth;
			position.SubtractScaled(normal, radius - depth);
		} else {
			if (!(length > 0.0f) || t <= 0.0f)
				return false;
			start.Set(axis);
			float invLength = 1.0f / length;
			start.Scale(invLength);
			if (t >= 1.0f) {
				float move = -start.Dot(position);
				position.AddScaled(start, move);
				depth = position.Mag2();
				t += move * invLength;
			}
			float half2 = reach2 - depth;
			float half = half2 > 1e-6f ? sqrtf(half2) : 0.0f;
			depth = (1.0f - t) * length + half;
			if (depth > length)
				return false;
			position.SubtractScaled(start, half);
			normal.Normalize(position);
			position.SubtractScaled(normal, radius);
		}
	} else {
		if (!isSweep) {
			switch (FUN_0060fbc0(axis.x, axis.y, axis.z)) {
			case 2:
				normal.Set(axis.z * axis.x, axis.y * axis.z, -Square(axis.x) - Square(axis.y));
				break;
			case 1:
				normal.Set(axis.x * axis.y, -Square(axis.x) - Square(axis.z), axis.y * axis.z);
				break;
			case 0:
				normal.Set(-Square(axis.y) - Square(axis.z), axis.x * axis.y, axis.z * axis.x);
				break;
			}
			depth = normal.Mag2();
			if (depth > 0.0f) {
				normal.Scale(1.0f / sqrtf(depth));
				depth = radius + Radius;
			} else {
				normal.Set(0.0f, 1.0f, 0.0f);
				depth = radius + Radius;
			}
		} else {
			normal.Set(axis);
			if (length > 0.0f) {
				normal.Scale(-1.0f / length);
				depth = (1.0f - t) * length + radius + Radius;
				if (depth > length)
					return false;
			} else {
				return false;
			}
		}
		position.AddScaled(normal, Radius);
	}
	if (IsOffset)
		position.Add(Offset, position);
	return true;
}

// 0x005A21D0
phBoundSphere::phBoundSphere(float radius)
{
	Type = SPHERE;
	NumMaterials = 1;
	phMaterialMgr::GetInstance();
	Material = phMaterialMgr::Default;
	Radius = radius;
	Offset.Zero();
	CalculateExtents();
}

// The same function as phBoundForceField::TestPoint.
// 0x005A2400
bool phBoundSphere::TestPoint(const Vector3 &point, phIntersection *intersection) const
{
	Vector3 v(point);
	if (IsOffset)
		v.Subtract(Offset);
	float distance2 = v.Length2();
	if (distance2 > Radius * Radius)
		return false;
	if (intersection) {
		float distance = sqrtf(distance2);
		Vector3 normal;
		normal.Scale(v, 1.0f / distance);
		float depth = Radius - distance;
		intersection->Set(point, normal, 0.0f, depth, 0, false, 0);
	}
	return true;
}
