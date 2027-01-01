// The file name envmap.cpp and the class name are in the exe. The member names are ours.
#ifndef MCLEVEL_ENVMAP_H
#define MCLEVEL_ENVMAP_H

#include "data/fileio.h"
#include "vector/matrix34.h"

class Matrix34;
class Matrix44;
class Vector3;
class mcCullable;
class gfxCubeMap;
class gfxModel;
class gfxCPVChannel;
class gfxTexture;

// The picture of the surroundings that the cars reflect.
class mcEnvMap : public parFileIO {
public:
	mcEnvMap();                                          // 0x00522990
	virtual ~mcEnvMap();                                 // 0x00522AE0
	virtual void FileIO(datParser &) {}
	virtual const char *GetDirName();                    // 0x005229E0
	virtual const char *GetClassName() { return "mcEnvMap"; }

	void Init();                                         // 0x00521FE0
	void LoadTextures();                                 // 0x00522050, a guess
	void Free();                                         // 0x005220A0
	void Update();                                       // 0x00522B00, draws the background into the cube
	void DrawObjects();                                  // 0x005225F0, and forgets them
	void SetTexture(int stage, int distorted);          // 0x00522890, a guess
	void AddObject(int, gfxModel *model, const gfxCPVChannel *cpvs, const Matrix34 &matrix, mcCullable *object);	// 0x005228C0
	void DrawLights();                                   // 0x005220D0, a guess
	void FUN_005c3560();                                 // empty, merged by LINK with others
	void RestoreFog();                                   // 0x005220C0

	enum { MAX_OBJECTS = 256 };

	// Something that is seen in the cube.
	struct Object {
		Matrix34 Matrix;                             // +0x00
		gfxModel *Model;                             // +0x30
		const gfxCPVChannel *Cpvs;                             // +0x34
		float Distance;                              // +0x38
		int Unknown3C;                               // +0x3C, from the model of the city
		mcCullable *Cullable;                        // +0x40
	};

	gfxTexture *Background;                              // +0x000C, fx_envmapbk_...
	gfxTexture *Stealth;                                 // +0x0010, fx_stealth
	gfxCubeMap *CubeMap;                                 // +0x0014
	gfxTexture *Glow;                                    // +0x0018, fx_glowstar
	Object Objects[MAX_OBJECTS];                         // +0x001C
	const Vector3 *Position;                             // +0x441C, what the distances count from
	float Unknown4420;                                   // +0x4420, 0.5
	int Size;                                            // +0x4424, of a side in pixels
	int NumObjects;                                      // +0x4428
	bool Fog;                                            // +0x442C, what it was before Update
	bool Unknown442D;

private:
	void FreeTextures();                                 // 0x00522A00
	void DrawBackground(const Matrix44 &camera, int side);	// 0x00522A60
};

#endif
