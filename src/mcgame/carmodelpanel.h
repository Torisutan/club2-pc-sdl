// The file name is carmodelpanel.c. The names are ours.
#ifndef MCGAME_CARMODELPANEL_H
#define MCGAME_CARMODELPANEL_H

#include "ph/collider.h"
#include "ph/inst.h"
#include "ph/sleep.h"

class gfxModel;
class mcCarPanel;

class mcCarPanelInst : public phInst {
public:
	virtual int GetType() const { return 8; }            // 0x004E57E0
	virtual bool Virtual18(phImpact *impact, phInst *other);	// 0x004E57B0

	mcCarPanel *Panel;                                   // +0x40
};

// A part of the car that can come off.
class mcCarPanel {
public:
	enum { UNDAMAGED, DAMAGED, NumModels };
	enum { MaxLods = 4 };
	enum { FullHealth = 5000 };

	mcCarPanel();                                        // 0x004E5830
	~mcCarPanel();                                       // 0x004E5950

	void SetArchetype(phArchetype *archetype);           // 0x004E57F0

	gfxModel *Models[NumModels][MaxLods];                // +0x000
	Matrix34 Pivot;                                      // +0x020, on the car
	Matrix34 Matrix;                                     // +0x050
	bool Detached;                                       // +0x080
	mcCarPanelInst *Inst;                                // +0x084
	phCollider *Collider;                                // +0x088
	phInertialCS InertialCS;                             // +0x08C
	phSleep Sleep;                                       // +0x238
	unsigned short LevelIndex;                           // +0x284, phInst::NoLevelIndex as long as it is on the car
	Vector3 Unknown288;                                  // +0x288
	int Health;                                          // +0x294
	phArchetype *Archetype;                              // +0x298
};

#endif
