// File name and known function names from the Midtown Madness 2 linker map.
#include "geometry.h"
#include "mathutil.h"
#include "matrix34.h"
#include "vector2.h"
#include <float.h>
#include "vector/geometry.h"
#include "vector/matrix34.h"
#include "vector/sumorder.h"


// Ritter's bounding sphere: starts with the pair of extreme points that is farthest apart and grows it over the others.
// 0x0060D540
void ComputeBoundSphere(int count, const Vector3 *points, int stride, Vector3 *min, Vector3 *max, Vector3 *center, float *radius)
{
	if (count <= 0) {
		if (min)
			min->Set(0.0f, 0.0f, 0.0f);
		if (max)
			max->Set(0.0f, 0.0f, 0.0f);
		if (center)
			center->Set(0.0f, 0.0f, 0.0f);
		if (radius)
			*radius = 0.0f;
		return;
	}

	Vector3 minX, maxX, minY, maxY, minZ, maxZ;
	maxX.Set(0.0f, 0.0f, 0.0f);
	minX.Set(0.0f, 0.0f, 0.0f);
	maxY.Set(0.0f, 0.0f, 0.0f);
	minY.Set(0.0f, 0.0f, 0.0f);
	maxZ.Set(0.0f, 0.0f, 0.0f);
	minZ.Set(0.0f, 0.0f, 0.0f);
	minX.x = minY.y = minZ.z = 1e8f;
	maxX.x = maxY.y = maxZ.z = -1e8f;

	int i;
	const Vector3 *point = points;
	for (i = 0; i < count; i++) {
		if (point->x < minX.x || (point->x == minX.x && point->y <= minX.y && point->z <= minX.z))
			minX = *point;
		if (point->x > maxX.x || (point->x == maxX.x && point->y >= maxX.y && point->z >= maxX.z))
			maxX = *point;
		if (point->y < minY.y || (point->y == minY.y && point->x <= minY.x && point->z <= minY.z))
			minY = *point;
		if (point->y > maxY.y || (point->y == maxY.y && point->x >= maxY.x && point->z >= maxY.z))
			maxY = *point;
		if (point->z < minZ.z || (point->z == minZ.z && point->x <= minZ.x && point->y <= minZ.y))
			minZ = *point;
		if (point->z > maxZ.z || (point->z == maxZ.z && point->x >= maxZ.x && point->y >= maxZ.y))
			maxZ = *point;
		point = (const Vector3 *)((const char *)point + stride);
	}

	float distX = minX.Dist2(maxX);
	float distY = minY.Dist2(maxY);
	float distZ = minZ.Dist2(maxZ);
	Vector3 middle, d;
	if (distX > distY && distX > distZ) {
		middle = minX;
		middle.Add(maxX);
		middle.Scale(0.5f);
		d.Subtract(middle, maxX);
	} else if (distY > distX && distY > distZ) {
		middle = minY;
		middle.Add(maxY);
		middle.Scale(0.5f);
		d.Subtract(middle, maxY);
	} else {
		middle = minZ;
		middle.Add(maxZ);
		middle.Scale(0.5f);
		d.Subtract(middle, maxZ);
	}
	float r2 = d.Mag2();
	float r = sqrtf(r2);

	point = points;
	for (i = 0; i < count; i++) {
		float dist2 = middle.Dist2(*point);
		if (dist2 > r2) {
			float dist = sqrtf(dist2);
			r = (r + dist) * 0.5f;
			r2 = r * r;
			float scale = r / dist;
			float dx = middle.x - point->x;
			float dy = middle.y - point->y;
			float dz = middle.z - point->z;
			middle.Set(point->x + dx * scale, point->y + dy * scale, point->z + dz * scale);
		}
		point = (const Vector3 *)((const char *)point + stride);
	}

	if (min)
		min->Set(minX.x, minY.y, minZ.z);
	if (max)
		max->Set(maxX.x, maxY.y, maxZ.z);
	if (center)
		center->Set(middle);
	if (radius)
		*radius = r;
}


// 0x0060DB90
int FindImpactPolygonToSphere(const Vector3 &center, float radius, const Vector3 *vertices, int numVertices, const Vector3 &polygonNormal,
	Vector3 &position, Vector3 &polygonPosition, int *index, Vector3 &normal, float *depth)
{
	Vector3 d, next, edge, cross;
	int region[4];
	bool inside = true;
	int i, j;
	const Vector3 *vertex = vertices;

	d.Subtract(center, *vertex);
	float dist = d.Dot(polygonNormal);
	if (fabsf(dist) > radius)
		return 3;

	for (i = 0; i < numVertices; i++, vertex++) {
		j = (i + 1) % numVertices;
		d.Subtract(center, *vertex);
		region[i] = 0;
		edge.Subtract(vertices[j], *vertex);
		cross.Cross(polygonNormal, edge);
		if (cross.Dot(d) >= 0.0f) {
			region[i] = 1;
			continue;
		}
		inside = false;
		if (edge.Dot(d) < 0.0f) {
			region[i] = -1;
			continue;
		}
		next.Subtract(center, vertices[j]);
		if (next.Dot(edge) > 0.0f) {
			region[i] = -2;
			continue;
		}
		if (d.Dot(polygonNormal) <= 0.0f)
			continue;

		float startMag2 = d.Mag2();
		float endMag2 = next.Mag2();
		float edgeMag2 = edge.Mag2();
		float inv = 1.0f / edgeMag2;
		float diff = startMag2 - endMag2;
		float dist2 = ((startMag2 + endMag2) * 2.0f - edgeMag2 - diff * diff * inv) * 0.25f;
		float mag;
		if (dist2 > 0.0f) {
			if (dist2 > radius * radius)
				return 3;
			mag = sqrtf(dist2);
		} else {
			mag = 0.0f;
		}
		*index = i;
		*depth = radius - mag;
		float t2 = (startMag2 - dist2) * inv;
		if (t2 > 0.0f)
			polygonPosition.Scale(edge, sqrtf(t2));
		else
			polygonPosition.Zero();
		polygonPosition.Add(vertices[i]);
		normal.Subtract(center, polygonPosition);
		float mag2 = normal.Length2();
		if (mag2 > 1e-6f)
			normal.Scale(1.0f / sqrtf(mag2));
		else
			normal = polygonNormal;
		position.SubtractScaled(polygonPosition, normal, *depth);
		return 1;
	}

	if (inside) {
		*index = 0;
		*depth = radius - dist;
		polygonPosition.SubtractScaled(center, polygonNormal, dist);
		position.SubtractScaled(center, polygonNormal, radius);
		normal = polygonNormal;
		return 2;
	}

	for (i = 0; i < numVertices; i++) {
		if (region[i] == -2) {
			j = (i + 1) % numVertices;
			if (region[j] == -1)
				break;
		}
	}
	polygonPosition = vertices[j];
	normal.Subtract(center, polygonPosition);
	float mag2 = normal.Length2();
	if (radius * radius < mag2)
		return 3;
	*index = j;
	float mag;
	if (mag2 > 1e-6f) {
		mag = sqrtf(mag2);
		normal.Scale(1.0f / mag);
	} else {
		mag = 0.0f;
		normal = polygonNormal;
	}
	mag = radius - mag;
	*depth = mag;
	position.SubtractScaled(polygonPosition, normal, mag);
	return 0;
}

