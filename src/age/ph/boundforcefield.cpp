// Names: see boundforcefield.h.
#include "ph/boundforcefield.h"
#include "data/timemgr.h"
#include "data/tokenizer.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include <float.h>
#include "ph/polygon.h"
#include "vector/sumorder.h"


// 0x005A2280
void phBoundForceField::Reset()
{
	Active = false;
	IsGrowing = false;
	TimeLeft = FLT_MAX;
}

// 0x005A2290
void phBoundForceField::Init()
{
	ForceCoef = 0.0f;
	Position.Zero();
	Radius = 0.0f;
	IsGrowing = false;
	CalculateExtents();
	TimeLeft = FLT_MAX;
	FadeFactor = 1.0f;
}

// 0x005A22C0
void phBoundForceField::CalculateExtents()
{
	Min = Position;
	Max = Position;
	Min.x -= Radius;
	Min.y -= Radius;
	Min.z -= Radius;
	Max.x += Radius;
	Max.y += Radius;
	Max.z += Radius;
	Unknown3C = Radius;
}

// 0x005A2330
phBoundForceField::~phBoundForceField()
{
	if (Active)
		Active = false;
}

// 0x005A2350
void phBoundForceField::Grow(float radius, float stopRadius, float radiusRate)
{
	Radius = radius;
	StopRadius = stopRadius;
	RadiusRate = radiusRate;
	IsGrowing = true;
	CalculateExtents();
}

// 0x005A2380
bool phBoundForceField::Update()
{
	if (!Active)
		return false;
	ForceCoef *= FadeFactor;
	TimeLeft -= datTimeManager::GetSeconds();
	if (TimeLeft < 0.0f || ForceCoef == 0.0f) {
		Active = false;
		return true;
	}
	if (IsGrowing) {
		Radius += datTimeManager::GetSeconds() * RadiusRate;
		if (Radius > StopRadius) {
			Radius = StopRadius;
			IsGrowing = false;
		}
		CalculateExtents();
	}
	return false;
}

// 0x005A2400
bool phBoundForceField::TestPoint(const Vector3 &point, phIntersection *intersection) const
{
	Vector3 v(point);
	if (IsOffset)
		v.Subtract(Offset);
	float distance2 = v.Mag2();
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

// 0x005A24E0
bool phBoundForceField::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	if (Active) {
		phSegment local;
		local.StartPos.Subtract(segment->StartPos, Position);
		local.EndPos.Subtract(segment->EndPos, Position);
		float radius2 = Radius * Radius;
		if (local.StartPos.Mag2() < radius2)
			return false;
		Vector3 direction;
		direction.Subtract(local.EndPos, local.StartPos);
		float t1, t2;
		if (!SegmentToSphereIntersections(local.StartPos, direction, radius2, &t1, &t2) || t1 > maxDistance)
			return false;
		if (!intersection)
			return true;
		if (segment->Flag == 3)
			return true;
		Vector3 normal, position;
		normal.Scale(direction, t1);
		normal.Add(local.StartPos);
		position.Lerp(t1, local.StartPos, local.EndPos);
		intersection->Set(position, normal, t1, 0.0f, 0, true, 0);
		return true;
	}
	return false;
}

// The force is the part of the sphere that the field covers, times ForceCoef over the square of the distance (type 0) or that
// gets weaker to the edge (type 1).
// 0x005A2660
bool phBoundForceField::TestImpactSphere(phImpact *impact)
{
	if (Active) {
		float radius = impact->BoundB->GetRadius();
		Vector3 center, direction;
		impact->BoundB->GetWorldOffset(*impact->MatrixB, center);
		direction.Subtract(Position, center);
		float distance2 = direction.Mag2();
		if (distance2 > 0.0f) {
			float radius2 = radius * radius;
			distance2 = ::Max(distance2, radius2);
			distance2 = ::Max(distance2, MinForceRadius * MinForceRadius);
			Vector3 normal, position, impulse;
			normal.Scale(direction, 1.0f / sqrtf(distance2));
			position.Set(Position);
			position.SubtractScaled(normal, Radius);
			float force = 0.0f;
			switch (ForceType) {
			case 0:
				force = ForceCoef / distance2 * radius2 * 3.14159265f;
				break;
			case 1: {
				float fieldRadius2 = Radius * Radius;
				if (distance2 > fieldRadius2) {
					float t = distance2 - radius2 - fieldRadius2;
					force = (radius2 - t * t / (distance2 * 4.0f)) * ForceCoef * 3.14159265f;
				} else {
					force = (1.0f - radius2 / distance2) * ForceCoef * radius2 * 3.14159265f;
				}
				force = ::Max(force, 0.0f);
				break;
			}
			}
			impulse.Scale(normal, force);
			if (HasDirection)
				impulse.Scale(normal.Dot(Direction));
			impact->AddForceContact(position, position, normal, 0.0f, phImpactContact::POINT_FACE, 0, 0, impulse, true);
			impact->HasImpulses = true;
			return true;
		}
	}
	return false;
}


