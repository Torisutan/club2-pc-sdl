// The file name is in the style of the others. A hotdog is a cylinder along y with half a sphere at each end.
#include "ph/bound.h"
#include "ph/intersection.h"
#include "ph/materialmgr.h"
#include "ph/mathinertia.h"
#include "data/tokenizer.h"
#include "vector/mathutil.h"
#include "vector/geometry.h"
#include "vector/sumorder.h"
#include "ph/swap.h"
#include "ph/impact.h"
#include "ph/collisionprim.h"
#include "ph/octree.h"


// Our name.
inline float Square(float x)
{
	return x * x;
}

// 0x005CA8D0
void phBoundHotdog::SetSize(float radius, float length)
{
	HotdogRadius = radius;
	Length = length;
	Radius = length * 0.5f + radius;
	Offset.Zero();
	CalculateExtents();
}

// 0x005CA910
phBoundHotdog::~phBoundHotdog()
{
}

// 0x005CA920
float phBoundHotdog::GetVolume() const
{
	return HotdogRadius * ((HotdogRadius * (4.0f / 3.0f) + Length) * HotdogRadius) * 3.14159265f;
}

// 0x005CA940
phMaterial *phBoundHotdog::GetMaterialByIndex(int index) const
{
	return Material;
}

// 0x005CA950
void phBoundHotdog::SetMaterial(phMaterial *material)
{
	Material = material;
}

// 0x005CA960
phMaterial *phBoundHotdog::GetMaterial(int index, int part) const
{
	return Material;
}

// 0x005CA9F0
void phBoundHotdog::CalculateExtents()
{
	Radius = Length * 0.5f + HotdogRadius;
	Max.Set(HotdogRadius, Radius, HotdogRadius);
	Min.Negate(Max);
	Unknown3C = Radius;
	if (IsOffset) {
		Max.Add(Offset);
		Min.Add(Offset);
		Vector3 end(Offset.x, fabsf(Offset.y) + Length * 0.5f, Offset.z);
		Unknown3C = end.Mag() + HotdogRadius;
	}
	UpdateTolerance();
}

// 0x005CAAB0
void phBoundHotdog::SetOffset(const Vector3 &offset)
{
	phBound::SetOffset(offset);
	CalculateExtents();
}

// 0x005CAAD0
void phBoundHotdog::ShiftOffset(const Vector3 &offset)
{
	Vector3 sum;
	sum.Add(Offset, offset);
	SetOffset(sum);
}

// 0x005CAB10
Vector3 phBoundHotdog::ComputeAngInertia(float mass) const
{
	Vector3 angInertia;
	ComputeHotdogAngInertia(mass, HotdogRadius, Length, angInertia);
	return angInertia;
}

// 0x005CAB50
float phBoundHotdog::GetExtent(const Vector3 &direction) const
{
	Vector3 unit(direction);
	unit.Normalize();
	return unit.DotProduct(Offset) + fabsf(direction.y) * Length * 0.5f + HotdogRadius;
}


// 0x005CABB0
bool phBoundHotdog::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	float half = Length * 0.5f;
	Vector3 local(center);
	if (IsOffset)
		local.Subtract(Offset);
	float distance2;
	if (local.y > half) {
		local.y -= half;
		distance2 = local.x * local.x + local.y * local.y + local.z * local.z;
		if (distance2 > Square(radius + HotdogRadius))
			return false;
		normal.Set(local);
	} else if (local.y < -half) {
		local.y += half;
		distance2 = local.y * local.y + local.x * local.x + local.z * local.z;
		if (distance2 > Square(radius + HotdogRadius))
			return false;
		normal.Set(local);
	} else {
		distance2 = local.x * local.x + local.z * local.z;
		if (distance2 > Square(radius + HotdogRadius))
			return false;
		normal.Set(local.x, 0.0f, local.z);
	}
	normal.Normalize();
	depth = radius + HotdogRadius - sqrtf(distance2);
	position.Set(center);
	position.SubtractScaled(normal, radius - depth);
	return true;
}