// 0x0060E110
bool IsPointBehindPlane(const Vector3 &point, const Vector3 &planePoint, const Vector3 &normal, float tolerance)
{
	Vector3 d;
	d.Set(point);
	d.Subtract(planePoint);
	if (d.Dot(normal) > -tolerance)
		return true;
	return false;
}

// Returns 1 if the closest point is the start, 2 if it is the end, 0 if it is in between.
// 0x0060E170
int FindClosestPointSegToOrigin(const Vector3 &start, const Vector3 &dir, Vector3 *closest, float *t)
{
	float num = -start.Dot(dir);
	*t = num;
	if (num <= 0.0f) {
		closest->Set(start);
		return 1;
	}

	float rest = dir.Length2() - num;
	if (rest <= 0.0f) {
		closest->Add(start, dir);
		return 2;
	}

	closest->Scale(dir, num / (rest + num));
	closest->Add(start);
	return 0;
}

// 0x0060E250
float DistanceParallelLineToLine(const Vector3 &a, const Vector3 &b, const Vector3 &dir, Vector3 *normal)
{
	Vector3 d;
	d.Subtract(b, a);
	normal->Cross(d, dir);
	normal->Cross(dir);
	normal->Normalize();
	return -d.Dot(*normal);
}

// 0x0060E320
float DistanceLineToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point)
{
	Vector3 d;
	d.Subtract(start, point);
	Vector3 normal;
	normal.Cross(d, dir);
	normal.Cross(dir);
	normal.Normalize();
	return -Dot132(normal, d);
}

// 0x0060E3F0
float FindTValueSegToOrigin(const Vector3 &start, const Vector3 &dir)
{
	float num = -start.Dot(dir);
	if (num <= 0.0f)
		return 0.0f;

	float mag2 = dir.Length2();
	if (mag2 <= num)
		return 1.0f;
	return num / mag2;
}

// FindTValueSegToOrigin for an endless line.
// 0x0060E460
float FindTValueLineToOrigin(const Vector3 &start, const Vector3 &dir)
{
	float mag2 = dir.Length2();
	if (mag2 == 0.0f)
		return 0.0f;
	return start.Dot(dir) * (-1.0f / mag2);
}

// Segment to triangle. Returns 0 if they meet.
// 0x0060E4C0
int SegmentToTriangleIntersection(const Vector3 &start, const Vector3 &dir, const Vector3 &end, const Vector3 &normal,
	const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, float *startDist, float *endDist, float *t)
{
	Vector3 d, e, e1, e2, p;
	d.Subtract(start, v0);
	*startDist = (d.z * normal.z + d.y * normal.y + d.x * normal.x);
	if (*startDist < 0.0f)
		return 2;

	e.Subtract(end, v0);
	*endDist = e.Dot(normal);
	if (*endDist >= 0.0f)
		return 2;

	*t = *startDist / (*startDist - *endDist);
	if (*t < 0.0f || *t > 1.0f)
		return 3;

	e1.Subtract(v1, v0);
	e2.Subtract(v2, v0);

	p.Cross(dir, e2);
	float det = (e1.z * p.z + e1.y * p.y + e1.x * p.x);
	if (det < 7.62939453125e-06f)
		return 1;

	float u = d.Dot(p);
	if (u < 0.0f || u > det)
		return 4;

	e.Cross(d, e1);
	float v = dir.Dot(e);
	if (v < 0.0f || u + v > det)
		return 5;
	return 0;
}

// SegmentToTriangleIntersection for both sides of a triangle, or of a quad if v3 is given.
// 0x0060E6E0
int SegmentToPolygonIntersection(const Vector3 &start, const Vector3 &dir, const Vector3 &end, const Vector3 &normal,
	const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, const Vector3 *v3, float *startDist, float *endDist, float *t)
{
	Vector3 d, e1, e2;
	Vector3 e, p;
	d.Subtract(start, v0);
	*startDist = d.Dot(normal);
	e.Subtract(end, v0);
	*endDist = e.Dot(normal);
	if (SameSign(*endDist, *startDist))
		return 3;

	*t = *startDist / (*startDist - *endDist);
	if (*t < 0.0f || *t > 1.0f)
		return 4;

	e1.Subtract(v1, v0);
	e2.Subtract(v2, v0);

	int result;
	float sign, u, v;
	p.Cross(dir, e2);
	float det = e1.Dot(p);
	if (det > 0.0f) {
		sign = 1.0f;
	} else {
		sign = -1.0f;
		det = -det;
	}
	if (det < 7.62939453125e-06f)
		return 1;

	u = d.Dot(p) * sign;
	if (u < 0.0f || u > det) {
		result = 5;
	} else {
		Vector3 q;
		q.Cross(d, e1);
		v = q.DotProduct(dir) * sign;
		if (v < 0.0f || u + v > det)
			result = 6;
		else
			return 0;
	}

	if (v3) {
		Vector3 q, n;
		q.Subtract(*v3, v0);
		n.Cross(dir, q);
		det = n.Dot(e2);
		if (det > 0.0f) {
			sign = 1.0f;
		} else {
			sign = -1.0f;
			det = -det;
		}
		if (det < 7.62939453125e-06f)
			return 2;

		u = n.Dot(d) * sign;
		if (u < 0.0f || u > det)
			return 7;
		q.Cross(d, e2);
		v = q.DotProduct(dir) * sign;
		if (v < 0.0f || u + v > det)
			return 8;
		return 0;
	}
	return result;
}