// 0x005A28D0
bool phBoundForceField::TestImpactGeometry(phImpact *impact)
{
	if (Active) {
		const Matrix34 &matrix = *impact->MatrixB;
		phBoundPolygonal *bound = (phBoundPolygonal *)impact->BoundB;
		Vector3 center;
		matrix.UnTransform(Position, center);
		Vector3 direction(0.0f, 0.0f, 0.0f);
		if (HasDirection)
			matrix.UnTransform3x3(Direction, direction);
		float force = 0.0f;
		float maxInvDistance2 = 1.0f / (MinForceRadius * MinForceRadius);
		int numPolygons = bound->NumPolygons;
		for (int i = 0; i < numPolygons; i++) {
			phPolygon &polygon = bound->Polygons[i];
			Vector3 vertices[4];
			vertices[0] = bound->GetVertices()[polygon.GetVertexIndex(0)];
			int numVertices = polygon.GetNumVertices();
			Vector3 normal;
			normal.Subtract(center, vertices[0]);
			float scale;
			float distance = (normal.x * polygon.Normal.x + normal.z * polygon.Normal.z) + normal.y * polygon.Normal.y;
			if (distance <= 0.0f)
				continue;
			if (distance >= Radius)
				continue;
			if (HasDirection && (direction.x * polygon.Normal.x + direction.z * polygon.Normal.z) + direction.y * polygon.Normal.y > 0.0f)
				continue;
			int j;
			for (j = 1; j < numVertices; j++)
				vertices[j] = bound->Vertices[polygon.GetVertexIndex(j)];
			Vector3 spherePosition, position;
			int index;
			float depth;
			int type = FindImpactPolygonToSphere(center, Radius, vertices, numVertices, polygon.Normal, spherePosition, position, &index, normal,
				&depth);
			if (type == 3)
				continue;
			switch (ForceType) {
			case 0: {
				float distance2 = distance * distance;
				float closest = Radius - depth;
				float fraction;
				if (closest > distance)
					fraction = distance / closest;
				else
					fraction = 1.0f;
				float sum = 0.0f;
				float totalWeight = 0.0f;
				Vector3 total(0.0f, 0.0f, 0.0f);
				for (j = 0; j < numVertices; j++) {
					normal.Subtract(center, vertices[j]);
					scale = 1.0f / normal.Mag2();
					distance = 1.0f - scale * distance2;
					sum += ::Min(scale, maxInvDistance2) * distance;
					normal.Subtract(vertices[j], position);
					if (type == 2)
						normal.Scale(0.5f);
					float length2 = (normal.y * normal.y + normal.z * normal.z) + normal.x * normal.x;
					if (length2 > distance2)
						normal.Scale(scale = sqrtf(distance2 / length2));
					normal.Add(position, normal);
					total.AddScaled(normal, distance);
					totalWeight += distance;
				}
				distance = 1.0f / totalWeight;
				total.Scale(distance);
				position.x = ((total.x * matrix.a.x + total.y * matrix.b.x) + total.z * matrix.c.x) + matrix.d.x;
				position.y = ((total.y * matrix.b.y + total.z * matrix.c.y) + total.x * matrix.a.y) + matrix.d.y;
				position.z = ((total.y * matrix.b.z + total.z * matrix.c.z) + total.x * matrix.a.z) + matrix.d.z;
				{
					normal.x = (polygon.Normal.y * matrix.b.x + polygon.Normal.z * matrix.c.x) + polygon.Normal.x * matrix.a.x;
					normal.y = (polygon.Normal.x * matrix.a.y + polygon.Normal.z * matrix.c.y) + polygon.Normal.y * matrix.b.y;
					normal.z = (polygon.Normal.y * matrix.b.z + polygon.Normal.z * matrix.c.z) + polygon.Normal.x * matrix.a.z;
				}
				force = (((polygon.Area * ForceCoef) * distance) * fraction) * sum;
				break;
			}
			case 1:
				position.Zero();
				for (j = 0; j < numVertices; j++)
					position.Add(vertices[j]);
				scale = 1.0f / (float)numVertices;
				position.Scale(scale);
				normal.Subtract(center, position);
				normal.Scale(normal.InvMag());
				force = Dot132(normal, polygon.Normal) * polygon.Area * ForceCoef;
				force = ::Max(force, 0.0f);
				{
					normal.x = (polygon.Normal.y * matrix.b.x + polygon.Normal.z * matrix.c.x) + polygon.Normal.x * matrix.a.x;
					normal.y = (polygon.Normal.x * matrix.a.y + polygon.Normal.z * matrix.c.y) + polygon.Normal.y * matrix.b.y;
					normal.z = (polygon.Normal.y * matrix.b.z + polygon.Normal.z * matrix.c.z) + polygon.Normal.x * matrix.a.z;
				}
				{
					Vector3 local(position);
					position.x = ((local.x * matrix.a.x + local.y * matrix.b.x) + local.z * matrix.c.x) + matrix.d.x;
					position.y = ((local.y * matrix.b.y + local.z * matrix.c.y) + local.x * matrix.a.y) + matrix.d.y;
					position.z = ((local.y * matrix.b.z + local.z * matrix.c.z) + local.x * matrix.a.z) + matrix.d.z;
				}
				break;
			}
			Vector3 impulse;
			impulse.Scale(normal, force);
			if (HasDirection)
				impulse.Scale((normal.y * Direction.y + normal.z * Direction.z) + normal.x * Direction.x);
			impact->AddForceContact(spherePosition, position, normal, 0.0f, phImpactContact::POINT_FACE, 0, i, impulse, true);
		}
		impact->HasImpulses = true;
		return impact->NumContacts > impact->NumOldContacts;
	}
	return false;
}