// 0x005CAD60
bool phBoundHotdog::IsInside(const Vector3 &point) const
{
	float end = Length * 0.5f + HotdogRadius;
	if (point.y > end)
		return false;
	if (point.y < -end)
		return false;
	float radius = HotdogRadius;
	float distance2 = point.x * point.x + point.z * point.z;
	if (distance2 > Square(radius))
		return false;
	float half = Length * 0.5f;
	if (point.y > half) {
		float y = point.y - half;
		if (y * y + distance2 > Square(HotdogRadius))
			return false;
	}
	if (point.y < -half) {
		float y = point.y + half;
		if (y * y + distance2 > Square(HotdogRadius))
			return false;
	}
	return true;
}


inline void SwapFloats(float &a, float &b)
{
	float old = a;
	a = b;
	b = old;
}

// 0x005CAE40
int phBoundHotdog::FindHits(const Vector3 &start, const Vector3 &end, float *t1, float *t2, float *along1, float *along2, int *part1,
	int *part2) const
{
	*t1 = -1.0f;
	*t2 = -1.0f;
	*part1 = -1;
	*part2 = -1;
	float half = Length * 0.5f;
	Vector3 move(end);
	move.Subtract(start);
	float moveZ2 = move.z * move.z;
	float moveX2 = move.x * move.x;
	float flat2 = moveX2 + moveZ2;
	float y1, y2;
	if (flat2 > 1e-6f) {
		Vector3 side(-move.z, 0.0f, move.x);
		side.Normalize();
		if (fabsf(start.DotProduct(side)) > HotdogRadius)
			return 0;
		float b = start.x * move.x + start.z * move.z;
		float root = b * b - (start.x * start.x + start.z * start.z - Square(HotdogRadius)) * flat2;
		root = root > 0.0f ? sqrtf(root) : 0.0f;
		float inv = 1.0f / flat2;
		*t1 = (-b - root) * inv;
		*t2 = (root - b) * inv;
		y1 = start.y + move.y * *t1;
		y2 = start.y + move.y * *t2;
		float low = -half;
		if (y1 >= low && y1 <= half)
			*part1 = 2;
		bool isEndHit = true;
		if (y2 >= low && y2 <= half) {
			*part2 = 2;
			isEndHit = *part1 != 2;
		}
		if (isEndHit) {
			float move2 = move.y * move.y + moveX2 + moveZ2;
			float inv2 = 1.0f / move2;
			Vector3 local;
			if (y1 < low || y2 < low) {
				local.Set(start.x, start.y + half, start.z);
				b = local.Dot(move);
				root = b * b - (local.Mag2() - HotdogRadius * HotdogRadius) * move2;
				if (root >= 0.0f) {
					root = sqrtf(root);
					if (y1 < low) {
						*part1 = 0;
						*t1 = (-b - root) * inv2;
					}
					if (y2 < low) {
						*part2 = 0;
						*t2 = (root - b) * inv2;
					}
				}
			}
			if (y1 > half || y2 > half) {
				local.Set(start.x, start.y - half, start.z);
				b = local.Dot(move);
				root = b * b - (local.Mag2() - HotdogRadius * HotdogRadius) * move2;
				if (root >= 0.0f) {
					root = sqrtf(root);
					if (y1 > half) {
						*part1 = 1;
						*t1 = (-b - root) * inv2;
					}
					if (y2 > half) {
						*part2 = 1;
						*t2 = (root - b) * inv2;
					}
				}
			}
		}
	} else {
		float root = HotdogRadius * HotdogRadius - (start.x * start.x + start.z * start.z);
		if (root <= 0.0f)
			return 0;
		root = sqrtf(root);
		*part1 = 0;
		y1 = root - half;
		float inv = 1.0f / move.y;
		*t1 = (y1 - start.y) * inv;
		y2 = root + half;
		*part2 = 1;
		*t2 = (y2 - start.y) * inv;
	}
	float invLength = 1.0f / Length;
	if (*part1 >= 0 && *t1 >= 0.0f && *t1 <= 1.0f) {
		*along1 = (y1 + half) * invLength;
		if (*part2 >= 0 && *t2 >= 0.0f && *t2 <= 1.0f) {
			*along2 = (y2 + half) * invLength;
			if (*t1 > *t2) {
				SwapFloats(*t1, *t2);
				SwapFloats(*along1, *along2);
				Swap(*part1, *part2);
			}
			return 2;
		}
		return 1;
	}
	if (*part2 >= 0 && *t2 >= 0.0f && *t2 <= 1.0f) {
		*t1 = *t2;
		*along1 = (y2 + half) * invLength;
		*part1 = *part2;
		return 1;
	}
	return 0;
}