// 0x0060EA70
int SegmentToSphereIntersections(const Vector3 &start, const Vector3 &dir, float radius2, float *t1, float *t2)
{
	float dot = start.DotProduct(dir);
	float startMag2 = start.Length2();
	float inv = 1.0f / dir.Length2();
	float mid = dot * inv;
	float disc = (dot * mid - (startMag2 - radius2)) * inv;
	if (disc < 0.0f)
		return 0;

	Vector3 end;
	end.Add(start, dir);
	bool startInside = startMag2 <= radius2;
	bool endInside = (end.y * end.y + end.z * end.z + end.x * end.x) <= radius2;
	if (startInside) {
		if (!endInside) {
			*t1 = sqrtf(disc) - mid;
			return 1;
		}
	} else {
		float root = sqrtf(disc);
		*t1 = -mid - root;
		if (*t1 < 0.0f || *t1 > 1.0f)
			return 0;
		*t2 = root - mid;
		if (*t2 <= 1.0f)
			return 2;
		return 1;
	}
	return 0;
}

// The normals of the faces of a box, in pairs. 0x00679730. The name is ours.
static const Vector3 BoxNormals[6] = {
	Vector3(1.0f, 0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f),
	Vector3(0.0f, -1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f)
};

// Segment to box around the origin. Returns how many faces it goes through. Side 0 is +x, 1 is -x, 2 is +y and so on.
// 0x0060EBE0
int SegmentToBoxIntersections(const Vector3 &start, const Vector3 &dir, const Vector3 &halfSize,
	float *t1, float *t2, Vector3 *normal1, Vector3 *normal2, int *side1, int *side2)
{
	int sideOut = -1;
	int sideIn = -1;
	float tMin = -1.0f;
	float tMax = 2.0f;
	float inv, t;

	if (dir.x == 0.0f) {
		if (fabsf(start.x) > halfSize.x)
			return 0;
	} else {
		inv = 1.0f / dir.x;
		if (dir.x > 0.0f) {
			t = (halfSize.x - start.x) * inv;
			if (t < 0.0f)
				return 0;
			if (t <= 1.0f) {
				sideOut = 0;
				tMax = t;
			}
			t = (-halfSize.x - start.x) * inv;
			if (t > 1.0f)
				return 0;
			if (t >= 0.0f) {
				sideIn = 1;
				tMin = t;
			}
		} else {
			t = (halfSize.x - start.x) * inv;
			if (t > 1.0f)
				return 0;
			if (t >= 0.0f) {
				sideIn = 0;
				tMin = t;
			}
			t = (-halfSize.x - start.x) * inv;
			if (t < 0.0f)
				return 0;
			if (t <= 1.0f) {
				sideOut = 1;
				tMax = t;
			}
		}
		if (tMin > tMax)
			return 0;
	}

	if (dir.y == 0.0f) {
		if (fabsf(start.y) > halfSize.y)
			return 0;
	} else {
		inv = 1.0f / dir.y;
		if (dir.y > 0.0f) {
			t = (halfSize.y - start.y) * inv;
			if (t < 0.0f)
				return 0;
			if (t <= 1.0f && t < tMax) {
				sideOut = 2;
				tMax = t;
			}
			t = (-halfSize.y - start.y) * inv;
			if (t > 1.0f)
				return 0;
			if (t >= 0.0f && t > tMin) {
				sideIn = 3;
				tMin = t;
			}
		} else {
			t = (halfSize.y - start.y) * inv;
			if (t > 1.0f)
				return 0;
			if (t >= 0.0f && t > tMin) {
				sideIn = 2;
				tMin = t;
			}
			t = (-halfSize.y - start.y) * inv;
			if (t < 0.0f)
				return 0;
			if (t <= 1.0f && t < tMax) {
				sideOut = 3;
				tMax = t;
			}
		}
	}
	if (tMin > tMax)
		return 0;

	if (dir.z == 0.0f) {
		if (fabsf(start.z) > halfSize.z)
			return 0;
	} else {
		inv = 1.0f / dir.z;
		if (dir.z > 0.0f) {
			t = (halfSize.z - start.z) * inv;
			if (t < 0.0f)
				return 0;
			if (t <= 1.0f && t < tMax) {
				sideOut = 4;
				tMax = t;
			}
			t = (-halfSize.z - start.z) * inv;
			if (t > 1.0f)
				return 0;
			if (t >= 0.0f && t > tMin) {
				sideIn = 5;
				tMin = t;
			}
		} else {
			t = (halfSize.z - start.z) * inv;
			if (t > 1.0f)
				return 0;
			if (t >= 0.0f && t > tMin) {
				sideIn = 4;
				tMin = t;
			}
			t = (-halfSize.z - start.z) * inv;
			if (t < 0.0f)
				return 0;
			if (t <= 1.0f && t < tMax) {
				sideOut = 5;
				tMax = t;
			}
		}
	}
	if (tMin > tMax)
		return 0;

	int count = 0;
	if (sideIn < 0) {
		if (sideOut >= 0) {
			*t1 = tMax;
			*normal1 = BoxNormals[sideOut];
			*side1 = sideOut;
			count = 1;
		}
	} else {
		*t1 = tMin;
		*normal1 = BoxNormals[sideIn];
		*side1 = sideIn;
		count = 1;
		if (sideOut >= 0) {
			*t2 = tMax;
			*normal2 = BoxNormals[sideOut];
			*side2 = sideOut;
			count = 2;
		}
	}
	return count;
}

