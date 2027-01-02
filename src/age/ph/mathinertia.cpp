#include "ph/mathinertia.h"
#include "ph/phmath.h"
#include "ph/polygon.h"
#include "vector/geometry.h"
#include "vector/matrix34.h"
#include "vector/quaternion.h"
#include "vector/sumorder.h"


// Densities are relative to water, 1000 kg for a cubic meter.
#define WATER_DENSITY 1000.0f

// 0x005D0010
float ComputeAcceleration(float time, float value, float velocity, float goal, float goalVelocity)
{
	float sum = velocity + goalVelocity;
	if (sum != 0.0f) {
		float distance = goal - value;
		float needed = 2.0f * (distance / sum);
		if (needed > 0.0f && needed < time) {
			float energy = 0.5f * (goalVelocity * goalVelocity - velocity * velocity);
			return energy / distance;
		}
	}
	float half = time * 0.5f;
	return 2.0f * (goal - value - half * velocity) / (half * half);
}

// 0x005D00A0
void ComputeAngAcceleration(Vector3 &acceleration, float time, float invSeconds, const Quaternion &orient, const Vector3 &angVelocity,
	const Quaternion &goal)
{
	Quaternion turn;
	turn.Conjugate(orient);
	turn.Multiply(goal);
	Vector3 axis(turn.x, turn.y, turn.z);
	Vector3 direction;
	orient.Transform(axis, direction);
	direction.Normalize();
	float speed = angVelocity.DotProduct(direction);
	Vector3 side;
	side.SubtractScaled(angVelocity, direction, speed);
	side.Normalize();
	float sideAcceleration = -(Dot132(side, angVelocity) * invSeconds);
	float needed = ComputeAcceleration(time, 0.0f, speed, turn.GetAngle(), 0.0f);
	Vector3 result(side * sideAcceleration);
	result.AddScaled(direction, needed);
	acceleration.Set(result);
}


// 0x005D0240
Vector3 PrincipalAxis(const Vector3 &diagonal, float value, float xy, float xz, float yz)
{
	float invZ = 1.0f / (value - diagonal.z);
	float invY = 1.0f / (value - diagonal.y - invZ * yz * yz);
	float y = (invZ * xz * yz + xy) * invY;
	float z = (y * yz + xz) * invZ;
	float scale = 1.0f / sqrtf(z * z + y * y + 1.0f);
	return Vector3(scale, y * scale, z * scale);
}

// 0x005D02D0
void LimitAngInertia(Vector3 &angInertia)
{
	int largest = MaxIndex(angInertia.x, angInertia.y, angInertia.z);
	if (largest != 0 && angInertia.x * 20.0f < angInertia[largest])
		angInertia.x = angInertia[largest] * 0.05f;
	if (largest != 1 && angInertia.y * 20.0f < angInertia[largest])
		angInertia.y = angInertia[largest] * 0.05f;
	if (largest != 2 && angInertia.z * 20.0f < angInertia[largest])
		angInertia.z = angInertia[largest] * 0.05f;
}

// 0x005D0360
float ComputeSphereMass(float density, float radius)
{
	return density * radius * radius * radius * 4188.78f;
}

// 0x005D0380
void ComputeSphereAngInertia(float mass, float radius, Vector3 &angInertia)
{
	angInertia.x = angInertia.y = angInertia.z = mass * radius * radius * 0.4f;
}

// 0x005D03B0
void ComputeSphere(float density, float radius, float &mass, Vector3 &angInertia)
{
	mass = ComputeSphereMass(density, radius);
	ComputeSphereAngInertia(mass, radius, angInertia);
}

// 0x005D03E0
float ComputeHotdogMass(float density, float radius, float length)
{
	return (1.3333333f * radius + length) * density * radius * radius * (PI * WATER_DENSITY);
}

// 0x005D0410
void ComputeHotdogAngInertia(float mass, float radius, float length, Vector3 &angInertia)
{
	float invLength = 1.0f / (4.0f / 3.0f * radius + length);
	float radius2 = radius * radius;
	float side = ((0.25f * length + radius) * (length * length) + (1.6f * radius + 2.25f * length) * radius2) * invLength * mass * (1.0f / 3.0f);
	angInertia.x = side;
	angInertia.y = (16.0f / 15.0f * radius + length) * radius2 * invLength * mass * 0.5f;
	angInertia.z = side;
}

// 0x005D04B0
void ComputeHotdog(float density, float radius, float length, float &mass, Vector3 &angInertia)
{
	mass = ComputeHotdogMass(density, radius, length);
	ComputeHotdogAngInertia(mass, radius, length, angInertia);
}