// 0x005CB390
Vector3 phBoundHotdog::ComputeNormal(const Vector3 &position, int part) const
{
	Vector3 normal;
	if (part == 2) {
		normal.Set(position.x, 0.0f, position.z);
	} else if (part == 1) {
		normal.Set(position);
		normal.y -= Length * 0.5f;
	} else {
		normal.Set(position);
		normal.y += Length * 0.5f;
	}
	normal.Normalize();
	return normal;
}


// 0x005CB410
bool phBoundHotdog::TestImpactSphere(phImpact *impact)
{
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	Vector3 center(matrixB.d);
	center.Subtract(matrixA.d);
	Vector3 movement;
	ComputeRelativeMovement(matrixA, impact->LastMatrixA, impact->LastMatrixB, center, movement);
	{
		Vector3 before(movement);
		movement.x = (before.x * matrixA.a.x + before.y * matrixA.a.y) + before.z * matrixA.a.z;
		movement.y = (before.y * matrixA.b.y + before.z * matrixA.b.z) + before.x * matrixA.b.x;
		movement.z = (before.y * matrixA.c.y + before.z * matrixA.c.z) + before.x * matrixA.c.x;
	}
	const phBound *boundB = impact->BoundB;
	if (boundB->IsOffset)
		center.Add(boundB->Offset);
	Vector3 end;
	UnTransform3x3InOrder<132, 231, 231>(end, center, matrixA);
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
		movement.Scale(movement.InvLength());
		positionB.AddScaled(position, movement, depth);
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
	int part;
	if (normal.y > 1e-12f)
		part = 1;
	else if (normal.y < -1e-12f)
		part = 0;
	else
		part = 2;
	normal.Negate();
	TransformInOrder<231, 123, 123>(position, position, matrixA);
	TransformInOrder<231, 123, 123>(positionB, positionB, matrixA);
	{
		Vector3 before(normal);
		normal.x = (before.x * matrixA.a.x + before.y * matrixA.b.x) + before.z * matrixA.c.x;
		normal.y = (before.y * matrixA.b.y + before.z * matrixA.c.y) + before.x * matrixA.a.y;
		normal.z = (before.y * matrixA.b.z + before.z * matrixA.c.z) + before.x * matrixA.a.z;
	}
	impact->AddContact(position, positionB, normal, depth, 0, part, 0);
	return true;
}


