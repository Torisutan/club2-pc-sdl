// The file name, the class name aiTrafficLight and SetAssociatedBanger are from texts in the exe; the other names are ours.
#ifndef MCAI_TRAFFICLIGHT_H
#define MCAI_TRAFFICLIGHT_H

#include "mclevel/cullable.h"
#include "vector/matrix34.h"

class aiTrafficLight;
class datTagFile;
class gfxModel;
class mcBanger;
class phArchetype;

// All the traffic lights of the city.
class aiTrafficLightMgr : public mcCullableManagerOf<aiTrafficLightMgr> {
public:
	aiTrafficLightMgr();                                 // 0x004FDEB0
	virtual mcCullableType *Get(const char *folder, const char *name, const char *extension);	// 0x004FE9D0
	virtual ~aiTrafficLightMgr();                        // 0x004FD260
	virtual void Begin(int pass);                        // 0x004FD280
	virtual void End(int pass);                          // 0x004FD2D0
	virtual void Draw(int pass);                         // 0x004FDF60

	void Destroy();                                      // 0x004FE010, forgets the bangers
	void Add(aiTrafficLight *light);                     // 0x004FD310
	aiTrafficLight *FindNearest(const Vector3 &position) const;	// 0x004FD3F0

private:
	int GetCell(int x, int z) const;                     // 0x004FD3A0, -1 for outside

	aiTrafficLight **Cells;                              // +0x24, the first one of each cell, of 4 by 4 cells of the level
};

// The model of a traffic light.
class aiTrafficLightType : public mcCullableType {
public:
	enum { NumLods = 3 };
	enum { RED, YELLOW, GREEN, SECOND_RED, SECOND_YELLOW, SECOND_GREEN, NumGlows };

	aiTrafficLightType();                                // 0x004FE7F0
	virtual ~aiTrafficLightType();                       // 0x004FD5A0

	void LoadModels(const char *name);                   // 0x004FD5E0

	gfxModel *Models[NumLods];                           // +0x2C, always empty
	bool HasSecondLight;                                 // +0x38
	Matrix34 Glows[NumGlows];                            // +0x3C, where the lamps are
	phArchetype *Archetype;                              // +0x15C
};

class aiTrafficLight : public mcCullable {
public:
	enum { STATE_RED = 1, STATE_YELLOW = 2, STATE_GREEN = 4, STATE_OFF = 8, FLAG_STOP_SIGN = 0x10 };	// the last two are dark; the stop sign is a guess

	aiTrafficLight();                                    // 0x004FEA20
	virtual ~aiTrafficLight();                           // 0x004FE090
	virtual void Draw(int pass);                         // 0x004FE140
	virtual const Vector3 &GetPosition();                // 0x004FE0F0
	virtual const Vector3 &GetCenter();                  // 0x004FE0F0
	virtual float GetRadius();                           // 0x004FE0E0

	void Init(const char *name);                         // 0x004FE100
	bool Load(datTagFile &file, int version, bool create);	// 0x004FE700
	void Reset();                                        // 0x004FE6B0
	void SetState(int state);                            // 0x004FD500
	void GetGlowMatrix(Matrix34 &matrix, int glow) const;	// 0x004FD4D0
	const Matrix34 &GetMatrix() const;                   // 0x00546D60
	void SetAssociatedBanger(mcBanger *banger);          // 0x004FD560

	Matrix34 Matrix;                                     // +0x14
	unsigned char State;                                 // +0x44
	unsigned char Distance;                              // +0x45, from the players: 0 is near, 3 is too far to be drawn
	unsigned char NumNodes;                              // +0x46, of the network, where people wait
	unsigned short *Nodes;                               // +0x48
	aiTrafficLight *NextInCell;                          // +0x4C
	mcBanger *Banger;                                    // +0x50, the pole
};

#endif
