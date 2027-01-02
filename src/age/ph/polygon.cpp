#include "ph/polygon.h"
#include "ph/intersection.h"
#include "vector/geometry.h"
#include <SDL3/SDL_stdinc.h>
#include <string.h>


// 0x005D18A0
phPolygon::phPolygon()
{
	for (int i = 0; i < 4; i++) {
		Vertices[i] = 0;
		Edges[i] = 0;
	}
	Normal.Set(0.0f, 0.0f, 1.0f);
}

// 0x005D18E0
void phPolygon::Copy(const phPolygon &polygon)
{
	Normal.Set(polygon.Normal);
	Area = polygon.Area;
	memcpy(Vertices, polygon.Vertices, sizeof(Vertices));
	memcpy(Edges, polygon.Edges, sizeof(Edges));
}

// 0x005D1920
void phPolygon::CalculateNormal(const Vector3 *vertices)
{
	unsigned char material = Material;
	Vector3 a, b;
	a.Subtract(vertices[Vertices[2]], vertices[Vertices[1]]);
	b.Subtract(vertices[Vertices[0]], vertices[Vertices[1]]);
	Normal.Cross(a, b);
	Area = Normal.Mag2();
	if (Area > 1e-12f) {
		float mag = sqrtf(Area);
		Normal.Scale(1.0f / mag);
		Area = mag * 0.5f;
	}
	if (Vertices[3]) {
		const Vector3 &v3 = vertices[Vertices[3]];
		a.Subtract(vertices[Vertices[0]], v3);
		b.Subtract(vertices[Vertices[2]], v3);
		Vector3 other;
		other.Cross(a, b);
		Area += other.Mag() * 0.5f;
	}
	Material = material;
}

// 0x005D1AB0
int phPolygon::TestSegmentDirected(const Vector3 *vertices, const phSegment &segment, phIntersection *intersection, float maxDistance) const
{
	const Vector3 &v0 = vertices[Vertices[0]];
	const Vector3 &v1 = vertices[Vertices[1]];
	const Vector3 &v2 = vertices[Vertices[2]];
	Vector3 dir;
	dir.Subtract(segment.EndPos, segment.StartPos);
	float startDist, endDist, t;
	int result = SegmentToTriangleIntersection(segment.StartPos, dir, segment.EndPos, Normal, v0, v1, v2, &startDist, &endDist, &t);
	if (result >= 4 && Vertices[3]) {
		const Vector3 &v3 = vertices[Vertices[3]];
		result = SegmentToTriangleIntersection(segment.StartPos, dir, segment.EndPos, Normal, v0, v2, v3, &startDist, &endDist, &t);
	}
	int hit = result == 0;
	if (hit) {
		if (t > maxDistance)
			return 0;
		intersection->Position = dir * t + segment.StartPos;
		intersection->Normal = Normal;
		intersection->Distance = t;
		intersection->Depth = -endDist;
		intersection->IsFront = true;
	}
	return hit;
}


// 0x005D1C30
int phPolygon::TestSegmentUndirected(const Vector3 *vertices, const phSegment &segment, phIntersection *intersection, float maxDistance,
	float minDistance) const
{
	const Vector3 &v0 = vertices[Vertices[0]];
	const Vector3 &v1 = vertices[Vertices[1]];
	const Vector3 &v2 = vertices[Vertices[2]];
	const Vector3 &v3 = vertices[Vertices[3]];
	Vector3 dir;
	dir = segment.EndPos - segment.StartPos;
	float startDist, endDist, t;
	int hit = SegmentToPolygonIntersection(segment.StartPos, dir, segment.EndPos, Normal, v0, v1, v2, Vertices[3] ? &v3 : 0, &startDist, &endDist, &t) == 0;
	if (!hit)
		return hit;
	if (t < minDistance && t > maxDistance)
		return 0;
	intersection->Position = dir * t + segment.StartPos;
	intersection->Normal = Normal;
	intersection->Distance = t;
	if (startDist > 0.0f) {
		intersection->Depth = -endDist;
		intersection->IsFront = true;
		return hit;
	} else {
		intersection->Depth = -startDist;
		intersection->IsFront = false;
	}
	return hit;
}