// 0x005A30E0
bool phBoundForceField::TestImpact(phImpact *impact)
{
	if (Active) {
		if (impact->BoundB->GetType() == UNKNOWN12)
			return impact->BoundB->Virtual6C(impact);
		return phBound::TestImpact(impact);
	}
	return false;
}

// 0x005A3120
bool phBoundForceField::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	if (tokenizer.CheckToken("forcecoef:"))
		ForceCoef = tokenizer.GetFloat();
	else
		ForceCoef = 0.0f;
	if (tokenizer.CheckToken("stopradius:"))
		StopRadius = tokenizer.GetFloat();
	else
		StopRadius = 10.0f;
	if (tokenizer.CheckToken("radiusrate:"))
		RadiusRate = tokenizer.GetFloat();
	else
		RadiusRate = 1.0f;
	if (tokenizer.CheckToken("minforceradius:"))
		MinForceRadius = tokenizer.GetFloat();
	else
		MinForceRadius = 1.0f;
	float duration;
	if (RadiusRate > 0.0f)
		duration = StopRadius / RadiusRate;
	else
		duration = FLT_MAX;
	// The value is not used.
	if (tokenizer.CheckToken("fadefactor:"))
		FadeFactor = tokenizer.GetFloat();
	Duration = TimeLeft = duration;
	FadeFactor = 1.0f;
	if (tokenizer.CheckToken("direction:")) {
		tokenizer.GetVector(Direction);
		Direction.Normalize();
	}
	if (tokenizer.CheckToken("forcetype:"))
		ForceType = tokenizer.GetInt();
	return true;
}

// 0x005A3260
bool phBoundForceField::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	if (tokenizer.CheckToken("forcecoef:"))
		ForceCoef = tokenizer.GetFloat();
	else
		ForceCoef = 0.0f;
	if (tokenizer.CheckToken("stopradius:"))
		StopRadius = tokenizer.GetFloat();
	else
		StopRadius = 10.0f;
	if (tokenizer.CheckToken("radiusrate:"))
		RadiusRate = tokenizer.GetFloat();
	else
		RadiusRate = 1.0f;
	if (tokenizer.CheckToken("minforceradius:"))
		MinForceRadius = tokenizer.GetFloat();
	else
		MinForceRadius = 1.0f;
	float duration;
	if (RadiusRate > 0.0f)
		duration = StopRadius / RadiusRate;
	else
		duration = FLT_MAX;
	if (tokenizer.CheckToken("fadefactor:"))
		FadeFactor = tokenizer.GetFloat();
	Duration = TimeLeft = duration;
	FadeFactor = 1.0f;
	if (tokenizer.CheckToken("forcetype:"))
		ForceType = tokenizer.GetInt();
	return true;
}

// The exe has one function for both.
// 0x005A3380
bool phBoundForceField::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("forcecoef: ");
	tokenizer.Put(ForceCoef);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("stopradius: ");
	tokenizer.Put(StopRadius);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("radiusrate: ");
	tokenizer.Put(RadiusRate);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("minforceradius: ");
	tokenizer.Put(RadiusRate);	// a bug of the original: not MinForceRadius
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("fadefactor: ");
	tokenizer.Put(FadeFactor);
	tokenizer.PutDelimiter("\n");
	if (HasDirection) {
		tokenizer.PutDelimiter("\n");
		tokenizer.PutDelimiter("direction:");
		tokenizer.Put(Direction);
		tokenizer.PutDelimiter("\n");
	}
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("forcetype:");
	tokenizer.Put(ForceType);
	tokenizer.PutDelimiter("\n");
	return true;
}

