// The file name is citymodel.cpp. All other names are ours.
#ifndef MCLEVEL_CITYMODEL_H
#define MCLEVEL_CITYMODEL_H

#include "mclevel/cullable.h"

class gfxCPVChannel;
class gfxModel;

// The models of a part of the city, from a text file or a resource (CMI0).
struct mcCityModelData {
	enum { NUM_LODS = 2 };
	enum { PART_MAIN, PART_WIND, PART_REFLECTION, PART_EMISSIVE, NUM_PARTS };	// main, wind, refl and emissive in the files

	mcCityModelData();                                   // 0x00527EE0
	~mcCityModelData();                                  // 0x00527F10

	void SetCenter(Vector3 center) { Center = center; }

	Vector3 Center;                                      // +0x00
	float Radius;                                        // +0x0C
	gfxModel *Models[NUM_LODS][NUM_PARTS];               // +0x10, the best ones first
	int Unknown30;                                       // +0x30, 6 to 8, another one for each type; the first 6 are for others

	static int NextUnknown30;                            // 0x00662E7C
};

// A part of the city.
class mcCityModel : public mcCullable {
public:
	mcCityModel();                                       // 0x00526C30
	virtual ~mcCityModel();                              // 0x00526800
	virtual void Draw(int pass);                         // 0x00526A10
	virtual float GetRadius() { return Radius; }         // merged by LINK with sndControl's at 0x005D5C50
	virtual bool Init(const char *city, const char *name);	// 0x00526850
	virtual void LoadCpvs(const char *path, int *unknown);	// 0x005268B0, the colors of the vertices
	virtual void AddToEnvMap();                          // 0x00526A50
	virtual void SetBounds(const Vector3 &min, const Vector3 &max);	// 0x00526160

	void FreeCpvs();                                     // 0x00526120
	int GetUnknown30() const;                            // 0x005261C0

	gfxCPVChannel *Cpvs[mcCityModelData::NUM_LODS];      // +0x14, of the main model
	gfxCPVChannel *ExtraCpvs[mcCityModelData::NUM_LODS];	// +0x1C, of the emissive one or, without that, of the reflection
	float Radius;                                        // +0x24
	unsigned char MinX;                                  // +0x28, the cells of the level that it is in
	unsigned char MaxX;                                  // +0x29
	unsigned char MinZ;                                  // +0x2A
	unsigned char MaxZ;                                  // +0x2B
};

// What all with the same models have in common.
class mcCityModelType : public mcCullableType {
public:
	mcCityModelType();                                   // 0x00526B10
	virtual ~mcCityModelType();                          // 0x00526BA0
	virtual void Load(const char *folder, const char *name, const char *extension);	// 0x00526210
	virtual const Vector3 &GetCenter();                  // 0x00526B80
	virtual float GetRadius();                           // 0x00526B90

	// Draws what belongs to the pass.
	void Draw(const mcCityModel *object, gfxCPVChannel *const *cpvs, gfxCPVChannel *const *reflectionCpvs,
		gfxCPVChannel *const *emissiveCpvs, int pass);	// 0x005266B0

	mcCityModelData *Data;                               // +0x2C
};

class mcCityModelManager : public mcCullableManagerOf<mcCityModelManager> {
public:
	mcCityModelManager();                                // 0x005267C0
	virtual mcCullableType *Get(const char *folder, const char *name, const char *extension);	// 0x00526BE0
	virtual void Begin(int pass);                        // 0x00525F20
	virtual void End(int pass);                          // 0x00526000
	virtual void Draw(int pass);                         // 0x00526060

	unsigned char AlphaRef;                              // +0x24
};

#endif
