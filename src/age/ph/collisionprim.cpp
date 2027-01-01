// The file name is ours. Names: see collisionprim.h.
#include "ph/collisionprim.h"
#include "ph/bound.h"
#include "ph/intersection.h"
#include "ph/polygon.h"
#include "vector/geometry.h"
#include "vector/sumorder.h"
#include "ph/phmath.h"



// 0x005BC1E0
bool phCollisionPrim::SweptSpherePointTest(const Vector3 &center, const Vector3 &axis, float radius2, const Vector3 &point,
	const Vector3 &normal)
{
	Vector3 toPoint(point);
	toPoint.Subtract(center);
	float distance = toPoint.Dot(axis);
	Vector3 side;
	side.SubtractScaled(toPoint, axis, distance);
	float left2 = radius2 - side.Mag2();
	if (left2 > 0.0f) {
		distance -= sqrtf(left2);
		if (distance > 0.0f) {
			Vector3 hit(center);
			hit.AddScaled(axis, distance);
			toPoint.Subtract(point, hit);
			if (toPoint.Dot(normal) > 0.0f)
				return true;
		}
	}
	return false;
}


// 0x005BC310
bool phCollisionPrim::SweptSphereToPoint(const Vector3 &center, const Vector3 &axis, const Vector3 &end, float radius2, const Vector3 &point,
	float &depth, Vector3 &position, Vector3 &normal)
{
	Vector3 toPoint(point);
	toPoint.Subtract(center);
	float distance = toPoint.Dot(axis);
	if (distance > 0.0f) {
		Vector3 side(toPoint);
		side.SubtractScaled(axis, distance);
		float side2 = side.y * side.y + side.z * side.z + side.x * side.x;
		if (side2 < radius2) {
			Vector3 toEnd(end);
			toEnd.Subtract(point);
			float end2 = toEnd.Mag2();
			float back2 = radius2 - side2;
			float back = back2 > 1e-6f ? sqrtf(back2) : 0.0f;
			if (Dot132(toEnd, axis) > 0.0f) {
				float side = end2 - side2;
				if (side > 1e-6f)
					back += sqrtf(side);
			} else {
				if (end2 > radius2)
					return false;
				float side = end2 - side2;
				if (side > 1e-6f)
					back -= sqrtf(side);
			}
			if (back > depth) {
				depth = back;
				position.Set(point);
				toPoint.SubtractScaled(end, axis, back);
				normal.Subtract(toPoint, position);
				normal.Normalize();
				return true;
			}
		}
	}
	return false;
}

// 0x005BC510
bool phCollisionPrim::SegmentSphereTest(const Vector3 &center, float radius2, const Vector3 &start, const Vector3 &end)
{
	Vector3 toStart;
	toStart.Subtract(start, center);
	Vector3 axis;
	axis.Subtract(end, start);
	float dot = toStart.DotProduct(axis);
	if (dot >= 0.0f)
		return toStart.Mag2() <= radius2;
	float length2 = axis.Mag2();
	if (-dot >= length2) {
		toStart.Subtract(end, center);
		return toStart.Mag2() <= radius2;
	}
	return toStart.Mag2() * length2 - dot * dot <= radius2 * length2;
}

// 0x005BC630
bool phCollisionPrim::SegmentSphereTest(const Vector3 &center, float radius, const phSegment &segment)
{
	Vector3 toStart;
	toStart.Subtract(segment.StartPos, center);
	Vector3 axis;
	axis.Subtract(segment.EndPos, segment.StartPos);
	float dot = toStart.Dot(axis);
	if (dot >= 0.0f)
		return toStart.Mag2() <= radius * radius;
	float length2 = axis.Mag2();
	if (-dot >= length2) {
		Vector3 toEnd;
		toEnd.Subtract(segment.EndPos, center);
		return toEnd.Mag2() <= radius * radius;
	}
	return toStart.Mag2() * length2 - dot * dot <= length2 * radius * radius;
}

// 0x005BC730
bool phCollisionPrim::SegmentSphereTest(float radius2, const Vector3 &start, const Vector3 &end)
{
	Vector3 axis;
	axis.Subtract(end, start);
	float dot = start.Dot(axis);
	if (dot >= 0.0f)
		return start.Mag2() <= radius2;
	float length2 = axis.Mag2();
	if (-dot >= length2)
		return end.Mag2() <= radius2;
	return start.Mag2() * length2 - dot * dot <= radius2 * length2;
}