// Sphere to oriented box.
// 0x0060F100
bool TestSphereToBox(const Vector3 &center, float radius, const Vector3 &boxMin, const Vector3 &boxMax,
	const Matrix34 &box, float *dist2)
{
	Vector3 p;
	p.DotTranspose(center, box);

	float radius2 = radius * radius;
	float sum = 0.0f;
	float d;
	if (p.x < boxMin.x) {
		d = p.x - boxMin.x;
		sum += d * d;
	} else if (p.x > boxMax.x) {
		d = p.x - boxMax.x;
		sum += d * d;
	}
	if (p.y < boxMin.y) {
		d = p.y - boxMin.y;
		sum += d * d;
	} else if (p.y > boxMax.y) {
		d = p.y - boxMax.y;
		sum += d * d;
	}
	if (p.z < boxMin.z) {
		d = p.z - boxMin.z;
		sum += d * d;
	} else if (p.z > boxMax.z) {
		d = p.z - boxMax.z;
		sum += d * d;
	}

	if (dist2)
		*dist2 = sum;
	return sum <= radius2;
}

// Keeps the smallest and the largest t. Returns the new count.
// 0x0060F230
int AddIntersection(float t, float *t1, float *t2, int side, int *side1, int *side2, int count)
{
	if (count == 0) {
		*t1 = t;
		*side1 = side;
		*t2 = t;
		*side2 = side;
		return 1;
	}
	if (t < *t1) {
		*t1 = t;
		*side1 = side;
	} else if (t > *t2) {
		*t2 = t;
		*side2 = side;
	}
	return 2;
}

// 0x0060F2B0
void ComputeRelativeMovement(const Matrix34 &m, const Matrix34 &from, const Matrix34 &to, const Vector3 &offset, Vector3 &out)
{
	out.Subtract(from.d, to.d);
	Vector3 local;
	local.Dot3x3Transpose(out, from);
	Transform3x3InOrder<231, 132, 132>(out, local, m);
	out.Add(offset);
}

// Triangle, or quad if v3 is given, to oriented box: false if a face of either separates them.
// 0x0060F380
bool TestPolygonToBox(const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, const Vector3 *v3, const Vector3 &normal,
	const Vector3 &center, const Matrix34 &box, const Vector3 &halfSize)
{
	Vector3 d, e1, e2, e3;
	float t3 = 0.0f;
	e3.Zero();
	d.Subtract(v0, center);
	e1.Subtract(v1, v0);
	e2.Subtract(v2, v0);
	if (v3)
		e3.Subtract(*v3, v0);

	float dist = Dot132(d, normal);
	float radius = fabsf(normal.Dot(box.a)) * halfSize.x
		+ fabsf(normal.Dot(box.c)) * halfSize.z + fabsf(normal.Dot(box.b)) * halfSize.y;
	if (dist > radius || dist < -radius)
		return false;

	const Vector3 *axis = &box.a;
	const float *half = &halfSize.x;
	for (int i = 0; i < 3; i++) {
		float t0 = axis[i].z * d.z + axis[i].y * d.y + axis[i].x * d.x;
		float low, high;
		low = high = t0;
		float t1 = axis[i].z * e1.z + axis[i].y * e1.y + axis[i].x * e1.x + t0;
		float t2 = axis[i].z * e2.z + axis[i].y * e2.y + axis[i].x * e2.x + t0;
		low = Min(low, t1);
		high = Max(high, t1);
		if (v3)
			t3 = axis[i].z * e3.z + axis[i].y * e3.y + axis[i].x * e3.x + t0;
		low = Min(low, t2);
		high = Max(high, t2);
		float h = half[i];
		float negH = -h;
		if (v3) {
			low = Min(low, t3);
			high = Max(high, t3);
		}
		if (low > h || high < negH)
			return false;
	}
	return true;
}


// 0x0060F620
bool TestSegmentToBox(const Vector3 &start, const Vector3 &end, const Vector3 &halfSize)
{
	Vector3 mid;
	mid.Average(start, end);
	Vector3 negStart;
	negStart.Negate(start);
	Vector3 dir;
	dir.Average(negStart, end);
	Vector3 cross;
	cross.Cross(dir, mid);

	Vector3 absMid, absDir, absCross;
	absMid.Abs(mid);
	absDir.Abs(dir);
	absCross.Abs(cross);

	Vector3 half;
	half.Set(halfSize);
	half.x += 1e-6f;
	half.y += 1e-6f;
	half.z += 1e-6f;

	if (absMid.x > absDir.x + half.x
		|| absMid.y > absDir.y + half.y
		|| absMid.z > absDir.z + half.z
		|| absCross.x > half.y * absDir.z + half.z * absDir.y
		|| absCross.y > half.x * absDir.z + half.z * absDir.x
		|| absCross.z > half.x * absDir.y + half.y * absDir.x)
		return false;
	return true;
}


// 0x0060F800
bool FindTValuesSegToBox(const Vector3 &start, const Vector3 &dir, const Vector3 &halfSize, float *t1, float *t2)
{
	int side = -1;
	float tMin = -1.0f;
	float tMax = 2.0f;
	bool hasMin = false;
	bool hasMax = false;
	float inv, t;

	if (dir.x == 0.0f) {
		if (fabsf(start.x) > halfSize.x)
			return false;
	} else {
		hasMin = true;
		hasMax = true;
		inv = 1.0f / dir.x;
		if (dir.x > 0.0f) {
			tMax = (halfSize.x - start.x) * inv;
			side = 1;
			tMin = (-halfSize.x - start.x) * inv;
		} else {
			tMin = (halfSize.x - start.x) * inv;
			side = 2;
			tMax = (-halfSize.x - start.x) * inv;
		}
		if (tMin > tMax)
			return false;
	}

	if (dir.y == 0.0f) {
		if (fabsf(start.y) > halfSize.y)
			return false;
	} else {
		inv = 1.0f / dir.y;
		if (dir.y > 0.0f) {
			t = (halfSize.y - start.y) * inv;
			if (!hasMax || t < tMax) {
				tMax = t;
				hasMax = true;
			}
			t = (-halfSize.y - start.y) * inv;
			if (!hasMin || t > tMin) {
				tMin = t;
				side = 3;
				hasMin = true;
			}
		} else {
			t = (halfSize.y - start.y) * inv;
			if (!hasMin || t > tMin) {
				tMin = t;
				side = 4;
				hasMin = true;
			}
			t = (-halfSize.y - start.y) * inv;
			if (!hasMax || t < tMax) {
				tMax = t;
				hasMax = true;
			}
		}
	}
	if (tMin > tMax)
		return false;

	if (dir.z == 0.0f) {
		if (fabsf(start.z) > halfSize.z)
			return false;
	} else {
		inv = 1.0f / dir.z;
		if (dir.z > 0.0f) {
			t = (halfSize.z - start.z) * inv;
			if (!hasMax || t < tMax)
				tMax = t;
			t = (-halfSize.z - start.z) * inv;
			if (!hasMin || t > tMin) {
				tMin = t;
				side = 5;
			}
		} else {
			t = (halfSize.z - start.z) * inv;
			if (!hasMin || t > tMin) {
				tMin = t;
				side = 6;
			}
			t = (-halfSize.z - start.z) * inv;
			if (!hasMax || t < tMax)
				tMax = t;
		}
	}
	if (tMin > tMax || side < 0)
		return false;

	if (t1)
		*t1 = tMin;
	if (t2)
		*t2 = tMax;
	return true;
}