// 0x005CB7F0
bool phBoundHotdog::TestImpactHotdog(phImpact *impact)
{
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	Vector3 offset(matrixB.d);
	offset.Subtract(matrixA.d);
	Vector3 movement;
	ComputeRelativeMovement(matrixA, impact->LastMatrixA, impact->LastMatrixB, offset, movement);
	float x = movement.DotProduct(matrixA.a);
	float y = movement.Dot(matrixA.b);
	movement.z = movement.Dot(matrixA.c);
	movement.x = x;
	movement.y = y;
	const phBoundHotdog *other = (const phBoundHotdog *)impact->BoundB;
	float radiusB = other->GetHotdogRadius();
	float lengthB = other->GetLength();
	// Both axes in the space of A, with y along the axis of A.
	Vector3 startB(0.0f, lengthB * -0.5f, 0.0f);
	if (other->IsOffset)
		startB.Add(other->Offset);
	Vector3 world;
	TransformInOrder<132, 132, 132>(world, startB, matrixB);
	UnTransformInOrder<231, 231, 231>(startB, world, matrixA);
	world.Scale(matrixB.b, lengthB);
	Vector3 axisB;
	UnTransform3x3InOrder<231, 231, 231>(axisB, world, matrixA);
	Vector3 startA(0.0f, Length * -0.5f, 0.0f);
	if (IsOffset)
		startA.Add(Offset);
	Vector3 axisA(0.0f, Length, 0.0f);
	float t1, t2;
	FindTValuesSegToSeg(startA, axisA, startB, axisB, &t1, &t2);
	Vector3 position;
	position.AddScaled(startA, axisA, t1);
	Vector3 normal;
	normal.AddScaled(startB, axisB, t2);
	normal.Negate();
	normal.Add(position);
	float mag2 = Dot132(normal, normal);
	float depth;
	int partA, partB;
	Vector3 positionB;
	if (mag2 > 1e-6f) {
		float distance = sqrtf(mag2);
		float reach = radiusB + HotdogRadius;
		depth = reach - distance;
		if (depth < 0.0f)
			return false;
		normal.InvScale(distance);
		if (Dot123(normal, movement) < -distance) {
			normal.Negate();
			depth = reach * 2.0f - depth;
		}
		world.Cross(axisA, axisB);
		float area = lengthB * Length;
		if (!(Dot132(world, world) < area * area * 0.001225f) && !(t1 > 0.0f && t1 < 1.0f) && !(t2 > 0.0f && t2 < 1.0f)) {
			// Two contacts, where the cylinders begin and end to lie next to each other.
			float endA = axisA.y + startA.y;
			float endB = axisB.y + startB.y;
			float along;
			int partA2, partB2;
			if (startA.y < startB.y) {
				float inv = 1.0f / Length;
				partA = 2;
				partB = 0;
				t1 = (startB.y - startA.y) * inv;
				along = (endB - startA.y) * inv;
				if (along > 1.0f) {
					along = 1.0f;
					partA2 = 1;
					partB2 = 2;
				} else {
					partA2 = 2;
					partB2 = 1;
				}
			} else if (startA.y > endB) {
				float inv = 1.0f / Length;
				partA = 2;
				partB = 1;
				t1 = (endB - startA.y) * inv;
				along = (startB.y - startA.y) * inv;
				if (along < 0.0f) {
					along = 0.0f;
					partA2 = 1;
					partB2 = 2;
				} else {
					partA2 = 2;
					partB2 = 0;
				}
			} else {
				t1 = 0.0f;
				partA = 0;
				partB = 2;
				float t = (endA - startB.y) / lengthB;
				if (t < 0.0f) {
					partA2 = 2;
					partB2 = 0;
					along = (startB.y - startA.y) / Length;
				} else if (t > 1.0f) {
					partA2 = 2;
					partB2 = 1;
					along = (endB - startA.y) / Length;
				} else {
					along = 1.0f;
					partA2 = 1;
					partB2 = 2;
				}
			}
			world.AddScaled(startA, axisA, t1);
			TransformInOrder<231, 123, 123>(position, world, matrixA);
			Transform3x3InOrder<231, 123, 123>(normal, normal, matrixA);
			position.SubtractScaled(normal, HotdogRadius);
			positionB.AddScaled(position, normal, depth);
			if (impact->AddContact(position, positionB, normal, depth, 0, partA, partB))
				return true;
			world.AddScaled(startA, axisA, along);
			depth = radiusB + HotdogRadius - DistanceLineToPoint(startB, axisB, world);
			if (depth < 0.0f)
				return true;
			TransformInOrder<231, 123, 123>(position, world, matrixA);
			position.SubtractScaled(normal, HotdogRadius);
			positionB.AddScaled(position, normal, depth);
			impact->AddContact(position, positionB, normal, depth, 0, partA2, partB2);
			return true;
		}
		if (t1 <= 0.0f)
			partA = 0;
		else if (t1 >= 1.0f)
			partA = 1;
		else
			partA = 2;
		if (t2 <= 0.0f)
			partB = 0;
		else if (t2 >= 1.0f)
			partB = 1;
		else
			partB = 2;
	} else {
		// The axes meet.
		normal.Set(axisB.z, 0.0f, -axisB.x);
		if (!(t1 <= 0.0f || t1 >= 1.0f)) {
			if (t2 <= 0.0f)
				normal.Set(axisB.x, 0.0f, axisB.z);
			else if (t2 >= 1.0f)
				normal.Set(-axisB.x, 0.0f, -axisB.z);
		} else {
			normal.Cross(axisB);
		}
		mag2 = normal.Mag2();
		if (mag2 > 1e-6f) {
			normal.InvScale(sqrtf(mag2));
			if (Dot123(normal, movement) < 0.0f)
				normal.Negate();
		} else {
			mag2 = movement.Length2();
			if (mag2 > 1e-6f)
				normal.Scale(movement, 1.0f / sqrtf(mag2));
			else
				normal.Set(1.0f, 0.0f, 0.0f);
		}
		depth = radiusB + HotdogRadius;
		partA = 2;
		partB = 2;
	}
	TransformInOrder<231, 123, 123>(position, position, matrixA);
	Transform3x3InOrder<231, 231, 231>(normal, normal, matrixA);
	positionB.SubtractScaled(position, normal, HotdogRadius - depth);
	position.SubtractScaled(normal, HotdogRadius);
	impact->AddContact(position, positionB, normal, depth, 0, partA, partB);
	return true;
}