// 0x005BC840
bool phCollisionPrim::SphereToPolygonal(const Vector3 &center, float radius, const phBoundPolygonal *bound, Vector3 &position, Vector3 &normal,
	float &depth)
{
	bool isHit = false;
	Vector3 offset;
	offset.Subtract(center, bound->Offset);
	float reach = bound->GetRadius() + radius;
	if (offset.Mag2() > reach * reach)
		return false;
	bool useList = bound->Unknown58 != 0;
	int numPolygons = useList ? bound->NumListPolygons : bound->NumPolygons;
	depth = 0.0f;
	for (int i = 0; i < numPolygons; i++) {
		const phPolygon *polygon = useList ? &bound->Polygons[bound->ListPolygons[i]] : &bound->Polygons[i];
		int numVertices = polygon->GetNumVertices();
		Vector3 vertices[4];
		for (int j = 0; j < numVertices; j++)
			vertices[j].Set(bound->Vertices[polygon->GetVertexIndex(j)]);
		Vector3 hitPosition;
		Vector3 hitPolygonPosition;
		int index;
		Vector3 hitNormal;
		float hitDepth;
		if (FUN_0060db90(center, radius, vertices, numVertices, polygon->Normal, hitPosition, hitPolygonPosition, &index, hitNormal,
			&hitDepth) != 3 && fabsf(hitDepth - radius) < fabsf(depth - radius)) {
			depth = hitDepth;
			normal.Set(hitNormal);
			position.Set(hitPolygonPosition);
			isHit = true;
		}
	}
	return isHit;
}

// 0x005BCAE0
bool phCollisionPrim::SweptSphereToEdge(const Vector3 &center, const Vector3 &axis, const Vector3 &end, const Vector3 &start,
	const Vector3 &edge, float radius, float length, const Vector3 &polygonNormal, float minCosine, float &depth, Vector3 &position,
	Vector3 &normal)
{
	if (length > 0.0001f) {
		Vector3 direction;
		float edge2 = edge.x * edge.x + edge.y * edge.y + edge.z * edge.z;
		if (edge2 > 0.0f) {
			float dot = axis.x * edge.x + axis.y * edge.y + axis.z * edge.z;
			Vector3 offset(start);
			offset.Subtract(center);
			float det = (edge2 * length) * length - dot * dot;
			if (fabsf(det) > 1e-6f) {
				float inv = 1.0f / det;
				float edgeDot = (offset.y * edge.y + offset.z * edge.z) + offset.x * edge.x;
				float b = 2.0f * (dot * edgeDot - (offset.x * axis.x + offset.y * axis.y + offset.z * axis.z) * edge2);
				float c = (offset.x * offset.x + offset.y * offset.y + offset.z * offset.z - radius * radius) * edge2 - edgeDot * edgeDot;
				float t;
				if (FUN_005cec40(b * inv, c * inv, &t, 0, 1e-6f) > 0 && t >= 0.0f && t <= 1.0f) {
					float distance = (1.0f - t) * length;
					if (distance > depth) {
						direction.Set(center);
						direction.AddScaled(axis, t);
						offset.Subtract(start, direction);
						t = -((offset.x * edge.x + offset.y * edge.y + offset.z * edge.z) / edge2);
						if (t >= 0.0f && t <= 1.0f) {
							position.AddScaled(start, edge, t);
							normal.Subtract(direction, position);
							normal.Normalize();
							if (normal.x * polygonNormal.x + normal.y * polygonNormal.y + normal.z * polygonNormal.z > minCosine || axis.x * polygonNormal.x + axis.y * polygonNormal.y + axis.z * polygonNormal.z < 0.0f) {
								depth = distance;
								return true;
							}
							return false;
						}
					}
				}
			}
		}
		direction.Set(axis);
		length = 1.0f / length;
		direction.Scale(length);
		length = radius * radius;
		if (SweptSpherePointTest(center, direction, length, start, edge))
			return SweptSphereToPoint(center, direction, end, length, start, depth, position, normal);
		Vector3 edgeEnd(start);
		edgeEnd.Add(edge);
		Vector3 opposite(edge);
		opposite.Negate();
		if (SweptSpherePointTest(center, direction, length, edgeEnd, opposite))
			return SweptSphereToPoint(center, direction, end, length, edgeEnd, depth, position, normal);
	}
	return false;
}


