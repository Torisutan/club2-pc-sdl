// Names: asParticles and asMeshCardInfo in OpenMM2, code/midtown2/arts7 (GPL-3.0), and the Midtown Madness 2 linker map.
// Here the prefix is fx (fxParticles in messages of the exe). Most member names are ours.
#ifndef FX_PTX_H
#define FX_PTX_H

#include "data/base.h"
#include "vector/vector2.h"
#include "vector/vector3.h"

class asBirthRule;
class gfxTexture;
class Matrix34;

// What moves a particle.
struct asSparkInfo {
	Vector3 Velocity;                                    // +0x00
	float Life;                                          // +0x0C
	float InvMass;                                       // +0x10
	float Drag;                                          // +0x14
	float Damp;                                          // +0x18
	float Gravity;                                       // +0x1C
	float DRadius;                                       // +0x20
	signed char DAlpha;                                  // +0x24, these two are per frame
	signed char DRotation;                               // +0x25
	unsigned char TexFrameStart;                         // +0x26
	unsigned char TexFrameEnd;                           // +0x27
	unsigned char Color[4];                              // +0x28
};

// What is drawn of a particle.
struct asSparkPos {
	char TexFrame;                                       // +0x00
	char Rotation;                                       // +0x01, 256 is a full turn
	unsigned char Flags;                                 // +0x02
	float Radius;                                        // +0x04
	union {                                              // +0x08
		unsigned int Color;
		unsigned char Colors[4];                         // blue, green, red, alpha
	};
	float Height;                                        // +0x0C, of the ground
	Vector3 Position;                                    // +0x10
};

struct fxMeshCardVertex {
	float x, y, s, t;
};

// A flat polygon that is turned to the camera, in all its rotations, and the parts of the texture for it.
class fxMeshCard {
public:
	fxMeshCard();
	~fxMeshCard();

	void Init(int vertexCount, const fxMeshCardVertex *vertices, int rotations, int columns, int rows);
	void Draw(const asSparkPos *sparks, int count);
	void DrawShadows(const asSparkPos *sparks, int count);

private:
	enum { MaxVertices = 4, QuadRotations = 256 };

	int VertexCount;                                     // +0x00
	int Rotations;                                       // +0x04
	Vector2 *Positions;                                  // +0x08
	Vector2 *TexCoords;                                  // +0x0C

	static const fxMeshCardVertex Quad[MaxVertices];
	static Vector2 QuadPositions[QuadRotations * MaxVertices];
};

class fxParticles : public datBase {
public:
	fxParticles();
	~fxParticles();

	virtual void Update();
	virtual void Cull();

	void Init(int count, int columns, int rows, int vertexCount, const fxMeshCardVertex *vertices);
	void Reset();
	void SetTexture(gfxTexture *texture, bool addRef);
	void Blast(int count, asBirthRule *rule);
	void SetCullSphere(const Vector3 &center, float radius) { CullCenter = center; CullRadius = radius; }	// our name

	int MaxSparks;                                       // +0x04
	int SparkCount;                                      // +0x08
	asSparkInfo *Sparks;                                 // +0x0C
	asSparkPos *Positions;                               // +0x10
	gfxTexture *Texture;                                 // +0x14
	fxMeshCard MeshCard;                                 // +0x18
	const Matrix34 *Matrix;                              // +0x28
	float CullRadius;                                    // +0x2C, 0 if they are always drawn
	Vector3 CullCenter;                                  // +0x30
	int VisibleFrames;                                   // +0x3C, counts down while they are out of view
	float Time;                                          // +0x40, in seconds
	int BlendSet;                                        // +0x44
	int DrawMask;                                        // +0x48, the kinds of view that show them
	bool Lighting;                                       // +0x4C
	float Intensity;                                     // +0x50
	int Unknown54;
	float SpewCount;                                     // +0x58, the part of the next particle
	asBirthRule *BirthRule;                              // +0x5C
	Vector3 Wind;                                        // +0x60
	int Unknown6C;
	float Unknown70;                                     // +0x70, -9.8

	// Fewer particles far away from all cameras.
	static float GetDetail(const Vector3 &position);

	enum { MaxCameras = 4 };

	static float FarDistance;
	static float FarDetail;
	static float NearDistance;
	static int CameraCount;
	static float NearDetail;
	static Vector3 Cameras[MaxCameras];
};

// Updates and draws all particles.
class fxParticlesMgr {
public:
	fxParticlesMgr(int size);
	~fxParticlesMgr();

	void Add(fxParticles *particles);                    // 0x00579050, merged by LINK with another one like it
	void Remove(fxParticles *particles);
	void Cull(int drawMask);
	void Update();

	static fxParticlesMgr *GetInstance() { return Instance; }

private:
	fxParticles **List;                                  // +0x00
	unsigned short Size;                                 // +0x04
	unsigned short Count;                                // +0x06

	static fxParticlesMgr *Instance;
};

#endif