// 0x005CC3E0
bool phBoundHotdog::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchToken("length:");
	float length = tokenizer.GetFloat();
	tokenizer.MatchToken("radius:");
	float radius = tokenizer.GetFloat();
	SetSize(radius, length);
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
		if (tokenizer.GetInt() == 1)
			Material = phMaterialMgr::GetInstance()->Load(tokenizer);
	}
	return true;
}

// 0x005CC4E0
bool phBoundHotdog::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	float length = tokenizer.GetFloat();
	float radius = tokenizer.GetFloat();
	SetSize(radius, length);
	Vector3 v;
	tokenizer.GetVector(v);
	SetOffset(v);
	tokenizer.GetVector(v);
	SetCentroid(v);
	if (tokenizer.GetInt() == 1)
		Material = phMaterialMgr::GetInstance()->Load(tokenizer.GetStream());
	return true;
}

// 0x005CC580
bool phBoundHotdog::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("length: ");
	tokenizer.Put(Length);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("radius: ");
	tokenizer.Put(HotdogRadius);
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
	if (NumMaterials == 1) {
		Material->Save(tokenizer);
		tokenizer.PutDelimiter("\n");
	}
	return true;
}

// 0x005CC6C0
bool phBoundHotdog::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.Put(Length);
	tokenizer.Put(HotdogRadius);
	tokenizer.Put(Offset);
	tokenizer.Put(Centroid);
	tokenizer.Put(NumMaterials);
	if (NumMaterials)
		Material->SaveBinary(tokenizer.GetStream());
	return true;
}

// 0x005CC730
phBoundHotdog::phBoundHotdog()
{
	Type = HOTDOG;
	HotdogRadius = 1.0f;
	Length = 1.0f;
	NumMaterials = 1;
	phMaterialMgr::GetInstance();
	Material = phMaterialMgr::Default;
	Offset.Zero();
	CalculateExtents();
}


// 0x005CC7B0
int phBoundHotdog::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	Vector3 start(segment->StartPos);
	Vector3 end(segment->EndPos);
	if (IsOffset) {
		start.Subtract(Offset);
		end.Subtract(Offset);
	}
	if (IsInside(start) && IsInside(end))
		return 0;
	float t1, t2, along1, along2;
	int part1, part2;
	int count = FindHits(start, end, &t1, &t2, &along1, &along2, &part1, &part2);
	if (!count)
		return 0;
	if (!in || segment->Flag == 3)
		return 1;
	Vector3 move;
	move.Subtract(segment->EndPos, segment->StartPos);
	move.Scale(t1);
	start.Add(move);
	Vector3 normal = ComputeNormal(start, part1);
	start.Set(segment->StartPos);
	start.Add(move);
	move.Subtract(start, segment->EndPos);
	in->Set(start, normal, t1, normal.Dot(move), part1, true, 0);
	if (count == 1 || !out)
		return 1;
	move.Subtract(segment->StartPos, segment->EndPos);
	move.Scale(1.0f - t2);
	end.Add(move);
	normal = ComputeNormal(end, part2);
	start.Add(move, segment->EndPos);
	out->Set(start, normal, t2, normal.Dot(move), part2, false, 0);
	return 2;
}