bool phBoundForceField::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("forcecoef: ");
	tokenizer.Put(ForceCoef);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("stopradius: ");
	tokenizer.Put(StopRadius);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("radiusrate: ");
	tokenizer.Put(RadiusRate);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("minforceradius: ");
	tokenizer.Put(RadiusRate);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("fadefactor: ");
	tokenizer.Put(FadeFactor);
	tokenizer.PutDelimiter("\n");
	if (HasDirection) {
		tokenizer.PutDelimiter("\n");
		tokenizer.PutDelimiter("direction:");
		tokenizer.Put(Direction);
		tokenizer.PutDelimiter("\n");
	}
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("forcetype:");
	tokenizer.Put(ForceType);
	tokenizer.PutDelimiter("\n");
	return true;
}

// 0x005A3540
phBoundForceField::phBoundForceField()
{
	Type = FORCESPHERE;
	Init();
	NumMaterials = 0;
	HasDirection = false;
	ForceType = 0;
	MinForceRadius = 1.0f;
}

// 0x005A3800
bool phBoundForceField::TestImpactHotdog(phImpact *impact)
{
	if (Active) {
		const Matrix34 &matrix = *impact->MatrixB;
		phBoundHotdog *hotdog = (phBoundHotdog *)impact->BoundB;
		float radius = hotdog->GetHotdogRadius();
		Vector3 impulse, ends[2];
		ends[0].Set(matrix.d);
		impulse.Scale(matrix.b, hotdog->GetLength() * 0.5f);
		ends[1].Add(impulse, ends[0]);
		ends[0].Subtract(impulse);
		float force = 0.0f;
		for (int i = 0; i < 2; i++) {
			Vector3 direction;
			direction.Subtract(Position, ends[i]);
			float distance2 = direction.Mag2();
			if (distance2 > 0.0f) {
				float totalRadius = radius + Radius;
				if (distance2 < totalRadius * totalRadius) {
					float radius2 = radius * radius;
					distance2 = ::Max(distance2, radius2);
					distance2 = ::Max(distance2, MinForceRadius * MinForceRadius);
					Vector3 normal, position;
					normal.Scale(direction, 1.0f / sqrtf(distance2));
					position.SubtractScaled(Position, normal, Radius);
					switch (ForceType) {
					case 0:
						force = ForceCoef / distance2 * radius2 * 3.14159265f;
						break;
					case 1: {
						float fieldRadius2 = Radius * Radius;
						if (distance2 > fieldRadius2) {
							float t = distance2 - radius2 - fieldRadius2;
							force = (radius2 - t * t / (distance2 * 4.0f)) * ForceCoef * 3.14159265f;
						} else {
							force = (1.0f - radius2 / distance2) * ForceCoef * radius2 * 3.14159265f;
						}
						force = ::Max(force, 0.0f);
						break;
					}
					}
					impulse.Scale(normal, force);
					if (HasDirection)
						impulse.Scale(normal.Dot(Direction));
					impact->AddForceContact(position, position, normal, 0.0f, phImpactContact::POINT_FACE, 0, i, impulse, true);
				}
			}
		}
		impact->HasImpulses = true;
		return impact->NumContacts > impact->NumOldContacts;
	}
	return false;
}

// 0x005A35A0
void phBoundForceField::Start(float radius)
{
	Active = true;
	Grow(radius, StopRadius, RadiusRate);
	TimeLeft = StopRadius / RadiusRate;
}

// 0x005A35D0
int phBoundForceField::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	if (Active) {
		phSegment local;
		local.StartPos.Subtract(segment->StartPos, Position);
		local.EndPos.Subtract(segment->EndPos, Position);
		float radius2 = Radius * Radius;
		if (local.StartPos.Mag2() < radius2 && local.EndPos.Mag2() < radius2)
			return 0;
		Vector3 direction;
		direction.Subtract(local.EndPos, local.StartPos);
		float t1, t2;
		int count = SegmentToSphereIntersections(local.StartPos, direction, radius2, &t1, &t2);
		if (count) {
			Vector3 normal, position;
			normal.Scale(direction, t1);
			normal.Add(local.StartPos);
			if (in && segment->Flag != 3) {
				position.Lerp(t1, local.StartPos, local.EndPos);
				in->Set(position, normal, t1, 0.0f, 0, true, 0);
				if (count == 1 || !out)
					return 1;
				normal.Scale(direction, t2);
				normal.Add(local.StartPos);
				position.Lerp(t2, local.StartPos, local.EndPos);
				out->Set(position, normal, t2, 0.0f, 0, false, 0);
				return 2;
			}
			return 1;
		}
	}
	return 0;
}