// 0x005D04F0
float ComputeBoxMass(float density, float x, float y, float z)
{
	return density * x * y * z * WATER_DENSITY;
}

// 0x005D0510
void ComputeBoxAngInertia(float mass, float x, float y, float z, Vector3 &angInertia)
{
	float y2 = y * y;
	float z2 = z * z;
	angInertia.x = (y2 + z2) * mass * (1.0f / 12.0f);
	float x2 = x * x;
	angInertia.y = (x2 + z2) * mass * (1.0f / 12.0f);
	angInertia.z = (x2 + y2) * mass * (1.0f / 12.0f);
}

// 0x005D0570
void ComputeBox(float density, float x, float y, float z, float &mass, Vector3 &angInertia)
{
	mass = ComputeBoxMass(density, x, y, z);
	ComputeBoxAngInertia(mass, x, y, z, angInertia);
}

// Turns a triangle so that its first two corners do not have an angle above 90 degrees.
// 0x005D05B0
void MakeBaseAcute(Vector3 *vertices, float *values)
{
	while (!IsBaseAcute(vertices)) {
		Vector3 vertex(vertices[0]);
		vertices[0].Set(vertices[1]);
		vertices[1].Set(vertices[2]);
		vertices[2].Set(vertex);
		if (values) {
			float value = values[0];
			values[0] = values[1];
			values[1] = values[2];
			values[2] = value;
		}
	}
}


// 0x005D0640
void TriangleAngInertia(Vector3 *vertices, float *x, float *y, float *z, float *xy, float *xz, float *yz)
{
	MakeBaseAcute(vertices, 0);
	Vector3 edge, side, foot;
	edge.Subtract(vertices[1], vertices[0]);
	float length2 = edge.Mag2();
	side.Subtract(vertices[2], vertices[0]);
	foot.Set(vertices[0]);
	float t = edge.Dot(side) / length2;
	foot.AddScaled(edge, t);
	Vector3 height;
	height.Subtract(vertices[2], foot);

	float x0 = vertices[0].x;
	float x1 = vertices[1].x;
	float x2 = vertices[2].x;
	float y0 = vertices[0].y;
	float y1 = vertices[1].y;
	float y2 = vertices[2].y;
	float z0 = vertices[0].z;
	float z1 = vertices[1].z;
	float z2 = vertices[2].z;
	float scale = height.Mag() * sqrtf(length2) * (1.0f / 60.0f);
	float xx = (x0 * (x2 + x1 + x0) + x2 * (x2 + x1) + x1 * x1) * scale;
	float yy = (y0 * (y2 + y1 + y0) + y2 * (y2 + y1) + y1 * y1) * scale;
	float zz = (z0 * (z2 + z1 + z0) + z2 * (z2 + z1) + z1 * z1) * scale;
	*x = yy + zz;
	*y = xx + zz;
	*z = xx + yy;
	scale *= -0.5f;
	*xy = (2.0f * (x2 * y2 + x1 * y1 + x0 * y0) + x2 * y1 + x2 * y0 + x1 * y2 + x0 * y2 + x1 * y0 + x0 * y1) * scale;
	*xz = (2.0f * (x2 * z2 + x1 * z1 + x0 * z0) + x2 * z1 + x2 * z0 + x1 * z2 + x0 * z2 + x1 * z0 + x0 * z1) * scale;
	*yz = (2.0f * (y2 * z2 + y1 * z1 + y0 * z0) + y2 * z1 + y2 * z0 + y1 * z2 + y0 * z2 + y1 * z0 + y0 * z1) * scale;
}


#define AXIS_LIMIT 0.57735026919f

