// #line gives an allocation its original line number, which the exe holds.
#include "mcgame/carmanager.h"
#include "core/new.h"
#include "vehicle/audio.h"
#include "vehicle/autocar.h"
#include "vehicle/damage.h"
#include "vehicle/model.h"


// 0x004CEB30
void mcCarManager::Create(int size)
{
#line 15
	Instance = NEW mcCarManager(size);
}

// 0x004CE880
void mcCarManager::Destroy()
{
	if (Instance) {
		delete Instance;
		Instance = 0;
	}
}

// 0x004CE8A0
mcCarManager::mcCarManager(int maxCars) : vehAutoMgr(maxCars)
{
	int i;

#line 31
	AudioCount = 0;
	Audios = NEW vehAudio *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Audios[i] = 0;
	DamageCount = 0;
	Damages = NEW vehDamage *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Damages[i] = 0;
	ModelCount = 0;
	Models = NEW vehModel *[MaxCars];
	for (i = 0; i < MaxCars; i++)
		Models[i] = 0;
}

// 0x004CE9B0
mcCarManager::~mcCarManager()
{
}

// 0x004CE9C0
void mcCarManager::Add(vehAutoCar *car)
{
	vehAutoMgr::Add(car);
	if (car->Damage)
		Damages[DamageCount++] = car->Damage;
	if (car->Model)
		Models[ModelCount++] = car->Model;
	if (car->Audio)
		Audios[AudioCount++] = car->Audio;
}

// 0x004CEA30
void mcCarManager::Remove(vehAutoCar *car)
{
	if (car->Damage)
		DelElement(Damages, DamageCount, car->Damage);
	if (car->Model)
		DelElement(Models, ModelCount, car->Model);
	if (car->Audio)
		DelElement(Audios, AudioCount, car->Audio);
	vehAutoMgr::Remove(car);
}

// 0x004CEAA0
void mcCarManager::Update()
{
	int i;
	vehAutoMgr::Update();
	for (i = 0; i < ModelCount; i++)
		Models[i]->Update();
	for (i = 0; i < AudioCount; i++)
		Audios[i]->Update();
	for (i = 0; i < DamageCount; i++)
		Damages[i]->Update();
}