// The index of the largest value.
// 0x0060FAB0
int MaxIndex(float a, float b)
{
	return a >= b ? 0 : 1;
}

// 0x0060FAD0
int MaxIndex(float a, float b, float c)
{
	if (MaxIndex(a, b) == 0)
		return MaxIndex(a, c) == 0 ? 0 : 2;
	else
		return MaxIndex(b, c) == 0 ? 1 : 2;
}

// 0x0060FB20
int MaxIndex(float a, float b, float c, float d)
{
	int i = MaxIndex(a, b, c);
	if (i == 0)
		return MaxIndex(a, d) == 0 ? 0 : 3;
	else if (i == 1)
		return MaxIndex(b, d) == 0 ? 1 : 3;
	else
		return MaxIndex(c, d) == 0 ? 2 : 3;
}

// The index of the smallest value.
// 0x0060FBA0
int MinIndex(float a, float b)
{
	return a <= b ? 0 : 1;
}

// 0x0060FBC0
int MinIndex(float a, float b, float c)
{
	if (MinIndex(a, b) == 0)
		return MinIndex(a, c) == 0 ? 0 : 2;
	else
		return MinIndex(b, c) == 0 ? 1 : 2;
}

// 0x0060FC10
int MinIndex(float a, float b, float c, float d)
{
	int i = MinIndex(a, b, c);
	if (i == 0)
		return MinIndex(a, d) == 0 ? 0 : 3;
	else if (i == 1)
		return MinIndex(b, d) == 0 ? 1 : 3;
	else
		return MinIndex(c, d) == 0 ? 2 : 3;
}

// Is a point, relative to a, in the triangle a, b, c? Ignores y.
// 0x0060FC90
bool IsPointInTriangleXZ(const Vector3 &point, const Vector3 &a, const Vector3 &b, const Vector3 &c)
{
	float bx = b.x - a.x;
	float bz = b.z - a.z;
	Vector3 ac;
	ac.x = c.x - a.x;
	ac.z = c.z - a.z;
	float det = ac.x * bz - ac.z * bx;
	if (det == 0.0f)
		return false;

	float inv = 1.0f / det;
	float u = (ac.x * point.z - ac.z * point.x) * inv;
	float v = (point.x * bz - point.z * bx) * inv;
	if (u >= 0.0f && v >= 0.0f && u + v <= 1.0f)
		return true;
	return false;
}

// Segment to box around the origin. Ignores y.
// 0x0060FD60
bool TestSegmentToBoxXZ(const Vector3 &start, const Vector3 &end, const Vector3 &halfSize)
{
	int side = -1;
	float tMin = -1.0f;
	float tMax = 2.0f;
	Vector3 dir;
	dir.x = end.x - start.x;
	dir.z = end.z - start.z;
	float inv, t;

	if (dir.x == 0.0f) {
		if (fabsf(start.x) > halfSize.x)
			return false;
	} else {
		inv = 1.0f / dir.x;
		if (start.x < end.x) {
			t = (halfSize.x - start.x) * inv;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f)
				tMax = t;
			t = (-halfSize.x - start.x) * inv;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f) {
				tMin = t;
				side = 1;
			}
		} else {
			t = (halfSize.x - start.x) * inv;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f) {
				tMin = t;
				side = 2;
			}
			t = (-halfSize.x - start.x) * inv;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f)
				tMax = t;
		}
		if (tMin > tMax)
			return false;
	}

	if (dir.z == 0.0f) {
		if (fabsf(start.z) > halfSize.z)
			return false;
	} else {
		inv = 1.0f / dir.z;
		if (start.z < end.z) {
			t = (halfSize.z - start.z) * inv;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f && t < tMax)
				tMax = t;
			t = (-halfSize.z - start.z) * inv;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f && t > tMin) {
				side = 5;
				tMin = t;
			}
		} else {
			t = (halfSize.z - start.z) * inv;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f && t > tMin) {
				side = 6;
				tMin = t;
			}
			t = (-halfSize.z - start.z) * inv;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f && t < tMax)
				tMax = t;
		}
	}
	if (tMin > tMax)
		return false;
	if (side >= 0)
		return true;
	return false;
}

// Segment a, b to segment c, d in 2D.
// 0x00610040
bool SegmentToSegment2D(float ax, float ay, float bx, float by, float *t,
	float cx, float cy, float dx, float dy, float *s, bool oneSided)
{
	float abx = bx - ax;
	float aby = by - ay;
	float cdx = dx - cx;
	float cdy = dy - cy;
	float det = cdy * abx - cdx * aby;
	if ((oneSided && det < 1e-5f) || fabs(det) < 1e-5f) {
		*t = FLT_MAX;
		*s = FLT_MAX;
		return false;
	}

	if (fabs(cdx) < 1e-5f) {
		*t = (cx - ax) / abx;
		if (*t >= 0.0f && *t <= 1.0f) {
			*s = (*t * aby + ay - cy) / cdy;
			if (*s >= 0.0f && *s <= 1.0f)
				return true;
		}
	} else if (fabs(cdy) < 1e-5f) {
		*t = (cy - ay) / aby;
		if (*t >= 0.0f && *t <= 1.0f) {
			*s = (*t * abx + ax - cx) / cdx;
			if (*s >= 0.0f && *s <= 1.0f)
				return true;
		}
	} else {
		*t = ((cx - ax) * cdy + (ay - cy) * cdx) / det;
		if (*t >= 0.0f && *t <= 1.0f) {
			*s = (*t * abx + ax - cx) / cdx;
			if (*s >= 0.0f && *s <= 1.0f)
				return true;
		}
	}
	return false;
}

