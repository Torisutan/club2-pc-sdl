// The file name is level.cpp, the folder is in a message of cullable.h. The class name and the other names are ours. Only what other
// files use is declared.
#ifndef MCLEVEL_LEVEL_H
#define MCLEVEL_LEVEL_H

#include "data/base.h"
#include "mclevel/conditions.h"
#include "mclevel/hood.h"
#include "mclevel/light.h"
#include "mclevel/skyhat.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

class mcEnvMap;
class mcPVS;
class mcSoundRefs;

class mcLevel : public datBase {
public:
	mcLevel();
	virtual ~mcLevel();

	void Load(const char *city);                         // 0x00518910
	void Reset();
	void Update();
	void SetFrameRate(int rate);
	void DrawView(const Matrix34 &camera);               // 0x00517C60
	bool FUN_00518000();
	void SetFog(bool forLights);                         // 0x00517DA0
	void SetSun(int index);                              // 0x00518020, the directional light of the city
	bool IsInside(const Vector3 &position) const;        // 0x00518330
	void ShowAll();                                      // 0x005183A0

	// The city is divided into square cells, for the lights and for what is visible.
	void GetCell(const Vector3 &position, int &x, int &z) const;	// 0x00518FD0
	void GetCellCenter(int x, int z, Vector3 &center) const;	// 0x00519010
	int GetCellIndex(const Vector3 &position) const;     // 0x005192E0, -1 for outside
	int GetNumCells() const { return NumCells; }
	const char *GetName() const { return Name; }

	mcLight *AddLight(const Matrix34 &matrix, mcLightType *type);	// 0x00519140
	void RemoveLight(mcLight *light);                    // 0x005182E0
	void FindLights(const Vector3 &position, mcLight **lights, int count);	// 0x00519040, the nearest ones above

	Vector4 FUN_00519330(int count, const Vector3 &position);	// from the nearest lights and the ambient light, a guess
	// Sets the lights for something at the position: the two nearest ones and the sun. Returns the ambient light.
	Vector4 GetLight(const Vector3 &position, float brightness, int count);	// 0x005198F0
	Vector4 GetVehicleLight(const Vector3 &position);    // 0x00519FB0

	void LoadCpvs();
	void FreeCpvs();
	void LoadConditions();
	void FreeConditions();

	char *Name;                                          // +0x004, of the city
	char Folder[0x100];                                  // +0x008
	char PropFolder[0x100];                              // +0x108, a guess
	int NumHoods;                                        // +0x208
	mcHood *Hoods;                                       // +0x20C
	mcPVS *Pvs;                                          // +0x210
	bool UsePvs;                                         // +0x214
	float DrawDistance;                                  // +0x218, without a PVS
	mcLight **Lights;                                    // +0x21C, the first one of each cell
	mcConditions Conditions;                             // +0x220
	mcSkyhat Skyhat;                                     // +0x2DC
	const Matrix34 *Camera;                              // +0x3D0
	int View;                                            // +0x3D4, the one that is drawn now
	Vector3 Ambient;                                     // +0x3D8, the three of the global_lighting file
	Vector3 DirectionalColor;                            // +0x3E4
	Vector3 DirectionalDirection;                        // +0x3F0
	int NumSoundRefs;                                    // +0x3FC
	mcSoundRefs *SoundRefs;                              // +0x400
	Vector3 Min;                                         // +0x404
	Vector3 Max;                                         // +0x410
	int NumCells;                                        // +0x41C
	int CellsX;                                          // +0x420
	int CellsZ;                                          // +0x424
	int FirstCellX;                                      // +0x428
	int FirstCellZ;                                      // +0x42C
	mcEnvMap *EnvMap;                                    // +0x430

private:
	void LoadGlobalLighting(const char *path);           // 0x00518420
	void LoadSoundRefs(const char *path);                // 0x005186E0
	// Of one cell, for FindLights.
	void FindLightsInCell(int x, int z, const Vector3 &position, mcLight **lights, float *distances, int count);	// 0x00518130
};

extern float CellSize;                                   // 0x00662E64, the side of a cell
extern mcLevel *LEVEL;

#endif
