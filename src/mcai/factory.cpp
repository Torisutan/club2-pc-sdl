// The file name is in the exe. For the names see opponentfactory.h. #line gives an allocation its original line number, which the exe holds.
#include "mcai/opponentfactory.h"

#include "core/new.h"
#include "data/args.h"
#include "fx/track.h"
#include "mcai/cardamage.h"
#include "mcai/carinput.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcgame/caraudio.h"
#include "mcgame/cardriver.h"
#include "mcgame/cargyro.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "ph/archetype.h"
#include "vehicle/manager.h"
#include "vehicle/wheel.h"


// 0x004BF2C0
aiOpponentFactory::aiOpponentFactory(const char *name, int index, aiOpponent *opponent) : vehFactory(name)
{
	Index = index;
	Opponent = opponent;
}

// 0x004BF940
mcCar *aiOpponentFactory::Make()
{
	mcCar *car = (mcCar *)vehFactory::Make();
	MakeTracks();
	MakeGyro();
	MakeDriver();
	MakePickups();
	vehManager::GetInstance()->Add(GetCar());
	return car;
}

// 0x004BF2F0
void aiOpponentFactory::MakeCar()
{
#line 78
	Car = NEW mcCar;
}

// 0x004BF330
void aiOpponentFactory::MakeSim()
{
	mcCar *car = GetCar();
#line 85
	vehCarSim *sim = NEW vehCarSim;
	car->Sim = sim;
	sim->MakeCollider(Name, car);
	sim->MakeAero(Name);
	sim->MakeFluid(Name);
	sim->MakeTransmission(Name);
	sim->MakeEngine(Name);
	sim->MakeWheels(Name);
	sim->MakeDrivetrains(Name);
	sim->MakeAxles(Name);
	sim->MakeSuspensions(Name);

#line 100
	carNitro *nitro = NEW carNitro;
	nitro->Init(-1, car, Name);
	sim->Nitro = nitro;

#line 105
	carSSTurbo *turbo = NEW carSSTurbo;
	turbo->Init(-1, car, Name);
	sim->SSTurbo = turbo;

#line 110
	sim->AIInfo = NEW carAIInfo;

	sim->Init(Name);
	sim->SetResetPosition(ORIGIN);
	sim->ProbeFlags = 0x15;
	sim->Reset();
	phArchetype *archetype = car->Archetype;
	if (archetype) {
		archetype->SetTypeFlags(0x40, true);
		archetype->SetTypeFlags(0x400, true);
	}
	car->Flags |= (unsigned short)((Index + 1) << 4) | 8;
	car->Player = Index;
	car->IsOpponent = true;
}

// 0x004BF4C0
void aiOpponentFactory::MakeModel()
{
	mcCar *car = GetCar();
#line 138
	mcCarModel *model = NEW mcCarModel;
	datArgParser::Get("nohighlods");                     // without effect: these cars never have the high levels of detail
	bool bike = false;
	if (GetCar()->GetSim()->IsBike())
		bike = true;
	model->Init(Name, car->Sim->GetMatrix(), car->GetSim(), false, false, bike);
	model->Show();
	car->Model = model;
}

// 0x004BF560
void aiOpponentFactory::MakeInput()
{
	mcCar *car = GetCar();
#line 169
	Car->Input = NEW aiCarInput(car);
}

// 0x004BF5B0
void aiOpponentFactory::MakeDamage()
{
	mcCar *car = GetCar();
#line 181
	mcCarDamage *damage = NEW aiCarDamage(Opponent);
	damage->Init(car, Name);
	car->Damage = damage;
	car->GetSim()->Damage = damage;
}

// 0x004BF610
void aiOpponentFactory::MakeAudio()
{
	mcCar *car = GetCar();
#line 189
	mcCarAudio *audio = NEW mcCarAudio(true);
	audio->Init(car, Name, AUDIOMGR->OpponentCarGroup);
	audio->Player = Index | 0x80;
	car->Audio = audio;
}

// 0x004BF880
void aiOpponentFactory::MakeTracks()
{
	mcCar *car = GetCar();
	vehSim *sim = car->Sim;
#line 209
	car->Tracks = NEW lvlTrackManager[sim->WheelCount];
	car->TrackCount = sim->WheelCount;
	for (int i = 0; i < sim->WheelCount; i++) {
		const vehWheel &wheel = sim->Wheels[i];
		car->Tracks[i].Init(wheel.WheelMatrix, wheel.Width, 32);
	}
}

// 0x004BF680
void aiOpponentFactory::MakeDriver()
{
	mcCar *car = GetCar();
	if (car->GetSim()->IsBike()) {
#line 243
		mcRider *rider = NEW mcRider;
		rider->Init(car->GetSim(), car->Input, Name, "rider", 0, false);
		rider->ChangePaint(car->GetModel()->Paint);
		car->GetModel()->Driver = rider;
		car->Driver = rider;
	} else {
#line 253
		mcCarDriver *driver = NEW mcCarDriver;
		driver->Init(car->GetSim(), Name);
		car->GetModel()->Driver = driver;
		car->Driver = driver;
	}
}

// 0x004BF750
void aiOpponentFactory::MakeGyro()
{
	mcCar *car = GetCar();
	if (car->GetSim()->IsBike()) {
#line 264
		mcBikeGyro *gyro = NEW mcBikeGyro;
		gyro->Init(car->GetSim(), Name);
		gyro->Input = car->Input;
		gyro->Flags |= GYRO_FLAG_TWO_WHEELS | GYRO_FLAG_WHEELIE;
		gyro->Flags &= ~vehGyro::FLAG_SPIN;
		car->Gyro = gyro;
	} else {
#line 276
		mcCarGyro *gyro = NEW mcCarGyro;
		gyro->Init(car->GetSim(), Name);
		gyro->Input = car->Input;
		gyro->Flags &= ~GYRO_FLAG_TWO_WHEELS;
		gyro->Flags |= GYRO_FLAG_WHEELIE;
		gyro->Flags &= ~vehGyro::FLAG_SPIN;
		car->Gyro = gyro;
	}
}

// 0x004BF820
void aiOpponentFactory::MakePickups()
{
	mcCar *car = GetCar();
#line 296
	mcCarPickups *pickups = NEW mcCarPickups;
	pickups->Init(Index | 0x80, car, Name);
	car->Pickups = pickups;
}