// 0x005D0920
void FindPrincipalAxes(float x, float y, float z, float xy, float xz, float yz, Vector3 &angInertia, Matrix34 &matrix, Matrix34 *turn)
{
	// The solutions take the place of the arguments: y, z and x are the first, the second and the third.
	switch (SolveCubic(-x - y - z, (y + z) * x + y * z - xy * xy - xz * xz - yz * yz,
		z * xy * xy + y * xz * xz + x * yz * yz - 2.0f * xy * xz * yz - x * y * z, &y, &z, &x, 0.001f)) {
	case 0:
	case 1:
		angInertia.Set(y, y, y);
		turn->Identity();
		return;

	case 2: {
		turn->a.Set(PrincipalAxis(angInertia, y, xy, xz, yz));
		if (turn->a.x >= AXIS_LIMIT) {
			angInertia.Set(y, z, z);
			turn->b.Set(-turn->a.y, turn->a.x, 0.0f);
			turn->b.Normalize();
			turn->c.Cross(turn->a, turn->b);
		} else {
			if (turn->a.y < 0.0f)
				turn->a.Negate();
			if (turn->a.y >= AXIS_LIMIT) {
				turn->b.Set(turn->a);
				angInertia.Set(z, y, z);
				turn->a.Set(turn->b.y, -turn->b.x, 0.0f);
				turn->a.Normalize();
				turn->c.Cross(turn->a, turn->b);
			} else {
				turn->c.Set(turn->a);
				angInertia.Set(z, z, y);
				if (turn->c.z < 0.0f)
					turn->c.Negate();
				turn->a.Set(turn->c.z, 0.0f, -turn->c.x);
				turn->a.Normalize();
				turn->b.Cross(turn->c, turn->a);
			}
		}
		break;
	}

	case 3: {
		turn->a.Set(PrincipalAxis(angInertia, y, xy, xz, yz));
		turn->b.Set(PrincipalAxis(angInertia, z, xy, xz, yz));
		float dot = turn->b.Dot(turn->a);
		if (dot != 0.0f) {
			turn->b.SubtractScaled(turn->a, dot);
			turn->b.Normalize();
		}
		if (turn->a.x >= AXIS_LIMIT) {
			if (turn->b.y < 0.0f)
				turn->b.Negate();
			if (turn->b.y >= AXIS_LIMIT) {
				turn->c.Cross(turn->a, turn->b);
				angInertia.Set(y, z, x);
			} else {
				turn->c.Set(turn->b);
				if (turn->c.z < 0.0f)
					turn->c.Negate();
				turn->b.Cross(turn->c, turn->a);
				angInertia.Set(y, x, z);
			}
		} else if (turn->b.x >= AXIS_LIMIT) {
			turn->c.Set(turn->a);
			turn->a.Set(turn->b);
			if (turn->c.z < 0.0f)
				turn->c.Negate();
			if (turn->c.z >= AXIS_LIMIT) {
				turn->b.Cross(turn->c, turn->a);
				angInertia.Set(z, x, y);
			} else {
				turn->b.Set(turn->c);
				if (turn->b.y < 0.0f)
					turn->b.Negate();
				turn->c.Cross(turn->a, turn->b);
				angInertia.Set(z, y, x);
			}
		} else if (fabsf(turn->a.y) >= AXIS_LIMIT) {
			turn->c.Set(turn->b);
			turn->b.Set(turn->a);
			if (turn->b.y < 0.0f)
				turn->b.Negate();
			if (turn->c.z < 0.0f)
				turn->c.Negate();
			if (turn->c.z >= AXIS_LIMIT) {
				turn->a.Cross(turn->b, turn->c);
				angInertia.Set(x, y, z);
			} else {
				turn->a.Set(turn->c);
				if (turn->a.x < 0.0f)
					turn->a.Negate();
				turn->c.Cross(turn->a, turn->b);
				angInertia.Set(z, y, x);
			}
		} else {
			turn->c.Set(turn->a);
			if (turn->c.z < 0.0f)
				turn->c.Negate();
			if (turn->b.y < 0.0f)
				turn->b.Negate();
			if (turn->b.y > AXIS_LIMIT) {
				turn->a.Cross(turn->b, turn->c);
				angInertia.Set(x, z, y);
			}
		}
		break;
	}
	}

	turn->d.Zero();
	Matrix34 axes(*turn);
	axes.Dot3x3(matrix);
	matrix.Set3x3(axes);
	matrix.a.Normalize();
	matrix.b.Normalize();
	matrix.c.Normalize();
}