// 0x005CCAC0
bool phBoundHotdog::TestPoint(const Vector3 &point, phIntersection *intersection) const
{
	Vector3 local(point);
	if (IsOffset)
		local.Subtract(Offset);
	if (!IsInside(local))
		return false;
	if (intersection) {
		float half = Length * 0.5f;
		float y;
		int part;
		if (local.y < -half) {
			y = local.y + half;
			part = 0;
		} else if (local.y > half) {
			y = local.y - half;
			part = 1;
		} else {
			y = 0.0f;
			part = 2;
		}
		local.y = y;
		float distance = local.Mag();
		Vector3 normal;
		normal.Set(local);
		normal.Scale(1.0f / distance);
		intersection->Set(point, normal, 0.0f, HotdogRadius - distance, part, false, 0);
	}
	return true;
}


// 0x005CCBE0
bool phBoundHotdog::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	Vector3 start(segment->StartPos);
	Vector3 end(segment->EndPos);
	if (IsOffset) {
		start.Subtract(Offset);
		end.Subtract(Offset);
	}
	if (IsInside(start))
		return false;
	float t1, t2, along1, along2;
	int part1, part2;
	if (!FindHits(start, end, &t1, &t2, &along1, &along2, &part1, &part2) || t1 > maxDistance)
		return false;
	if (!intersection || segment->Flag == 2)
		return true;
	end.Subtract(segment->EndPos, segment->StartPos);
	end.Scale(t1);
	start.Add(end);
	Vector3 normal = ComputeNormal(start, part1);
	start.Set(segment->StartPos);
	start.Add(end);
	end.Subtract(start, segment->EndPos);
	intersection->Set(start, normal, t1, normal.Dot(end), part1, true, 0);
	return true;
}

// 0x005CCDE0
bool phBoundHotdog::TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
	float &depth, bool isSweep) const
{
	Vector3 local(center);
	if (IsOffset)
		local.Subtract(Offset);
	if (!isSweep) {
		float half = Length * 0.5f;
		Vector3 start(0.0f, -half, 0.0f);
		Vector3 direction(0.0f, Length, 0.0f);
		float t1, t2;
		FindTValuesSegToSeg(local, axis, start, direction, &t1, &t2);
		position.AddScaled(local, axis, t1);
		depth = position.x * position.x + position.z * position.z;
		float reach2 = Square(radius + HotdogRadius);
		if (depth > reach2)
			return false;
		float y;
		if (t2 >= 1.0f) {
			y = half;
			depth += Square(position.y - half);
			if (depth > reach2)
				return false;
		} else if (t2 <= 0.0f) {
			y = -half;
			depth += Square(position.y + half);
			if (depth > reach2)
				return false;
		} else {
			y = t2 * Length - half;
		}
		if (depth > 1e-12f) {
			depth = sqrtf(depth);
			normal.Set(position.x, position.y - y, position.z);
			normal.InvScale(depth);
			depth = radius + HotdogRadius - depth;
			position.SubtractScaled(normal, radius - depth);
		} else {
			normal.Set(axis.z, 0.0f, -axis.x);
			depth = normal.Mag2();
			if (depth > 1e-12f)
				normal.InvScale(sqrtf(depth));
			else
				normal.Set(1.0f, 0.0f, 0.0f);
			depth = radius + HotdogRadius;
			position.SubtractScaled(normal, HotdogRadius);
		}
	} else {
		float oldRadius = HotdogRadius;
		HotdogRadius += radius;
		if (IsInside(local)) {
			HotdogRadius = oldRadius;
			return false;
		}
		float t1, t2, along1, along2;
		int part1, part2;
		int numHits;
		{
			Vector3 end;
			end.Add(local, axis);
			numHits = FindHits(local, end, &t1, &t2, &along1, &along2, &part1, &part2);
		}
		HotdogRadius = oldRadius;
		if (!numHits)
			return false;
		position.AddScaled(local, axis, t1);
		normal.Set(ComputeNormal(position, part1));
		if (Dot132(normal, axis) <= 0.0f) {
			depth = (1.0f - t1) * length;
			position.SubtractScaled(normal, radius);
		} else {
			return false;
		}
	}
	if (IsOffset)
		position.Add(Offset, position);
	return true;
}