// The name is ours. The order of the sum is the one that matches.
inline float Dist2(const Vector3 &a, const Vector3 &b)
{
	Vector3 d;
	d.Subtract(a, b);
	return d.z * d.z + d.y * d.y + d.x * d.x;
}


// 0x00610240
bool TestBoxToBoxXZ(const Vector3 &pos1, const Vector3 &dir1, float width1, float length1,
	const Vector3 &pos2, const Vector3 &dir2, float width2, float length2)
{
	Vector3 d, half1, half2;
	Vector3 corners[4];
	float xc, zc, xs, zs;
	int i;

	d.Set(pos2);
	d.Subtract(pos1);
	float x = d.x * dir1.x + d.z * dir1.z;
	float z = d.z * dir1.x - d.x * dir1.z;
	float c = dir1.x * dir2.x + dir1.z * dir2.z;
	float s1 = dir1.x * dir2.z;
	float s2 = dir2.x * dir1.z;
	float s = s1 - s2;
	half1.Set(width1 * 0.5f, 0.0f, length1 * 0.5f);
	half2.Set(width2 * 0.5f, 0.0f, length2 * 0.5f);
	xc = half2.x * c;
	zc = half2.z * c;
	xs = half2.x * s;
	zs = half2.z * s;
	corners[0].Set((x + xc) - zs, 0.0f, (z + xs) + zc);
	corners[1].Set((x + zs) + xc, 0.0f, z + xs - zc);
	corners[2].Set(x - xc + zs, 0.0f, z - xs - zc);
	corners[3].Set((x - zs) - xc, 0.0f, z - xs + zc);
	for (i = 0; i < 4; i++) {
		if (corners[i].x > half1.x || corners[i].x < -half1.x || corners[i].z > half1.z || corners[i].z < -half1.z)
			continue;
		return true;
	}

	d.Negate();
	x = d.x * dir2.x + d.z * dir2.z;
	z = d.z * dir2.x - d.x * dir2.z;
	s = s2 - s1;
	xc = half1.x * c;
	zc = half1.z * c;
	xs = half1.x * s;
	zs = half1.z * s;
	corners[0].Set(x + xc - zs, 0.0f, (z + xs) + zc);
	corners[1].Set((x + zs) + xc, 0.0f, z + xs - zc);
	corners[2].Set(x - xc + zs, 0.0f, z - xs - zc);
	corners[3].Set(x - xc - zs, 0.0f, z - xs + zc);
	for (i = 0; i < 4; i++) {
		if (corners[i].x > half2.x || corners[i].x < -half2.x || corners[i].z > half2.z || corners[i].z < -half2.z)
			continue;
		return true;
	}

	int j = 3;
	for (i = 0; i < 4; i++) {
		if (TestSegmentToBoxXZ(corners[j], corners[i], half1))
			return true;
		j = i;
	}
	return false;
}

// Returns what FindClosestPointSegToOrigin returns.
// 0x00610570
int FindClosestPointSegToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point, Vector3 *closest, float *t)
{
	Vector3 d;
	d.Subtract(start, point);
	int result = FindClosestPointSegToOrigin(d, dir, closest, t);
	closest->Add(point);
	*t = *t - dir.Dot(point);
	return result;
}

// normal gets the direction between the lines. The lines count as parallel if the squared sine of their angle is below tolerance.
// 0x00610600
float DistanceLineToLine(const Vector3 &a, const Vector3 &aDir, const Vector3 &b, const Vector3 &bDir, Vector3 *normal, float tolerance)
{
	normal->Cross(bDir, aDir);
	float mag2 = normal->Length2();
	float aMag2 = aDir.Length2();
	if (mag2 < aMag2 * Dot132(bDir, bDir) * tolerance)
		return DistanceParallelLineToLine(a, b, bDir, normal);
	if (mag2 > 0.0f) {
		normal->Scale(1.0f / sqrtf(mag2));
		Vector3 d;
		d.Subtract(a, b);
		float dist = d.Dot(*normal);
		if (dist < 0.0f) {
			dist = -dist;
			normal->Negate();
		}
		return dist;
	}
	if (aMag2 <= 0.0f)
		return DistanceLineToPoint(b, bDir, a);
	return DistanceLineToPoint(a, aDir, b);
}

// The squared distance of a segment to a point.
// 0x00610790
float Distance2SegToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point)
{
	Vector3 closest;
	float t;
	FindClosestPointSegToPoint(start, dir, point, &closest, &t);
	return Dist2(closest, point);
}

// 0x006107F0
float FindTValueSegToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point)
{
	Vector3 d;
	d.Subtract(start, point);
	return FindTValueSegToOrigin(d, dir);
}

// FindTValueLineToOrigin for a point.
// 0x00610830
float FindTValueLineToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point)
{
	Vector3 d;
	d.Subtract(start, point);
	return FindTValueLineToOrigin(d, dir);
}


// 0x00610870
bool FindTValuesLineToLine(const Vector3 &a, const Vector3 &aDir, const Vector3 &b, const Vector3 &bDir, float *t1, float *t2)
{
	float mag2 = (bDir.y * bDir.y + bDir.x * bDir.x) + bDir.z * bDir.z;
	if (mag2 > 1e-6f) {
		float inv = 1.0f / mag2;
		Vector3 d, e;
		d.Set(a);
		d.Subtract(b);
		d.SubtractScaled(bDir, Dot123(d, bDir) * inv);
		e.Set(aDir);
		e.SubtractScaled(bDir, Dot123(aDir, bDir) * inv);
		float eMag2 = (e.x * e.x + e.z * e.z) + e.y * e.y;
		if (eMag2 > 1e-6f)
			*t1 = -(((d.x * e.x + d.z * e.z) + d.y * e.y) / eMag2);
		else
			*t1 = 0.5f;

		d.AddScaled(a, aDir, *t1);
		float t = FindTValueSegToPoint(b, bDir, d);
		*t2 = t;
		return *t1 > 0.0f && *t1 < 1.0f && t > 0.0f && t < 1.0f;
	}
	*t2 = 0.5f;
	float t = FindTValueSegToPoint(a, aDir, b);
	*t1 = t;
	return t > 0.0f && t < 1.0f;
}


