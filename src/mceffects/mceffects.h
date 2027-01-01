// What the particle and light effects load for a race. The functions are in several files (handofgod.cpp, explosion.cpp, mcspotlight.cpp,
// mcshadow.cpp and others whose name is unknown); the names are ours, after the textures they load.
#ifndef MCEFFECTS_MCEFFECTS_H
#define MCEFFECTS_MCEFFECTS_H

void LoadHandOfGod();
void FreeHandOfGod();

void LoadSparks();
void FreeSparks();
void UpdateSparks();
void ResetSparks();
void DrawSparks();                                       // 0x00508250
void StopSparks();

class Matrix34;
class Vector3;
class Vector4;
class phCollider;
class phImpact;
class phInst;

// Sparks from a point, and sparks along the way from start to end. The values that sparks have in the file of a rule: velocity, its
// largest difference, the life and the size.
void FUN_005052b0(int count, const Vector3 &position, const Vector3 &velocity, const Vector3 &velocityVar, const Vector4 &colorBirth,
	const Vector4 &colorDeath, float life, float groundY, float size);
void FUN_005073f0(int count, const Vector3 &start, const Vector3 &end, const Vector3 &velocity, const Vector3 &velocityVar,
	const Vector4 &colorBirth, const Vector4 &colorDeath, float life, float groundY, float size);

// The sparks of a car that hits something. matrix: that of the car.
void FUN_00506da0(const phImpact &impact, const phInst *inst, const Vector3 &velocity, const Matrix34 &matrix, float groundY,
	const phCollider *collider);

// An explosion that pushes things away with force. Flags: what it has, see explosion.cpp. 0 if there are too many.
class mcExplosion;
mcExplosion *FUN_00508dd0(const Matrix34 &matrix, float size, float speed, float force, int flags);

void LoadLightning();
void FreeLightning();
// Seed: the same seed gives the same lightning. Branches: up to 5, each has one branch less itself. Bias: moves the middle.
void DrawLightning(const Vector3 &start, const Vector3 &end, const Matrix34 &matrix, const Vector4 &headColor, const Vector4 &tailColor,
	int depth, int seed, int branches, const Vector3 &bias, float time, bool scatter, float width);	// 0x0050A9A0

void LoadWaterSpray();
void FreeWaterSpray();

void LoadCarShadows();
void FreeCarShadows();

void FreeSpotlights();                                   // 0x0050B780

void LoadPickups();
void FreePickups();

void LoadHeadlights();
void FreeHeadlights();
void DrawHeadlights();                                   // 0x0050B920

void LoadExplosions();
void FreeExplosions();
void UpdateExplosions();
void ResetExplosions();
void DrawExplosions();                                   // 0x00509820

#endif
