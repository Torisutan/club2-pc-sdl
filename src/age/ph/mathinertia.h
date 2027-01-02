// Mass and angular inertia of simple shapes. The file and the names are ours; the functions are at 0x005D02D0 to 0x005D189F.
#ifndef PH_MATHINERTIA_H
#define PH_MATHINERTIA_H

class Matrix34;
class Quaternion;
class Vector3;
class phPolygon;

// Also says whether it had to change the value. The exe has a copy that is not inlined at 0x005946D0. Our name.
template <class T> inline T Clamp(T a, T low, T high, int *isClamped)
{
	if (a < low) {
		*isClamped = 1;
		return low;
	}
	if (a > high) {
		*isClamped = 1;
		return high;
	}
	return a;
}

void LimitAngInertia(Vector3 &angInertia);	// no axis below 1/20 of the largest

float ComputeSphereMass(float density, float radius);
void ComputeSphereAngInertia(float mass, float radius, Vector3 &angInertia);
void ComputeSphere(float density, float radius, float &mass, Vector3 &angInertia);
float ComputeHotdogMass(float density, float radius, float length);
void ComputeHotdogAngInertia(float mass, float radius, float length, Vector3 &angInertia);
void ComputeHotdog(float density, float radius, float length, float &mass, Vector3 &angInertia);
float ComputeBoxMass(float density, float x, float y, float z);
void ComputeBoxAngInertia(float mass, float x, float y, float z, Vector3 &angInertia);
void ComputeBox(float density, float x, float y, float z, float &mass, Vector3 &angInertia);
void ComputePolyhedron(float density, const Vector3 *vertices, const phPolygon *polygons, int numPolygons, const Vector3 &center,
	float &mass, Vector3 &angInertia, Matrix34 *turn, Matrix34 *matrix);
void ComputePolyhedronAngInertia(float mass, const Vector3 *vertices, const phPolygon *polygons, int numPolygons, const Vector3 &center,
	Vector3 &angInertia, Matrix34 *turn, Matrix34 *matrix);

// Finds the axes of a mass with this inertia matrix: the diagonal and the values beside it. angInertia gets the inertia around them,
// matrix is turned to them and turn gets the turn. 0x005D0920
void FUN_005d0920(float x, float y, float z, float xy, float xz, float yz, Vector3 &angInertia, Matrix34 &matrix, Matrix34 *turn);

// Adds a part with this matrix to an object. totalMatrix is the center of mass and the axes of the object so far, inverse gets the
// inverse of it. 0x005D1070
void AddInertia(float mass, const Vector3 &angInertia, const Matrix34 &matrix, Matrix34 &totalMatrix, float &totalMass,
	Vector3 &totalAngInertia, Matrix34 *inverse);

// The acceleration that brings a value to goal in this time, where it then moves with goalVelocity. 0x005D0010
float ComputeAcceleration(float time, float value, float velocity, float goal, float goalVelocity);
// The same for a rotation. 0x005D00A0
void ComputeAngAcceleration(Vector3 &acceleration, float time, float invSeconds, const Quaternion &orient, const Vector3 &angVelocity,
	const Quaternion &goal);

#endif
