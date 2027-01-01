// The file name is carmanager.c; the names are ours.
#ifndef MCGAME_CARMANAGER_H
#define MCGAME_CARMANAGER_H

#include "vehicle/automgr.h"

class vehAudio;
class vehDamage;
class vehModel;

// Updates all cars, with the parts that the engine does not know enough about.
class mcCarManager : public vehAutoMgr {
public:
	mcCarManager(int maxCars);
	~mcCarManager();

	static void Create(int size);
	static void Destroy();

	virtual void Add(vehAutoCar *car);
	virtual void Remove(vehAutoCar *car);
	virtual void Reset() {}
	virtual void Update();

private:
	int DamageCount;                                     // +0x80
	vehDamage **Damages;
	int AudioCount;                                      // +0x88
	vehAudio **Audios;
	int ModelCount;                                      // +0x90
	vehModel **Models;
};

#endif
