// File name ours. An own file: phBoundPolygonal::GetNextSegment is compiled without knowing which registers BackupAbyPenetration keeps.
#include "ph/intersection.h"
#include "ph/tolerance.h"
#include "ph/swap.h"
#include "vector/sumorder.h"


float BoundTolerance = 0.035f;                           // 0x00674374
float ContactTolerance = 0.035f * 0.3f;                    // 0x00674378

// 0x005BD970
bool IsSimilar(const float &a, const float &b)
{
	if (a > 0.0f) {
		if (a * 0.01f < b && b * 0.01f < a)
			return true;
	} else if (a * 0.01f > b && b * 0.01f > a) {
		return true;
	}
	return false;
}


// 0x005BD9D0
void FUN_005bd9d0(const Vector3 &startA, const Vector3 &endA, const Vector3 &directionA, const Vector3 &startB, const Vector3 &endB,
	const Vector3 &directionB, Vector3 &normal, Vector3 &positionA, Vector3 &positionB, float *distance, bool *isHit)
{
	normal.Cross(directionA, directionB);
	float length2 = normal.Length2();
	if (length2 > 1e-12f) {
		Vector3 offset(startA);
		offset.Subtract(startB);
		normal.Scale(1.0f / sqrtf(length2));
		*distance = (offset.x * normal.x + offset.z * normal.z) + offset.y * normal.y;
		if (*distance < 0.0f) {
			*distance = -*distance;
			normal.Negate();
		}
		Vector3 across(normal);
		across.Cross(directionB);
		float d0 = offset.x * across.x + offset.z * across.z + offset.y * across.y;
		Vector3 endOffset(endA);
		endOffset.Subtract(startB);
		float d1 = (endOffset.y * across.y + endOffset.z * across.z) + endOffset.x * across.x;
		if (IsSimilar(d0, d1)) {
			*isHit = false;
			return;
		}
		float difference = d1 - d0;
		if (fabsf(difference) > 1e-12f) {
			positionA.Scale(startA, d1);
			positionA.SubtractScaled(endA, d0);
			positionA.Scale(1.0f / difference);
		} else {
			positionA.Average(startA, endA);
		}
		Vector3 acrossA;
		acrossA.Cross(normal, directionA);
		d0 = -(offset.x * acrossA.x + offset.z * acrossA.z + offset.y * acrossA.y);
		Vector3 endOffsetB;
		endOffsetB.Subtract(endB, startA);
		d1 = (endOffsetB.x * acrossA.x + endOffsetB.z * acrossA.z) + endOffsetB.y * acrossA.y;
		if (IsSimilar(d0, d1)) {
			*isHit = false;
			return;
		}
		difference = d1 - d0;
		if (fabsf(difference) > 1e-12f) {
			positionB.Scale(startB, d1);
			positionB.SubtractScaled(endB, d0);
			positionB.Scale(1.0f / difference);
		} else {
			positionB.Average(startB, endB);
		}
		*isHit = true;
	} else {
		*isHit = false;
	}
}

// How far a point moved, from the matrices of the last frame and of this one. The point is in the world, in this frame.
// 0x005BDD50
void FUN_005bdd50(const Matrix34 &last, const Matrix34 &matrix, const Vector3 &point, Vector3 &moved)
{
	Vector3 local;
	local.Subtract(point, last.d);
	local.Dot3x3Transpose(last);
	Matrix34 difference;
	difference.Subtract(last, matrix);
	Transform3x3InOrder<231, 231, 231>(moved, local, difference);
	moved.Add(difference.d);
}

// 0x005BDE30
void SetBoundTolerance(float tolerance)
{
	BoundTolerance = tolerance;
	ContactTolerance = tolerance * 0.3f;
}

// 0x005BDE50
void BackupAbyPenetration(phSegment &segment, float penetration)
{
	float dist2 = segment.StartPos.Dist2(segment.EndPos);
	if (dist2 > penetration * penetration) {
		segment.StartPos.Subtract(segment.EndPos);
		segment.StartPos.Scale(penetration / sqrtf(dist2) * 1.5f + 1.0f);
		segment.StartPos.Add(segment.EndPos);
	} else {
		segment.StartPos.Scale(2.0f);
		segment.StartPos.Subtract(segment.EndPos);
	}
}

// 0x005BDF30
void MakeBsInside(phEdgeIntersection *intersections, int count)
{
	for (int i = 0; i < count; i++) {
		phEdgeIntersection &intersection = intersections[i];
		intersection.Unknown90_3 = false;
		intersection.NeedsH = false;
		intersection.Unknown90_5 = false;
		intersection.Unknown90_6 = false;
		intersection.Unknown90_7 = false;
		intersection.Unknown91_0 = false;
		intersection.Unknown68 = FLT_MAX;
		intersection.Unknown6C = -1;
		if (intersection.IsInterior) {
			intersection.Unknown90_3 = true;
		} else {
			if (!intersection.IsFront) {
				intersection.IsFront = true;
				Swap(intersection.Vertex1, intersection.Vertex2);
				Swap(intersection.StartPos, intersection.EndPos);
				intersection.Distance = 1.0f - intersection.Distance;
			}
			if (i > 0) {
				phEdgeIntersection &last = intersections[i - 1];
				if (last.Edge == intersection.Edge && last.Vertex2 == intersection.Vertex1) {
					if (1.03f - last.Distance < intersection.Distance) {
						last.Unknown90_7 = true;
						last.Unknown91_0 = true;
						intersection.Unknown90_7 = true;
						intersection.Unknown91_0 = true;
					} else {
						last.Unknown90_5 = true;
						intersection.Unknown90_5 = true;
					}
				}
			}
		}
	}
}