// The matrix of the new axes is made from the inertia of the part and not from the sum, which looks like a mistake of the original.
// 0x005D1070
void AddInertia(float mass, const Vector3 &angInertia, const Matrix34 &matrix, Matrix34 &totalMatrix, float &totalMass,
	Vector3 &totalAngInertia, Matrix34 *inverse)
{
	float newMass = mass + totalMass;
	if (newMass == 0.0f) {
		totalMass = 0.0f;
		totalAngInertia.Zero();
		if (inverse)
			inverse->Identity();
		return;
	}

	Vector3 offset(matrix.d);
	float oldMass = totalMass;
	if (oldMass > 0.0f)
		offset.Subtract(totalMatrix.d);
	Vector3 shift;
	shift.Scale(offset, mass / newMass);
	if (oldMass > 0.0f)
		totalMatrix.d.Add(shift);
	else
		totalMatrix.d.Set(shift);
	offset.Subtract(shift);

	Matrix34 inertia;
	inertia.Transpose(matrix);
	Matrix34 diagonal;
	diagonal.a.Set(angInertia.x, 0.0f, 0.0f);
	diagonal.b.Set(0.0f, angInertia.y, 0.0f);
	diagonal.c.Set(0.0f, 0.0f, angInertia.z);
	inertia.Dot3x3(diagonal);
	inertia.Dot3x3(matrix);

	totalMass = newMass;
	totalAngInertia.Add(angInertia);
	totalAngInertia.x += (offset.y * offset.y + offset.z * offset.z) * mass + (shift.y * shift.y + shift.z * shift.z) * oldMass;
	totalAngInertia.y += (offset.x * offset.x + offset.z * offset.z) * mass + (shift.x * shift.x + shift.z * shift.z) * oldMass;
	totalAngInertia.z += (offset.x * offset.x + offset.y * offset.y) * mass + (shift.x * shift.x + shift.y * shift.y) * oldMass;
	float xy = inertia.a.y - offset.x * offset.y * mass - shift.x * shift.y * oldMass;
	float xz = inertia.a.z - offset.x * offset.z * mass - shift.x * shift.z * oldMass;
	float yz = inertia.b.z - offset.y * offset.z * mass - shift.y * shift.z * oldMass;
	if (xy == 0.0f && xz == 0.0f && yz == 0.0f) {
		if (oldMass <= 0.0f)
			totalMatrix.Identity3x3();
		if (inverse) {
			inverse->Identity3x3();
			inverse->d.Negate(shift);
		}
	} else if (inverse) {
		FindPrincipalAxes(angInertia.x, angInertia.y, angInertia.z, xy, xz, yz, totalAngInertia, totalMatrix, inverse);
	}
}


// 0x005D1410
void ComputePolyhedron(float density, const Vector3 *vertices, const phPolygon *polygons, int numPolygons, const Vector3 &center,
	float &mass, Vector3 &angInertia, Matrix34 *turn, Matrix34 *matrix)
{
	float volume = 0.0f;
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	float xy = 0.0f;
	float xz = 0.0f;
	float yz = 0.0f;
	float scale = density * WATER_DENSITY;
	for (int i = 0; i < numPolygons; i++) {
		const phPolygon &polygon = polygons[i];
		Vector3 normal(polygon.Normal);
		Vector3 corners[4];
		float partX, partY, partZ, partXY, partXZ, partYZ;
		corners[0].Subtract(vertices[polygon.Vertices[0]], center);
		corners[1].Subtract(vertices[polygon.Vertices[1]], center);
		corners[2].Subtract(vertices[polygon.Vertices[2]], center);
		float height = corners[0].Dot(normal);
		volume += polygon.Area * height;
		TriangleAngInertia(corners, &partX, &partY, &partZ, &partXY, &partXZ, &partYZ);
		x += partX * height;
		y += partY * height;
		z += partZ * height;
		xy += partXY * height;
		xz += partXZ * height;
		yz += partYZ * height;
		if (polygon.Vertices[3]) {
			corners[0].Subtract(vertices[polygon.Vertices[0]], center);
			corners[1].Subtract(vertices[polygon.Vertices[2]], center);
			corners[2].Subtract(vertices[polygon.Vertices[3]], center);
			TriangleAngInertia(corners, &partX, &partY, &partZ, &partXY, &partXZ, &partYZ);
			x += partX * height;
			y += partY * height;
			z += partZ * height;
			xy += partXY * height;
			xz += partXZ * height;
			yz += partYZ * height;
		}
	}

	x = fabsf(x) * scale;
	y = fabsf(y) * scale;
	z = fabsf(z) * scale;
	mass = fabsf(volume) * scale * (1.0f / 3.0f);
	angInertia.Set(x, y, z);
	if (turn) {
		xy = scale * xy;
		xz = scale * xz;
		yz = scale * yz;
		float smallest = x < y ? (z < x ? z : x) : (z < y ? z : y);
		float largest = xy > xz ? (yz > xy ? yz : xy) : (yz > xz ? yz : xz);
		if (smallest < largest * 0.05f)
			FindPrincipalAxes(x, y, z, xy, xz, yz, angInertia, *matrix, turn);
	}
}

// 0x005D1840
void ComputePolyhedronAngInertia(float mass, const Vector3 *vertices, const phPolygon *polygons, int numPolygons, const Vector3 &center,
	Vector3 &angInertia, Matrix34 *turn, Matrix34 *matrix)
{
	float unitMass;
	ComputePolyhedron(1.0f, vertices, polygons, numPolygons, center, unitMass, angInertia, turn, matrix);
	angInertia.Scale(mass / unitMass);
}