// 0x00610AA0
bool FindImpactMovingEdgeToEdge(const Vector3 &a, const Vector3 &aMoved, const Vector3 &aDir, const Vector3 &b, const Vector3 &bEnd,
	const Vector3 &bDir, const Vector3 &move, Vector3 *aPoint, Vector3 *bPoint, float *dist)
{
	Vector3 normal, d, p, e, side;
	normal.Set(aDir);
	normal.Cross(move);
	float mag2 = normal.Mag2();
	if (mag2 > 1e-6f) {
		d.Set(bEnd);
		d.Subtract(a);
		float d1 = d.Dot(normal);
		d.Subtract(b, a);
		float d0 = d.Dot(normal);
		if (SameSign(d1, d0))
			return false;

		float inv = 1.0f / sqrtf(mag2);
		d0 *= inv;
		float t = d0 / (d0 - d1 * inv);

		p.Set(b);
		p.AddScaled(bDir, t);
		normal.Scale(inv);
		e.Subtract(p, a);
		side.Set(aDir);
		side.Cross(normal);
		if (side.Dot(e) > 0.0f)
			return false;
		side.Negate();
		e.Subtract(move);
		e.Subtract(aDir);
		if (side.Dot(e) > 0.0f)
			return false;
		side.Cross(move, normal);
		e.Add(move);
		if (side.Dot(e) > 0.0f)
			return false;
		side.Negate();
		e.Subtract(move);
		e.Add(aDir);
		if (side.Dot(e) > 0.0f)
			return false;

		bPoint->AddScaled(b, bDir, t);
		normal.Cross(move, bDir);
		d.Subtract(aMoved, b);
		d1 = d.Dot(normal);
		d.Subtract(a, b);
		inv = 1.0f / sqrtf(normal.Length2());
		d0 = d.Dot(normal) * inv;
		float den = d0 - d1 * inv;
		if (fabsf(den) > 1e-6f) {
			float u = d0 / den;
			if (u >= 0.0f && u <= 1.0f) {
				aPoint->AddScaled(a, aDir, u);
				*dist = DistanceLineToLine(a, aDir, b, bDir, &d, 1e-6f);
				return true;
			}
		}
	}
	return false;
}

// Segment to one face of a box around the origin, seen along normal. Returns whether part of the segment is over it.
// 0x00610F40
bool FindTValuesLineToBoxFace(const Vector3 &start, const Vector3 &dir, const Vector3 &normal, const Vector3 &halfSize,
	float *t1, float *t2, int *side1, int *side2)
{
	int count = 0;
	Vector2 start2, dir2, half2;
	if (normal.x > 0.0f) {
		start2.Set(start.y, start.z);
		dir2.Set(dir.y, dir.z);
		half2.Set(halfSize.y, halfSize.z);
	} else if (normal.x < 0.0f) {
		start2.Set(start.z, start.y);
		dir2.Set(dir.z, dir.y);
		half2.Set(halfSize.z, halfSize.y);
	} else if (normal.y > 0.0f) {
		start2.Set(start.z, start.x);
		dir2.Set(dir.z, dir.x);
		half2.Set(halfSize.z, halfSize.x);
	} else if (normal.y < 0.0f) {
		start2.Set(start.x, start.z);
		dir2.Set(dir.x, dir.z);
		half2.Set(halfSize.x, halfSize.z);
	} else if (normal.z > 0.0f) {
		start2.Set(start.x, start.y);
		dir2.Set(dir.x, dir.y);
		half2.Set(halfSize.x, halfSize.y);
	} else if (normal.z < 0.0f) {
		start2.Set(start.y, start.x);
		dir2.Set(dir.y, dir.x);
		half2.Set(halfSize.y, halfSize.x);
	} else {
		dir2.Set(0.0f, 0.0f);
	}

	float inv, t;
	if (dir2.x != 0.0f) {
		inv = 1.0f / dir2.x;
		t = (half2.x - start2.x) * inv;
		if (fabsf(t * dir2.y + start2.y) <= half2.y)
			count = AddIntersection(t, t1, t2, 0, side1, side2, count);
		t = (-half2.x - start2.x) * inv;
		if (fabsf(t * dir2.y + start2.y) <= half2.y)
			count = AddIntersection(t, t1, t2, 2, side1, side2, count);
	}
	if (dir2.y != 0.0f && count < 2) {
		inv = 1.0f / dir2.y;
		t = (half2.y - start2.y) * inv;
		if (fabsf(t * dir2.x + start2.x) <= half2.x)
			count = AddIntersection(t, t1, t2, 1, side1, side2, count);
		if (count < 2) {
			t = (-half2.y - start2.y) * inv;
			if (fabsf(t * dir2.x + start2.x) <= half2.x)
				count = AddIntersection(t, t1, t2, 3, side1, side2, count);
		}
	}
	if (count == 0) {
		*t1 = 0.5f;
		*t2 = 0.5f;
		return false;
	}
	if (*t1 <= 0.0f && *t2 <= 0.0f)
		return false;
	if (*t1 >= 1.0f && *t2 >= 1.0f)
		return false;
	return true;
}

// Segment to an axis-aligned box.
// 0x006112B0
int SegmentToAlignedBoxIntersections(const Vector3 &start, const Vector3 &dir, const Vector3 &boxMin, const Vector3 &boxMax,
	float *t1, float *t2, Vector3 *normal1, Vector3 *normal2, int *side1, int *side2)
{
	Vector3 center, halfSize;
	center.Average(boxMin, boxMax);
	halfSize.Subtract(boxMax, center);
	return SegmentToBoxIntersections(start - center, dir, halfSize, t1, t2, normal1, normal2, side1, side2);
}