SDL_FORCE_INLINE int DetectQuadDirected(const Vector3 &start, const Vector3 &end, const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, const Vector3 &v3,
	unsigned short isQuad)
{
	Vector3 dir, e1, e2, p;
	int result;
	dir.Subtract(end, start);
	e1.Subtract(v1, v0);
	e2.Subtract(v2, v0);
	p.Cross(dir, e2);
	float det = e1.Dot(p);
	if (det < 7.62939453125e-06f)
		return 1;

	Vector3 d;
	d = start - v0;
	float u = d.Dot(p);
	if (!(u < 0.0f || u > det)) {
		Vector3 q;
		q.Cross(d, e1);
		float v = q.DotProduct(dir);
		if (!(v < 0.0f || u + v > det))
			return 0;
		result = 3;
	} else {
		result = 2;
	}

	if (isQuad) {
		Vector3 e3;
		e3.Subtract(v3, v0);
		Vector3 p3;
		p3.Cross(dir, e3);
		det = e2.Dot(p3);
		if (det < 7.62939453125e-06f)
			return 4;

		u = d.Dot(p3);
		if (!(u < 0.0f || u > det)) {
			p3.Cross(d, e2);
			float v = p3.DotProduct(dir);
			if (!(v < 0.0f || u + v > det))
				return 0;
			return 6;
		}
		return 5;
	}
	return result;
}

// 0x005D1DD0
int phPolygon::DetectSegmentDirected(const Vector3 *vertices, const Vector3 &start, const Vector3 &end) const
{
	const Vector3 &v0 = vertices[Vertices[0]];
	const Vector3 &v1 = vertices[Vertices[1]];
	const Vector3 &v2 = vertices[Vertices[2]];
	const Vector3 &v3 = vertices[Vertices[3]];
	return DetectQuadDirected(start, end, v0, v1, v2, v3, Vertices[3]) == 0;
}


SDL_FORCE_INLINE int DetectQuadUndirected(const Vector3 &start, const Vector3 &end, const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, const Vector3 &v3,
	unsigned short isQuad)
{
	Vector3 dir, e1, e2, p;
	int result;
	dir.Subtract(end, start);
	e1.Subtract(v1, v0);
	e2.Subtract(v2, v0);
	p.Cross(dir, e2);
	float det = e1.Dot(p);
	float sign;
	if (det > 0.0f) {
		sign = 1.0f;
	} else {
		sign = -1.0f;
		det = -det;
	}
	if (det < 7.62939453125e-06f)
		return 1;

	Vector3 d;
	d = start - v0;
	float u = d.Dot(p) * sign;
	if (!(u < 0.0f || u > det)) {
		Vector3 q;
		q.Cross(d, e1);
		float v = q.DotProduct(dir) * sign;
		if (!(v < 0.0f || u + v > det))
			return 0;
		result = 3;
	} else {
		result = 2;
	}

	if (isQuad) {
		Vector3 e3;
		e3.Subtract(v3, v0);
		Vector3 p3;
		p3.Cross(dir, e3);
		det = e2.Dot(p3);
	if (det > 0.0f) {
		sign = 1.0f;
	} else {
		sign = -1.0f;
		det = -det;
	}
		if (det < 7.62939453125e-06f)
			return 4;

		u = d.Dot(p3) * sign;
		if (!(u < 0.0f || u > det)) {
			p3.Cross(d, e2);
			float v = p3.DotProduct(dir) * sign;
			if (!(v < 0.0f || u + v > det))
				return 0;
			return 6;
		}
		return 5;
	}
	return result;
}

// 0x005D2150
int phPolygon::DetectSegmentUndirected(const Vector3 *vertices, const Vector3 &start, const Vector3 &end) const
{
	const Vector3 &v0 = vertices[Vertices[0]];
	const Vector3 &v1 = vertices[Vertices[1]];
	const Vector3 &v2 = vertices[Vertices[2]];
	const Vector3 &v3 = vertices[Vertices[3]];
	return DetectQuadUndirected(start, end, v0, v1, v2, v3, Vertices[3]) == 0;
}

// 0x005D2540
void phPolygon::InitTriangle(unsigned short v0, unsigned short v1, unsigned short v2, const Vector3 *vertices)
{
	Vertices[0] = v0;
	Vertices[1] = v1;
	Vertices[2] = v2;
	Vertices[3] = 0;
	CalculateNormal(vertices);
}

// 0x005D2570
void phPolygon::InitQuad(unsigned short v0, unsigned short v1, unsigned short v2, unsigned short v3, const Vector3 *vertices)
{
	Vertices[0] = v0;
	Vertices[1] = v1;
	Vertices[2] = v2;
	Vertices[3] = v3;
	CalculateNormal(vertices);
}