// 0x005BCED0
bool phCollisionPrim::HotdogToPolygonal(const Vector3 &center, const Vector3 &axis, float radius, float length,
	const phBoundPolygonal *bound, Vector3 &position, Vector3 &normal, float &depth, bool isSweep)
{
	{
		Vector3 middle(center);
		middle.AddScaled(axis, 0.5f);
		Vector3 fromBound;
		fromBound.Subtract(middle, bound->Offset);
		float reach = length * 0.5f + radius;
		reach += bound->GetRadius();
		if (fromBound.Mag2() > reach * reach)
			return false;
	}
	bool isHit = false;
	Vector3 end(center);
	end.Add(axis);
	const Vector3 *boundVertices = bound->Vertices;
	bool useList = bound->Unknown58 != 0;
	int numPolygons = useList ? bound->NumListPolygons : bound->NumPolygons;
	depth = 0.0f;
	Vector3 direction(0.0f, 0.0f, 0.0f);
	Vector3 offset(0.0f, 0.0f, 0.0f);
	float t = 0.0f;
	Vector3 hitPolygonPosition;
	int index;
	Vector3 hitNormal;
	float hitDepth;
	phSegment segment;
	Vector3 polygonNormal;
	Vector3 edgeNormal;
	Vector3 edgeVector;
	Vector3 hitPosition;
	if (!isSweep) {
		segment.Set(center, end, 1);
		for (int i = 0; i < numPolygons; i++) {
			const phPolygon *polygon = useList ? &bound->Polygons[bound->ListPolygons[i]] : &bound->Polygons[i];
			int numVertices = polygon->GetNumVertices();
			Vector3 vertices[4];
			for (int j = 0; j < numVertices; j++)
				vertices[j].Set(bound->Vertices[polygon->GetVertexIndex(j)]);
			polygonNormal.Set(polygon->Normal);
			if (FUN_0060db90(center, radius, vertices, numVertices, polygonNormal, hitPosition, hitPolygonPosition, &index, hitNormal,
				&hitDepth) != 3 && hitDepth > depth && hitNormal.Dot(axis) >= 0.0f) {
				depth = hitDepth;
				position.Set(hitPolygonPosition);
				normal.Set(hitNormal);
				isHit = true;
			}
			if (FUN_0060db90(end, radius, vertices, numVertices, polygonNormal, hitPosition, hitPolygonPosition, &index, hitNormal,
				&hitDepth) != 3 && hitDepth > depth && hitNormal.Dot(axis) <= 0.0f) {
				depth = hitDepth;
				position.Set(hitPolygonPosition);
				normal.Set(hitNormal);
				isHit = true;
			}
			phIntersection intersection;
			if (polygon->TestSegmentUndirected(boundVertices, segment, &intersection, 2.0f, 2.0f) && intersection.Depth > depth) {
				depth = intersection.Depth;
				position.Set(intersection.Position);
				normal.Set(intersection.Normal);
				isHit = true;
			}
		}
	} else {
		if (length > 0.0f)
			direction.Scale(axis, 1.0f / length);
		for (int i = 0; i < numPolygons; i++) {
			const phPolygon *polygon = useList ? &bound->Polygons[bound->ListPolygons[i]] : &bound->Polygons[i];
			polygonNormal.Set(polygon->Normal);
			offset.Subtract(center, bound->Vertices[polygon->GetVertexIndex(0)]);
			float dot = polygonNormal.Dot(direction);
			if (dot < 0.0f) {
				float speed = dot * length;
				t = -(polygonNormal.Dot(offset) / speed);
				if (t > 0.0f && speed < 0.0f) {
					float margin = radius / (dot * length);
					if (1.0f - margin >= t) {
						hitDepth = (1.0f - t - margin) * length;
						if (hitDepth < length && hitDepth > depth) {
							offset.AddScaled(center, direction, length - hitDepth);
							end.SubtractScaled(offset, polygonNormal, radius * 1.01f);
							segment.Set(offset, end, 1);
							if (polygon->DetectSegmentDirected(boundVertices, segment.StartPos, segment.EndPos)) {
								depth = hitDepth;
								position.SubtractScaled(offset, polygonNormal, radius);
								normal.Set(polygonNormal);
								isHit = true;
							}
						}
					}
				}
			}
		}
	}
	int numEdges = useList ? bound->NumListEdges : bound->NumEdges;
	if (!isSweep) {
		for (int i = 0; i < numEdges; i++) {
			const phPolyPair *edge = useList ? &bound->Edges[bound->ListEdges[i]] : &bound->Edges[i];
			int type = FindImpactEdgeToShaft(center, end, bound->Vertices[edge->GetVertex1()], bound->Vertices[edge->GetVertex2()], radius, &index,
				&hitNormal, &hitDepth, &hitPosition, &t);
			if (type != 3 && type != 4 && hitDepth > depth) {
				depth = hitDepth;
				position.SubtractScaled(hitPosition, hitNormal, radius - hitDepth);
				normal.Set(hitNormal);
				isHit = true;
			}
		}
	} else {
		for (int i = 0; i < numEdges; i++) {
			int index = useList ? bound->ListEdges[i] : i;
			const phPolyPair *edge = &bound->Edges[index];
			direction.Set(bound->Vertices[edge->GetVertex1()]);
			edgeVector.Subtract(bound->Vertices[edge->GetVertex2()], direction);
			offset.Set(center);
			offset.Add(axis);
			Vector3 buffer;
			edgeNormal = bound->GetEdgeNormal(index, buffer);
			if (SweptSphereToEdge(center, axis, offset, direction, edgeVector, radius, length, edgeNormal, bound->GetEdgeCosine(index), hitDepth,
				hitPolygonPosition, hitNormal)) {
				depth = hitDepth;
				position.Set(hitPolygonPosition);
				normal.Set(hitNormal);
				isHit = true;
			}
		}
	}
	return isHit;
}