// Segment to box, with the box grown by radius.
// 0x00611360
bool TestThickSegmentToBox(const Vector3 &start, const Vector3 &end, float radius, const Vector3 &boxMin, const Vector3 &boxMax)
{
	Vector3 center, negMin, halfSize, e, s;
	center.Average(boxMin, boxMax);
	negMin.Negate(boxMin);
	halfSize.Average(negMin, boxMax);
	halfSize.x += radius;
	halfSize.y += radius;
	halfSize.z += radius;
	e.Subtract(end, center);
	s.Subtract(start, center);
	return TestSegmentToBox(s, e, halfSize);
}

// The squared distance of a line to a point.
// 0x00611450
float Distance2LineToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point)
{
	float t = FindTValueLineToPoint(start, dir, point);
	Vector3 closest;
	closest.AddScaled(start, dir, t);
	return Dist2(closest, point);
}

// The t values where two segments are closest. Returns false if one of them is at an end.
// 0x006114C0
bool FindTValuesSegToSeg(const Vector3 &a, const Vector3 &aDir, const Vector3 &b, const Vector3 &bDir, float *t1, float *t2)
{
	if (FindTValuesLineToLine(a, aDir, b, bDir, t1, t2))
		return true;

	Vector3 aEnd, bEnd;
	aEnd.Add(a, aDir);
	bEnd.Add(b, bDir);
	float s0 = FindTValueSegToPoint(b, bDir, a);
	float s1 = FindTValueSegToPoint(b, bDir, aEnd);
	if (s0 == 0.0f) {
		if (s1 == 0.0f) {
			*t1 = FindTValueSegToPoint(a, aDir, b);
			*t2 = 0.0f;
		} else if (s1 == 1.0f) {
			if (DistanceLineToPoint(a, aDir, b) < DistanceLineToPoint(a, aDir, bEnd)) {
				*t1 = FindTValueSegToPoint(a, aDir, b);
				*t2 = 0.0f;
			} else {
				*t1 = FindTValueSegToPoint(a, aDir, bEnd);
				*t2 = 1.0f;
			}
		} else {
			if (DistanceLineToPoint(a, aDir, b) < DistanceLineToPoint(b, bDir, aEnd)) {
				*t1 = FindTValueSegToPoint(a, aDir, b);
				*t2 = 0.0f;
			} else {
				*t1 = 1.0f;
				*t2 = s1;
			}
		}
	} else if (s0 == 1.0f) {
		if (s1 == 0.0f) {
			if (DistanceLineToPoint(a, aDir, b) < DistanceLineToPoint(a, aDir, bEnd)) {
				*t1 = FindTValueSegToPoint(a, aDir, b);
				*t2 = 0.0f;
			} else {
				*t1 = FindTValueSegToPoint(a, aDir, bEnd);
				*t2 = 1.0f;
			}
		} else if (s1 == 1.0f) {
			*t1 = FindTValueSegToPoint(a, aDir, bEnd);
			*t2 = 1.0f;
		} else {
			if (DistanceLineToPoint(a, aDir, bEnd) < DistanceLineToPoint(b, bDir, aEnd)) {
				*t1 = FindTValueSegToPoint(a, aDir, bEnd);
				*t2 = 1.0f;
			} else {
				*t1 = 1.0f;
				*t2 = s1;
			}
		}
	} else {
		if (s1 == 0.0f) {
			if (DistanceLineToPoint(a, aDir, b) < DistanceLineToPoint(b, bDir, a)) {
				*t1 = FindTValueSegToPoint(a, aDir, b);
				*t2 = 0.0f;
			} else {
				*t1 = 0.0f;
				*t2 = s0;
			}
		} else if (s1 == 1.0f) {
			if (DistanceLineToPoint(a, aDir, bEnd) < DistanceLineToPoint(b, bDir, a)) {
				*t1 = FindTValueSegToPoint(a, aDir, bEnd);
				*t2 = 1.0f;
			} else {
				*t1 = 0.0f;
				*t2 = s0;
			}
		} else {
			if (DistanceLineToPoint(b, bDir, a) < DistanceLineToPoint(b, bDir, aEnd)) {
				*t1 = 0.0f;
				*t2 = s0;
			} else {
				*t1 = 1.0f;
				*t2 = s1;
			}
		}
	}
	return false;
}

// A sphere moving from start to end against an edge. The return values are 0 (hits an end of the edge), 1 (hits the edge),
// 3 (misses) and 4 (closest at start or end).
// 0x00611860
int FindImpactEdgeToShaft(const Vector3 &start, const Vector3 &end, const Vector3 &edge0, const Vector3 &edge1, float radius,
	int *type, Vector3 *normal, float *depth, Vector3 *point, float *t)
{
	Vector3 edge, dir, n;
	edge.Subtract(edge1, edge0);
	dir.Subtract(end, start);
	float dist = DistanceLineToLine(edge0, edge, start, dir, &n, 0.0012217f);
	if (dist > radius)
		return 3;

	float s;
	if (FindTValuesSegToSeg(edge0, edge, start, dir, &s, t)) {
		*type = 0;
		normal->Negate(n);
		*depth = radius - dist;
		point->AddScaled(start, dir, *t);
		return 1;
	}

	if (*t > 0.0f && *t < 1.0f) {
		if (s < 0.5f) {
			*type = 1;
			normal->Set(edge0);
		} else {
			*type = 2;
			normal->Set(edge1);
		}
		point->AddScaled(start, dir, *t);
		normal->Subtract(*point);
		float mag2 = normal->Mag2();
		if (radius * radius < mag2)
			return 3;
		if (mag2 > 0.0f) {
			float mag = sqrtf(mag2);
			*depth = radius - mag;
			normal->InvScale(-mag);
		} else {
			*depth = radius;
			normal->Subtract(edge0, edge1);
			if (*type == 2)
				normal->Negate();
			normal->Normalize();
		}
		return 0;
	}

	if (*t < 0.5f) {
		*t = 0.0f;
		point->Set(start);
	} else {
		*t = 1.0f;
		point->Set(end);
	}
	return 4;
}
